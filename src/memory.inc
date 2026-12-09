/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Standard cgroup v2 mount on Debian/PB626 and private container namespaces.
 * Count hard limits in all visible ancestors. Headroom is conservative:
 * current includes reclaimable file cache; no swap is assumed available. */
typedef struct { guint64 limit, headroom; gboolean limited, measured; } MemoryBudget;
static gboolean memory_number(const char *path,guint64 *number){
    char *s=NULL,*end=NULL;
    if(!g_file_get_contents(path,&s,NULL,NULL))return FALSE;
    g_strstrip(s);
    gboolean ok=g_ascii_isdigit(*s);
    if(ok){*number=g_ascii_strtoull(s,&end,10);ok=end && !*end;}
    g_free(s);return ok;
}
static guint64 memory_headroom(guint64 limit,guint64 current){
    return current>=limit?0:limit-current;
}
static MemoryBudget cgroup_budget(void){
    MemoryBudget b={0};
    char *membership=NULL;
    if(!g_file_get_contents("/proc/self/cgroup",&membership,NULL,NULL))return b;
    char **lines=g_strsplit(membership,"\n",-1);
    const char *relative=NULL;
    for(guint i=0;lines[i];i++)if(g_str_has_prefix(lines[i],"0::/")){relative=lines[i]+3;break;}
    if(relative){
        const char *root="/sys/fs/cgroup";
        char *path=g_build_filename(root,relative,NULL);
        /* Reject noncanonical paths rather than escaping the cgroup mount. */
        char *canonical=g_canonicalize_filename(path,NULL);
        if(!strcmp(canonical,root)||g_str_has_prefix(canonical,"/sys/fs/cgroup/")){
            g_free(path);path=g_strdup(canonical);
            while(TRUE){
                char *max=g_build_filename(path,"memory.max",NULL);
                char *current=g_build_filename(path,"memory.current",NULL);
                guint64 limit=0,used=0;
                if(memory_number(max,&limit)){
                    if(!b.limited || limit<b.limit)b.limit=limit;
                    b.limited=TRUE;
                    if(memory_number(current,&used)){
                        guint64 free_bytes=memory_headroom(limit,used);
                        if(!b.measured || free_bytes<b.headroom)b.headroom=free_bytes;
                        b.measured=TRUE;
                    }
                }
                g_free(max);g_free(current);
                if(!strcmp(path,root))break;
                char *parent=g_path_get_dirname(path);g_free(path);path=parent;
            }
        }
        g_free(canonical);g_free(path);
    }
    g_strfreev(lines);g_free(membership);return b;
}
