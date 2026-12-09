/* SPDX-License-Identifier: GPL-2.0-or-later */
typedef struct {
    guint bit;
    const char *id, *json;
    WebKitUserContentFilter *filter;
} Filter;
/* Intentionally small built-in rules, not a comprehensive adblock list.
 * Full mode enables these resources. Compile once, apply before loading. */
static Filter filters[]={
    {MEDIA,"media-v1","[{\"trigger\":{\"url-filter\":\".*\",\"resource-type\":[\"media\"]},\"action\":{\"type\":\"block\"}}]",NULL},
    {FONTS,"fonts-v1","[{\"trigger\":{\"url-filter\":\".*\",\"resource-type\":[\"font\"]},\"action\":{\"type\":\"block\"}}]",NULL},
    {THIRD_SCRIPTS,"third-scripts-v1","[{\"trigger\":{\"url-filter\":\".*\",\"resource-type\":[\"script\"],\"load-type\":[\"third-party\"]},\"action\":{\"type\":\"block\"}}]",NULL},
    {THIRD_FRAMES,"third-frames-v1","[{\"trigger\":{\"url-filter\":\".*\",\"resource-type\":[\"child-document\"],\"load-type\":[\"third-party\"]},\"action\":{\"type\":\"block\"}}]",NULL},
    {TRACKERS,"tracker-domains-v1",
     "[{\"trigger\":{\"url-filter\":\"^https?://([a-z0-9-]+\\\\.)*doubleclick\\\\.net/\",\"load-type\":[\"third-party\"]},\"action\":{\"type\":\"block\"}},"
     "{\"trigger\":{\"url-filter\":\"^https?://([a-z0-9-]+\\\\.)*google-analytics\\\\.com/\",\"load-type\":[\"third-party\"]},\"action\":{\"type\":\"block\"}},"
     "{\"trigger\":{\"url-filter\":\"^https?://([a-z0-9-]+\\\\.)*googlesyndication\\\\.com/\",\"load-type\":[\"third-party\"]},\"action\":{\"type\":\"block\"}},"
     "{\"trigger\":{\"url-filter\":\"^https?://([a-z0-9-]+\\\\.)*adnxs\\\\.com/\",\"load-type\":[\"third-party\"]},\"action\":{\"type\":\"block\"}}]",NULL}
};
typedef struct { GMainLoop *loop; Filter *f; } Compile;
static void compiled(GObject *o,GAsyncResult *res,gpointer p){
    Compile *job=p;GError *e=NULL;
    job->f->filter=webkit_user_content_filter_store_save_finish(WEBKIT_USER_CONTENT_FILTER_STORE(o),res,&e);
    if(e){g_warning("Filter %s unavailable: %s",job->f->id,e->message);g_error_free(e);}
    g_main_loop_quit(job->loop);
}
static void loaded_filter(GObject *o,GAsyncResult *res,gpointer p){
    Compile *job=p;GError *e=NULL;
    WebKitUserContentFilterStore *store=WEBKIT_USER_CONTENT_FILTER_STORE(o);
    job->f->filter=webkit_user_content_filter_store_load_finish(store,res,&e);
    if(job->f->filter){g_main_loop_quit(job->loop);return;}
    g_clear_error(&e);
    GBytes *bytes=g_bytes_new_static(job->f->json,strlen(job->f->json));
    webkit_user_content_filter_store_save(store,job->f->id,bytes,NULL,compiled,job);g_bytes_unref(bytes);
}
static void filters_init(void){
    if(filters_busy)return;
    gboolean ready=TRUE;
    for(guint i=0;i<G_N_ELEMENTS(filters);i++)if(!filters[i].filter)ready=FALSE;
    if(ready)return;
    filters_busy=TRUE;
    if(win)gtk_widget_set_sensitive(win,FALSE);
    char *path=g_build_filename(g_get_user_cache_dir(),"kaarne-web","filters",NULL);
    if(g_mkdir_with_parents(path,0700)==0){
        WebKitUserContentFilterStore *store=webkit_user_content_filter_store_new(path);
        for(guint i=0;i<G_N_ELEMENTS(filters);i++){
            if(filters[i].filter)continue;
            Compile job={g_main_loop_new(NULL,FALSE),&filters[i]};
            webkit_user_content_filter_store_load(store,filters[i].id,NULL,loaded_filter,&job);
            g_main_loop_run(job.loop);g_main_loop_unref(job.loop);
        }
        g_object_unref(store);
    }
    g_free(path);if(win)gtk_widget_set_sensitive(win,TRUE);filters_busy=FALSE;
}
static void filters_cleanup(void){
    for(guint i=0;i<G_N_ELEMENTS(filters);i++)if(filters[i].filter)webkit_user_content_filter_unref(filters[i].filter);
}
static void filters_apply(Tab *t){
    WebKitUserContentManager *m=webkit_web_view_get_user_content_manager(t->view);
    webkit_user_content_manager_remove_all_filters(m);
    for(guint i=0;i<G_N_ELEMENTS(filters);i++){
        if(t->content&filters[i].bit)continue;
        if(filters[i].filter)webkit_user_content_manager_add_filter(m,filters[i].filter);
        else if(t==active())msg("Requested resource filter unavailable.");
    }
}
static char *site_key(const char *uri){
    if(!web_uri(uri))return NULL;
    GUri *u=g_uri_parse(uri,G_URI_FLAGS_NONE,NULL);if(!u)return NULL;
    const char *scheme=g_uri_get_scheme(u),*host=g_uri_get_host(u);int port=g_uri_get_port(u);
    if(port<0)port=!g_ascii_strcasecmp(scheme,"https")?443:80;
    char *origin=g_strdup_printf("%s://%s:%d",scheme,host,port);
    char *lower=g_ascii_strdown(origin,-1);
    char *hash=g_compute_checksum_for_string(G_CHECKSUM_SHA256,lower,-1);
    char *key=g_strconcat("Site-",hash,NULL);
    g_free(origin);g_free(lower);g_free(hash);g_uri_unref(u);return key;
}
static void apply_site(Tab *t,const char *uri){
    if(t->content_override)return;
    char *key=site_key(uri);if(!key)return;
    if(g_strcmp0(key,t->site)){
        g_free(t->site);t->site=g_strdup(key);
        guint next=default_content;
        if(!t->private_tab && g_key_file_has_key(records,key,"Content",NULL))
            next=(guint)g_key_file_get_integer(records,key,"Content",NULL)&(FULL_CONTENT|MOBILE);
        if(!t->private_tab && g_key_file_has_key(records,key,"Content",NULL) && g_key_file_get_integer(records,key,"ContentVersion",NULL)<3 && (next&JAVASCRIPT))next|=SERVICE_WORKERS;
        next=allowed_content(next);
        if(t->content!=next){t->content=next;apply_content(t);}
        if(!t->private_tab && t->view && g_key_file_has_key(records,key,"Zoom",NULL)){
            double z=g_key_file_get_double(records,key,"Zoom",NULL);
            if(z>=0.5 && z<=2.5)webkit_web_view_set_zoom_level(t->view,z);
        }
    }
    g_free(key);
}
static void remember_site(Tab *t){
    if(t->private_tab)return;
    char *key=site_key(t->uri);if(!key)return;
    g_key_file_set_integer(records,key,"Content",(int)t->content);
    g_key_file_set_integer(records,key,"ContentVersion",3);
    g_key_file_set_double(records,key,"Zoom",t->view?webkit_web_view_get_zoom_level(t->view):t->zoom);
    save_records();g_free(t->site);t->site=key;
}
static void update_security(Tab *t){
    const char *icon=NULL,*tip=NULL;
    if(t->private_tab){icon="user-invisible-symbolic";tip="Private tab — connection information";}
    else if(t->view && web_uri(t->uri)){
        GTlsCertificateFlags flags=0;GTlsCertificate *cert=NULL;
        gboolean verified=!webkit_web_view_is_loading(t->view) && !t->mixed_content &&
            webkit_web_view_get_tls_info(t->view,&cert,&flags) && !flags;
        icon=verified?"changes-prevent-symbolic":"dialog-warning-symbolic";
        tip=verified?"Verified HTTPS connection":"Connection not verified as HTTPS";
    }
    GtkEntry *entry=GTK_ENTRY(address);
    if(g_strcmp0(gtk_entry_get_icon_name(entry,GTK_ENTRY_ICON_PRIMARY),icon))
        gtk_entry_set_icon_from_icon_name(entry,GTK_ENTRY_ICON_PRIMARY,icon);
    char *old_tip=gtk_entry_get_icon_tooltip_text(entry,GTK_ENTRY_ICON_PRIMARY);
    if(g_strcmp0(old_tip,tip))gtk_entry_set_icon_tooltip_text(entry,GTK_ENTRY_ICON_PRIMARY,tip);
    g_free(old_tip);
}
static void mixed_content(WebKitWebView *v,WebKitInsecureContentEvent event,Tab *t){
    (void)v;(void)event;t->mixed_content=TRUE;
    if(t==active())update_security(t);
}

static void forget_site(void){
    Tab *t=active();if(!t || t->private_tab)return;
    char *key=site_key(t->uri);if(!key)return;
    g_key_file_remove_group(records,key,NULL);save_records();
    t->content_override=FALSE;g_clear_pointer(&t->site,g_free);
    apply_site(t,t->uri);schedule_session();
    msg("Saved website preferences removed; reload to apply.");
    g_free(key);
}
