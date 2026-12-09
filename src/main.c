/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <gtk/gtk.h>
#include <glib/gstdio.h>
#include <webkit2/webkit2.h>
#include "engine.inc"
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include "memory.inc"

#define MAX_TABS 128
#ifndef KAARNE_DEFAULT_EINK
#define KAARNE_DEFAULT_EINK 0
#endif
static int max_live=8;
static gboolean low_memory,very_low_memory,eink;
static guint web_memory_mb=160,network_memory_mb=48;
#define MAX_RECORDS 200

typedef enum {
    MOBILE=1<<0, JAVASCRIPT=1<<1, IMAGES=1<<2, MEDIA=1<<3,
    WEBGL=1<<4, WEBAUDIO=1<<5, WEBRTC=1<<6, AUTOPLAY=1<<7,
    FONTS=1<<8, THIRD_SCRIPTS=1<<9, THIRD_FRAMES=1<<10, TRACKERS=1<<11,
    SERVICE_WORKERS=1<<12, SPECULATION_PREFETCH=1<<13
} Content;
#define FULL_CONTENT (JAVASCRIPT|IMAGES|MEDIA|WEBGL|WEBAUDIO|WEBRTC|AUTOPLAY|FONTS|THIRD_SCRIPTS|THIRD_FRAMES|TRACKERS|SERVICE_WORKERS|SPECULATION_PREFETCH)
#define DEFAULT_CONTENT (MOBILE|JAVASCRIPT|IMAGES|MEDIA|WEBGL|WEBAUDIO|WEBRTC|FONTS|THIRD_SCRIPTS|THIRD_FRAMES|SERVICE_WORKERS)
static guint default_content=DEFAULT_CONTENT;
/* The PocketBook has no audio/video output worth supporting. The native
   Cortex-A8 package is always media-free, even with migrated settings.
   Compact desktop mode exercises exactly the same policy in CI. */
#define MEDIA_CONTENT (MEDIA|WEBAUDIO|WEBRTC|AUTOPLAY)
static gboolean reader_no_media(void){return KAARNE_DEFAULT_EINK || very_low_memory;}
static guint allowed_content(guint value){return reader_no_media()?value & ~MEDIA_CONTENT:value;}
static guint recommended_content(void){return allowed_content(very_low_memory && eink?DEFAULT_CONTENT & ~WEBGL:DEFAULT_CONTENT);}
static char *home_uri;
static guint search_engine;
static const char *search_prefixes[]={"https://duckduckgo.com/?q=","https://www.google.com/search?q=","https://www.bing.com/search?q=","https://search.brave.com/search?q="};
typedef struct {
    WebKitDownload *download; /* active only */
    char *name;
    double progress;
    gboolean failed;
} DownloadItem;
static GPtrArray *download_items;
static void show_reader(void);
static void show_passwords(void);
static void forget_site(void);
static char *site_key(const char *uri);
static void edit_search(void);
typedef struct {
    GtkWidget *page, *label, *placeholder;
    WebKitWebView *view;
    WebKitWebViewSessionState *session;
    GBytes *serialized;
    char *uri, *title;
    double zoom, magnification;
    guint content;
    gboolean pinned, private_tab, content_override, mixed_content, motion_applied, crashed;
    char *site;
    gint64 last_used;
} Tab;
static GtkApplication *app;
static GtkWidget *win, *tabs, *address, *status, *back, *forward;
static GtkWidget *tab_count, *reload_button, *menu_popover, *tabs_popover;
static WebKitWebContext *context;
static GKeyFile *records;
static char *record_path;
static gboolean reduce_motion;
static unsigned downloads;
static gboolean auto_unload, restore_sessions=TRUE, restoring, closing_window;
static guint session_timer, pressure_timer, context_timer, records_timer;
static void maybe_release_context(void);
static char *session_path,*session_digest;
static GQueue recently_closed=G_QUEUE_INIT;
static void schedule_session(void);
static void save_session(void);
static void restore_session(void);
static void request_close(Tab *t);
static void show_memory(void);
static void show_site_info(void);
static void show_permissions(void);
static void clear_data(void);
static void save_page(void);
static void show_downloads(void);
static void reopen_closed(void);
static guint64 available_kib(void);
static gboolean memory_tick(gpointer p);
static Tab *new_tab_full(const char *uri,WebKitWebView *related,gboolean private_tab);
static void apply_content(Tab *t);
static gboolean permission(WebKitWebView *v,WebKitPermissionRequest *request,Tab *t);
static void apply_site(Tab *t,const char *uri);
static void remember_site(Tab *t);
static void filters_apply(Tab *t);
static void filters_init(void);
static void filters_cleanup(void);
static gboolean filters_busy;
static void update_security(Tab *t);
static void mixed_content(WebKitWebView *v,WebKitInsecureContentEvent event,Tab *t);

static void msg(const char *s) {
    if(win && status){
        const char *value=s?s:"";
        if(g_strcmp0(gtk_label_get_text(GTK_LABEL(status)),value))gtk_label_set_text(GTK_LABEL(status),value);
        if(gtk_widget_get_visible(status)!=!!*value)gtk_widget_set_visible(status,!!*value);
    }
}
static void update_count(void);
static void show_tabs(void);
static void show_menu(void);
static void set_glyph(GtkWidget *w,const char *key);
static void show_settings(void);
static void set_eink(gboolean enabled);
static void set_motion(gboolean enabled);
static void show_content(gboolean defaults);
static void edit_home(void);
static gboolean confirm(const char *s);
static void command(GtkWidget *w,gpointer data);
static gboolean ensure_context(void);
static void unload(Tab *t);
static gboolean can_release(Tab *t);
static gboolean web_uri(const char *s) {
    if (!s) return FALSE;
    GUri *u=g_uri_parse(s,G_URI_FLAGS_NONE,NULL);
    if (!u) return FALSE;
    const char *scheme=g_uri_get_scheme(u), *host=g_uri_get_host(u);
    gboolean ok=scheme && host && *host &&
        (!g_ascii_strcasecmp(scheme,"http") || !g_ascii_strcasecmp(scheme,"https"));
    g_uri_unref(u); return ok;
}
static char *resolve(const char *input) {
    char *s=g_strdup(input); g_strstrip(s);
    if (!*s || !strcmp(s,"about:blank")) { g_free(s); return g_strdup("about:blank"); }
    if (web_uri(s)) return s;
    if (strstr(s,"://") || !g_ascii_strncasecmp(s,"javascript:",11) ||
        !g_ascii_strncasecmp(s,"data:",5) || !g_ascii_strncasecmp(s,"file:",5)) {
        g_free(s); return NULL;
    }
    if (!strpbrk(s," \t\r\n") && (strchr(s,'.') ||
        g_str_has_prefix(s,"localhost") || s[0]=='[')) {
        char *u=g_strconcat("https://",s,NULL);
        if (web_uri(u)) { g_free(s); return u; } g_free(u);
    }
    char *q=g_uri_escape_string(s,NULL,FALSE);
    char *u=g_strconcat(search_prefixes[search_engine],q,NULL);
    g_free(s); g_free(q); return u;
}
static int self_test(void) {
    const char *in[]={""," example.org ","https://example.org/a","two words",
        "JavaScript:alert(1)","file:///etc/passwd","https://","localhost:8080"};
    const char *out[]={"about:blank","https://example.org","https://example.org/a",
        "https://duckduckgo.com/?q=two%20words",NULL,NULL,NULL,"https://localhost:8080"};
    for (guint i=0;i<G_N_ELEMENTS(in);i++) {
        char *s=resolve(in[i]);
        if (g_strcmp0(s,out[i])) { g_printerr("Address test %u failed\n",i); g_free(s); return 1; }
        g_free(s);
    }
    if(memory_headroom(100,60)!=40 || memory_headroom(100,100)!=0 || memory_headroom(100,101)!=0)return 1;
    return 0;
}
static Tab *tab_at(int i) {
    GtkWidget *p=gtk_notebook_get_nth_page(GTK_NOTEBOOK(tabs),i);
    return p?g_object_get_data(G_OBJECT(p),"tab"):NULL;
}
static Tab *active(void) { return tabs?tab_at(gtk_notebook_get_current_page(GTK_NOTEBOOK(tabs))):NULL; }
static int count(void) { return gtk_notebook_get_n_pages(GTK_NOTEBOOK(tabs)); }
static int live(void) {
    int n=0; for(int i=0;i<count();i++) if(tab_at(i)->view) n++; return n;
}
static void free_tab(gpointer p) {
    Tab *t=p;
    if(t->session) webkit_web_view_session_state_unref(t->session);
    if(t->serialized)g_bytes_unref(t->serialized);
    g_free(t->site);g_free(t->uri); g_free(t->title); g_free(t);
}
static void save_records(void) {
    if(records_timer){g_source_remove(records_timer);records_timer=0;}
    gsize n=0; char *s=g_key_file_to_data(records,&n,NULL);
    GError *e=NULL;
    if(!g_file_set_contents_full(record_path,s,n,G_FILE_SET_CONTENTS_CONSISTENT,0600,&e)) {
        msg(e->message); g_error_free(e);
    }
    g_free(s);
}
/* History writes are coalesced on slow flash. Explicit changes to bookmarks,
 * preferences and history removal still persist immediately. */
static gboolean flush_history(gpointer p){
    (void)p;records_timer=0;save_records();return G_SOURCE_REMOVE;
}
static void remember(const char *key,const char *uri) {
    if(!web_uri(uri)) return;
    gsize n=0; char **old=g_key_file_get_string_list(records,"Browser",key,&n,NULL);
    if(n && !g_strcmp0(old[0],uri)){g_strfreev(old);return;}
    GPtrArray *list=g_ptr_array_new(); g_ptr_array_add(list,(gpointer)uri);
    for(gsize i=0;i<n && list->len<MAX_RECORDS;i++)
        if(web_uri(old[i]) && strcmp(old[i],uri)) g_ptr_array_add(list,old[i]);
    g_key_file_set_string_list(records,"Browser",key,(const char *const *)list->pdata,list->len);
    if(!strcmp(key,"History")){
        if(!records_timer)records_timer=g_timeout_add_seconds(5,flush_history,NULL);
    }else save_records();
    g_ptr_array_unref(list); g_strfreev(old);
}
static void refresh(Tab *t,gboolean force) {
    if(t->view && !t->crashed) {
        const char *u=webkit_web_view_get_uri(t->view), *s=webkit_web_view_get_title(t->view);
        if(u && g_strcmp0(u,t->uri)) { g_free(t->uri); t->uri=g_strdup(u); }
        if(s && *s && g_strcmp0(s,t->title)) { g_free(t->title); t->title=g_strdup(s); }
    }
    const char *s=t->crashed?"Web process stopped":t->title && *t->title?t->title:(t->uri && strcmp(t->uri,"about:blank")?t->uri:"New tab");
    char *caption=t->view || (!t->session && !web_uri(t->uri))?g_strdup(s):g_strdup_printf("[sleep] %s",s);
    if(g_strcmp0(gtk_label_get_text(GTK_LABEL(t->label)),caption))gtk_label_set_text(GTK_LABEL(t->label),caption);
    g_free(caption);
    if(t==active() || force) {
        const char *entry_uri=t->uri && strcmp(t->uri,"about:blank")?t->uri:"";
        if((force || !gtk_widget_has_focus(address)) && g_strcmp0(gtk_entry_get_text(GTK_ENTRY(address)),entry_uri))
            gtk_entry_set_text(GTK_ENTRY(address),entry_uri);
        gtk_widget_set_sensitive(back,t->view && webkit_web_view_can_go_back(t->view));
        gtk_widget_set_sensitive(forward,t->view && webkit_web_view_can_go_forward(t->view));
        update_security(t);
        if(t->private_tab){char *title=g_strdup_printf("Private — %s",s);gtk_window_set_title(GTK_WINDOW(win),title);g_free(title);}
        else gtk_window_set_title(GTK_WINDOW(win),s);
        if(reload_button) {
            GtkWidget *image=gtk_bin_get_child(GTK_BIN(reload_button));
            gboolean loading=t->view && webkit_web_view_is_loading(t->view);
            const char *icon=loading?"stop":"reload";
            if(g_strcmp0(g_object_get_data(G_OBJECT(image),"kw-icon"),icon)){
                set_glyph(image,icon);
                gtk_widget_set_tooltip_text(reload_button,loading?"Stop loading":"Reload");
            }
        }
    }
}
static void changed(WebKitWebView *v,GParamSpec *p,Tab *t) { (void)v;(void)p;refresh(t,FALSE); }
static void loaded(WebKitWebView *v,WebKitLoadEvent e,Tab *t) {
    if(t->crashed)return;
    if(e==WEBKIT_LOAD_STARTED || e==WEBKIT_LOAD_REDIRECTED){
        t->mixed_content=FALSE;
        apply_site(t,webkit_web_view_get_uri(v));
    }
    refresh(t,FALSE);
    if(e==WEBKIT_LOAD_COMMITTED && !t->private_tab) remember("History",webkit_web_view_get_uri(v));
    if(e==WEBKIT_LOAD_FINISHED || e==WEBKIT_LOAD_COMMITTED)schedule_session();
    if(t==active() && e==WEBKIT_LOAD_STARTED) msg("Loading...");
    if(t==active() && e==WEBKIT_LOAD_COMMITTED) {
        const char *u=webkit_web_view_get_uri(v);
        msg(u && g_str_has_prefix(u,"http://")?"HTTP: not encrypted":"");
    }
}
static gboolean failed(WebKitWebView *v,WebKitLoadEvent event,const char *uri,GError *e,Tab *t) {
    (void)v;(void)event;(void)uri; if(t==active())msg(e->message); return FALSE;
}
static gboolean tls_failed(WebKitWebView *v,const char *uri,GTlsCertificate *c,GTlsCertificateFlags f,Tab *t) {
    (void)v;(void)uri;(void)c;(void)f;
    if(t==active())msg("TLS certificate rejected. Check the system clock.");
    return FALSE;
}
static gboolean recover_crashed(gpointer p){
    GtkWidget *page=p;
    if(!win || !tabs || closing_window || gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page)<0)return G_SOURCE_REMOVE;
    Tab *t=g_object_get_data(G_OBJECT(page),"tab");
    if(t && t->crashed && t->view){
        unload(t);
        if(t==active())msg("Web process stopped. Tap Retry to reload; unsaved page state may be lost.");
    }
    return G_SOURCE_REMOVE;
}
static void terminated(WebKitWebView *v,WebKitWebProcessTerminationReason reason,Tab *t) {
    (void)v;g_warning("Web process terminated: %d",(int)reason);
    t->crashed=TRUE;
    if(t==active()){refresh(t,TRUE);msg("Web process stopped.");}
    /* Destroy the view after returning from WebKit's signal stack. */
    g_idle_add_full(G_PRIORITY_DEFAULT_IDLE,recover_crashed,g_object_ref(t->page),g_object_unref);
}
static void apply_motion(Tab *t) {
    if(!t->view || t->motion_applied==reduce_motion)return;
    t->motion_applied=reduce_motion;
    WebKitUserContentManager *m=webkit_web_view_get_user_content_manager(t->view);
    webkit_user_content_manager_remove_all_style_sheets(m);
    if(reduce_motion) {
        WebKitUserStyleSheet *s=webkit_user_style_sheet_new(
            "* {scroll-behavior:auto!important;animation-duration:0.01ms!important;"
            "animation-iteration-count:1!important;transition-duration:0.01ms!important;}",
            WEBKIT_USER_CONTENT_INJECT_ALL_FRAMES,WEBKIT_USER_STYLE_LEVEL_USER,NULL,NULL);
        webkit_user_content_manager_add_style_sheet(m,s);
        webkit_user_style_sheet_unref(s);
    }
}
static Tab *new_tab(const char *uri,WebKitWebView *related);
static void close_tab(Tab *t);
static void ready(WebKitWebView *v,Tab *t) {
    gtk_widget_show(GTK_WIDGET(v));
    gtk_notebook_set_current_page(GTK_NOTEBOOK(tabs),gtk_notebook_page_num(GTK_NOTEBOOK(tabs),t->page));
}
static GtkWidget *popup(WebKitWebView *v,WebKitNavigationAction *a,Tab *t) {
    if(t!=active() || !webkit_navigation_action_is_user_gesture(a))return NULL;
    Tab *p=new_tab("about:blank",v);
    return p?GTK_WIDGET(p->view):NULL;
}
static void close_requested(WebKitWebView *v,Tab *t) {(void)v;close_tab(t);}
/* Only change named resource features exposed by this engine build. */
static void apply_resource_features(WebKitSettings *settings,guint content){
    WebKitFeatureList *list=webkit_settings_get_all_features();
    for(gsize i=0;i<webkit_feature_list_get_length(list);i++){
        WebKitFeature *feature=webkit_feature_list_get(list,i);
        const char *id=webkit_feature_get_identifier(feature);
        if(!g_strcmp0(g_getenv("KAARNE_WEB_SOFTWARE_CANVAS"),"1") &&
           (!g_strcmp0(id,"CanvasUsesAcceleratedDrawing") || !g_strcmp0(id,"CanvasUsesAcceleratedDrawingEnabled")))
            webkit_settings_set_feature_enabled(settings,feature,FALSE);
        else if(!g_strcmp0(id,"ServiceWorkers") || !g_strcmp0(id,"ServiceWorkersEnabled"))
            webkit_settings_set_feature_enabled(settings,feature,!!(content&SERVICE_WORKERS));
        else if(!g_strcmp0(id,"SpeculationRulesPrefetch") || !g_strcmp0(id,"SpeculationRulesPrefetchEnabled") ||
                !g_strcmp0(id,"LinkPrefetch") || !g_strcmp0(id,"LinkPrefetchEnabled"))
            webkit_settings_set_feature_enabled(settings,feature,!!(content&SPECULATION_PREFETCH));
        else if(reader_no_media() && (!g_strcmp0(id,"WebCodecsAudio") || !g_strcmp0(id,"WebCodecsAudioEnabled") ||
                !g_strcmp0(id,"WebCodecsVideo") || !g_strcmp0(id,"WebCodecsVideoEnabled") ||
                !g_strcmp0(id,"EncryptedMediaAPI") || !g_strcmp0(id,"EncryptedMediaAPIEnabled") ||
                !g_strcmp0(id,"MediaSourceInWorker") || !g_strcmp0(id,"MediaSourceInWorkerEnabled")))
            webkit_settings_set_feature_enabled(settings,feature,FALSE);
        else if(very_low_memory && eink && (!g_strcmp0(id,"Notifications") || !g_strcmp0(id,"NotificationsEnabled") ||
                 !g_strcmp0(id,"PDFJSViewer") || !g_strcmp0(id,"PDFJSViewerEnabled")))
            webkit_settings_set_feature_enabled(settings,feature,FALSE);
    }
    webkit_feature_list_unref(list);
}
static void disable_reader_media(WebKitSettings *s){
    if(!reader_no_media())return;
    webkit_settings_set_enable_media(s,FALSE);
    webkit_settings_set_enable_webaudio(s,FALSE);
    webkit_settings_set_enable_webrtc(s,FALSE);
    g_object_set(s,"enable-media-stream",FALSE,"enable-mediasource",FALSE,
        "enable-media-capabilities",FALSE,"enable-encrypted-media",FALSE,NULL);
    /* Stock WebKit 2.54 may expose MSE even when its preference is false.
       No JS shims: the reader build removes MSE at compile time. */
}
static void apply_content(Tab *t) {
    t->content=allowed_content(t->content);
    if(!t->view)return;
    WebKitSettings *s=webkit_web_view_get_settings(t->view);
    webkit_settings_set_user_agent(s,NULL);
    if(t->content & MOBILE){
        /* Request a mobile representation using the actual WebKit version.
         * The server can ignore this hint; viewport behavior is engine/site-defined. */
        const char *ua=webkit_settings_get_user_agent(s);
        const char *end=ua?strchr(ua,')'):NULL;
        if(end){
            char *mobile=g_strconcat("Mozilla/5.0 (Linux; Android 10; Mobile)",end+1," Mobile",NULL);
            webkit_settings_set_user_agent(s,mobile);g_free(mobile);
        }
    }
    webkit_settings_set_enable_javascript(s,!!(t->content & JAVASCRIPT));
    webkit_settings_set_auto_load_images(s,!!(t->content & IMAGES));
    webkit_settings_set_enable_media(s,!!(t->content & MEDIA));
    webkit_settings_set_enable_webgl(s,!!(t->content & WEBGL));
    webkit_settings_set_enable_webaudio(s,!!(t->content & WEBAUDIO));
    webkit_settings_set_enable_webrtc(s,!!(t->content & WEBRTC));
    /* The RTC setter enables capture when true, but does not disable it
       when false. Keep the two settings consistent. */
    g_object_set(s,"enable-media-stream",!!(t->content & WEBRTC),NULL);
    webkit_settings_set_media_playback_requires_user_gesture(s,!(t->content & AUTOPLAY));
    apply_resource_features(s,t->content);
    disable_reader_media(s);
    filters_apply(t);
}
static void apply_profile(Tab *t) {
    if(!t || !t->view)return;
    WebKitSettings *s=webkit_web_view_get_settings(t->view);
    webkit_settings_set_hardware_acceleration_policy(s,eink ?
        WEBKIT_HARDWARE_ACCELERATION_POLICY_NEVER : WEBKIT_HARDWARE_ACCELERATION_POLICY_ON_DEMAND);
    webkit_settings_set_enable_smooth_scrolling(s,!eink);
    webkit_settings_set_enable_page_cache(s,!low_memory);
    apply_motion(t);
}
static gboolean policy(WebKitWebView *v,WebKitPolicyDecision *d,WebKitPolicyDecisionType type,Tab *t) {
    (void)v;
    if(type==WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION){
        WebKitNavigationAction *action=webkit_navigation_policy_decision_get_navigation_action(WEBKIT_NAVIGATION_POLICY_DECISION(d));
        if(webkit_navigation_action_get_navigation_type(action)==WEBKIT_NAVIGATION_TYPE_FORM_RESUBMITTED){
            GtkWidget *page=g_object_ref(t->page);
            gboolean ok=t==active() && confirm("Resubmit the previous form? This may repeat a purchase, message or other action.");
            if(!win || closing_window || gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page)<0)ok=FALSE;
            else {Tab *current=g_object_get_data(G_OBJECT(page),"tab");if(current->view!=v || current!=active())ok=FALSE;}
            g_object_unref(page);
            if(!ok){webkit_policy_decision_ignore(d);return TRUE;}
        }
    }
    if(type==WEBKIT_POLICY_DECISION_TYPE_RESPONSE){
        WebKitResponsePolicyDecision *response=WEBKIT_RESPONSE_POLICY_DECISION(d);
        WebKitURIResponse *resource=webkit_response_policy_decision_get_response(response);
        const char *mime=resource?webkit_uri_response_get_mime_type(resource):NULL;
        /* On a reader, save top-level PDFs instead of instantiating PDF.js.
           Do not automatically execute or open downloaded files. */
        gboolean pdf=very_low_memory && eink && !g_ascii_strcasecmp(mime?mime:"","application/pdf") &&
            webkit_response_policy_decision_is_main_frame_main_resource(response);
        if(pdf || !webkit_response_policy_decision_is_mime_type_supported(response)){
            webkit_policy_decision_download(d);return TRUE;
        }
    }
    return FALSE;
}
static void placeholder(Tab *t){
    if(t->placeholder)return;
    GtkWidget *box=gtk_box_new(GTK_ORIENTATION_VERTICAL,12);
    gtk_widget_set_valign(box,GTK_ALIGN_CENTER);gtk_widget_set_halign(box,GTK_ALIGN_CENTER);
    gtk_widget_set_margin_start(box,24);gtk_widget_set_margin_end(box,24);
    gboolean suspended=t->crashed || t->session || web_uri(t->uri);
    GtkWidget *title=gtk_label_new(t->crashed?"Web process stopped":suspended?"Tab unloaded":"Kaarne Web");
    gtk_style_context_add_class(gtk_widget_get_style_context(title),"kw-heading");
    gtk_box_pack_start(GTK_BOX(box),title,FALSE,FALSE,0);
    GtkWidget *button=gtk_button_new_with_label(t->crashed?"Retry":suspended?"Restore tab":"Bookmarks");
    gtk_widget_set_size_request(button,180,64);
    gtk_style_context_add_class(gtk_widget_get_style_context(button),"kw-control");
    g_signal_connect(button,"clicked",G_CALLBACK(command),suspended?"reload":"Bookmarks");
    gtk_box_pack_start(GTK_BOX(box),button,FALSE,FALSE,0);
    if(!suspended){
        GtkWidget *history=gtk_button_new_with_label("History");gtk_widget_set_size_request(history,180,64);
        gtk_style_context_add_class(gtk_widget_get_style_context(history),"kw-control");
        g_signal_connect(history,"clicked",G_CALLBACK(command),"History");
        gtk_box_pack_start(GTK_BOX(box),history,FALSE,FALSE,0);
    }
    t->placeholder=box;
    gtk_box_pack_start(GTK_BOX(t->page),box,TRUE,TRUE,0);gtk_widget_show_all(box);
}
static void setup(Tab *t,WebKitWebView *related) {
    t->crashed=FALSE;
    if(t->placeholder){gtk_widget_destroy(t->placeholder);t->placeholder=NULL;}
    WebKitUserContentManager *manager=webkit_user_content_manager_new();
    WebKitSettings *s=webkit_settings_new();
    /* Supply preferences during construction, before the first document
       or worker can observe the default media capabilities. */
    disable_reader_media(s);
    apply_resource_features(s,allowed_content(t->content));
    if(related)t->view=WEBKIT_WEB_VIEW(g_object_new(WEBKIT_TYPE_WEB_VIEW,"related-view",related,
        "user-content-manager",manager,"settings",s,NULL));
    else t->view=WEBKIT_WEB_VIEW(g_object_new(WEBKIT_TYPE_WEB_VIEW,"web-context",context,
        "is-ephemeral",t->private_tab,"user-content-manager",manager,"settings",s,NULL));
    g_object_unref(manager);
    g_object_unref(s);
    s=webkit_web_view_get_settings(t->view);
    webkit_settings_set_javascript_can_open_windows_automatically(s,FALSE);
    webkit_settings_set_enable_site_specific_quirks(s,TRUE);
    webkit_web_view_set_zoom_level(t->view,t->zoom);
    if(t->magnification>0 && g_object_class_find_property(G_OBJECT_GET_CLASS(t->view),"magnification"))
        g_object_set(t->view,"magnification",t->magnification,NULL);
    t->motion_applied=FALSE; /* new content manager has no styles */
    apply_content(t);
    apply_profile(t);
    g_signal_connect(t->view,"decide-policy",G_CALLBACK(policy),t);
    g_signal_connect(t->view,"permission-request",G_CALLBACK(permission),t);
    g_signal_connect(t->view,"insecure-content-detected",G_CALLBACK(mixed_content),t);
    g_signal_connect(t->view,"notify::title",G_CALLBACK(changed),t);
    g_signal_connect(t->view,"notify::uri",G_CALLBACK(changed),t);
    g_signal_connect(t->view,"notify::is-loading",G_CALLBACK(changed),t);
    g_signal_connect(t->view,"load-changed",G_CALLBACK(loaded),t);
    g_signal_connect(t->view,"load-failed",G_CALLBACK(failed),t);
    g_signal_connect(t->view,"load-failed-with-tls-errors",G_CALLBACK(tls_failed),t);
    g_signal_connect(t->view,"web-process-terminated",G_CALLBACK(terminated),t);
    g_signal_connect(t->view,"create",G_CALLBACK(popup),t);
    g_signal_connect(t->view,"close",G_CALLBACK(close_requested),t);
    gtk_box_pack_start(GTK_BOX(t->page),GTK_WIDGET(t->view),TRUE,TRUE,0);
    if(related)g_signal_connect(t->view,"ready-to-show",G_CALLBACK(ready),t);
    else gtk_widget_show(GTK_WIDGET(t->view));
}
static gboolean can_release(Tab *t){
    return t && t->view && !t->crashed && !t->pinned && !downloads &&
        !webkit_web_view_is_loading(t->view) && !webkit_web_view_is_playing_audio(t->view) &&
        webkit_web_view_get_camera_capture_state(t->view)==WEBKIT_MEDIA_CAPTURE_STATE_NONE &&
        webkit_web_view_get_microphone_capture_state(t->view)==WEBKIT_MEDIA_CAPTURE_STATE_NONE &&
        webkit_web_view_get_display_capture_state(t->view)==WEBKIT_MEDIA_CAPTURE_STATE_NONE;
}
static gboolean can_unload(Tab *t){return t!=active() && can_release(t);}
static gboolean has_room(gboolean ask) {
    guint64 avail=available_kib();
    gboolean pressure=low_memory && avail>0 && avail<(live()>0?40:20)*1024;
    if(live()<max_live && !pressure)return TRUE;
    Tab *victim=NULL;
    if(ask)for(int i=0;i<count();i++){
        Tab *t=tab_at(i);
        if(can_unload(t) && (!victim || t->last_used<victim->last_used))victim=t;
    }
    if(victim){
        GtkWidget *page=g_object_ref(victim->page);
        gboolean ok=auto_unload || confirm("Unload the least recently used background tab? Unsaved forms, media and live page state may be lost.");
        int i=gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page);
        if(ok && i>=0 && can_unload(tab_at(i)))unload(tab_at(i));
        g_object_unref(page);
        if(live()<max_live){
            guint64 after=available_kib();
            if(!pressure || !after || after>=20*1024)return TRUE;
            msg("Memory reclamation pending. Retry when memory is available.");return FALSE;
        }
    }
    if(live()<max_live && !victim && !pressure)return TRUE;
    msg(pressure?"Low available memory. Close or unload a background tab.":"Live tab limit reached. Close a tab or unload an eligible background tab.");
    return FALSE;
}
static void unload(Tab *t) {
    if(!t->view)return;
    if(!t->crashed)refresh(t,FALSE);
    /* Bound opaque history retained by unloaded tabs; do not keep live engine
     * session objects indefinitely. Restore by URL if the budget is exhausted. */
    if(t->session){webkit_web_view_session_state_unref(t->session);t->session=NULL;}
    g_clear_pointer(&t->serialized,g_bytes_unref);
    guint64 avail=low_memory?available_kib():0;
    /* Avoid transient serialization allocations during acute pressure.
       Never persist opaque state to disk. */
    WebKitWebViewSessionState *state=t->crashed || (avail && avail<20*1024)?NULL:webkit_web_view_get_session_state(t->view);
    if(state){
        GBytes *bytes=webkit_web_view_session_state_serialize(state);
        webkit_web_view_session_state_unref(state);
        if(bytes){
            gsize used=0,size=g_bytes_get_size(bytes);
            for(int i=0;i<count();i++){
                Tab *other=tab_at(i);
                if(other!=t && other->serialized)used+=g_bytes_get_size(other->serialized);
            }
            if(size && size<=256*1024 && used+size<=2*1024*1024)t->serialized=bytes;
            else g_bytes_unref(bytes);
        }
    }
    t->zoom=webkit_web_view_get_zoom_level(t->view);
    if(g_object_class_find_property(G_OBJECT_GET_CLASS(t->view),"magnification"))
        g_object_get(t->view,"magnification",&t->magnification,NULL);
    GtkWidget *v=GTK_WIDGET(t->view);t->view=NULL;
    g_signal_handlers_disconnect_by_data(v,t);gtk_widget_destroy(v);
    placeholder(t);refresh(t,FALSE);schedule_session();maybe_release_context();
}
static gboolean resume(Tab *t,gboolean load_current) {
    if(t->view)return TRUE;
    GtkWidget *page=g_object_ref(t->page);
    gboolean room=has_room(TRUE);
    if(!room || !win || closing_window || gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page)<0 || !ensure_context()){
        g_object_unref(page);return FALSE;
    }
    if(!win || closing_window || gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page)<0){g_object_unref(page);return FALSE;}
    t=g_object_get_data(G_OBJECT(page),"tab");g_object_unref(page);
    if(t->view)return TRUE;
    setup(t,NULL);
    if(t->serialized){
        t->session=webkit_web_view_session_state_new(t->serialized);
        g_bytes_unref(t->serialized);t->serialized=NULL;
    }
    if(t->session) {
        webkit_web_view_restore_session_state(t->view,t->session);
        WebKitBackForwardListItem *item=webkit_back_forward_list_get_current_item(webkit_web_view_get_back_forward_list(t->view));
        webkit_web_view_session_state_unref(t->session);t->session=NULL;
        if(item && load_current){webkit_web_view_go_to_back_forward_list_item(t->view,item);return TRUE;}
    }
    if(load_current)webkit_web_view_load_uri(t->view,t->uri?t->uri:"about:blank");
    return TRUE;
}
static gboolean restore(Tab *t){return resume(t,TRUE);}
static void switched(GtkNotebook *n,GtkWidget *p,guint i,gpointer data) {
    (void)n;(void)i;(void)data;Tab *t=g_object_get_data(G_OBJECT(p),"tab");
    if(t){
        t->last_used=g_get_monotonic_time();
        refresh(t,TRUE);schedule_session();
        msg(!t->view && (t->session || web_uri(t->uri))?"Tab unloaded. Tap Reload to restore.":
            t->uri && g_str_has_prefix(t->uri,"http://")?"HTTP: not encrypted":"");
    }
}
static Tab *new_tab(const char *uri,WebKitWebView *related){return new_tab_full(uri,related,FALSE);}
static Tab *new_tab_full(const char *uri,WebKitWebView *related,gboolean private_tab) {
    if(filters_busy)return NULL;
    if(count()>=MAX_TABS){msg("Tab limit reached.");return NULL;}
    gboolean needs_view=related || strcmp(uri,"about:blank");
    if(needs_view){
        /* A user-initiated popup may need its opener for authentication.
         * Allow one extra view in the one-slot profile, only with headroom.
         * No automatic unload of the opener and no third live view. */
        guint64 avail=related?available_kib():0;
        gboolean transient=related && very_low_memory && max_live==1 && live()==1 && avail>=64*1024;
        if((!transient && !has_room(!related)) || !ensure_context())return NULL;
    }
    Tab *t=g_new0(Tab,1);t->uri=g_strdup(uri);t->zoom=1;t->magnification=1;
    t->last_used=g_get_monotonic_time();t->content=default_content;t->private_tab=private_tab;
    if(related)for(int n=0;n<count();n++)if(tab_at(n)->view==related){
        t->content=tab_at(n)->content;t->private_tab=tab_at(n)->private_tab;break;
    }
    t->page=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);t->label=gtk_label_new("New tab");
    gtk_label_set_max_width_chars(GTK_LABEL(t->label),14);
    gtk_label_set_ellipsize(GTK_LABEL(t->label),PANGO_ELLIPSIZE_END);
    g_object_set_data_full(G_OBJECT(t->page),"tab",t,free_tab);
    if(needs_view)setup(t,related);else placeholder(t);
    gtk_widget_show(t->page);gtk_widget_show(t->label);
    int i=gtk_notebook_append_page(GTK_NOTEBOOK(tabs),t->page,t->label);
    if(!related){
        gtk_notebook_set_current_page(GTK_NOTEBOOK(tabs),i);
        if(t->view)webkit_web_view_load_uri(t->view,uri);
        refresh(t,TRUE);
    }
    update_count();schedule_session();
    return t;
}
static void close_tab(Tab *t) {
    if(!t)return;
    if(!t->private_tab && web_uri(t->uri)){
        g_queue_push_head(&recently_closed,g_strdup(t->uri));
        if(g_queue_get_length(&recently_closed)>32)g_free(g_queue_pop_tail(&recently_closed));
    }
    if(t->view)g_signal_handlers_disconnect_by_data(t->view,t);
    int i=gtk_notebook_page_num(GTK_NOTEBOOK(tabs),t->page);
    if(i>=0){
        /* The tab picker can hold a reference to the page. Destroy the view now. */
        g_object_ref(t->page);
        GtkWidget *page=t->page;
        gtk_notebook_remove_page(GTK_NOTEBOOK(tabs),i);
        gtk_widget_destroy(page);g_object_unref(page);
    }
    if(!count())new_tab("about:blank",NULL);
    update_count();schedule_session();maybe_release_context();
}
static void request_close(Tab *t){
    if(!t)return;
    if(t->view)webkit_web_view_try_close(t->view);
    else close_tab(t);
}
static void navigate(const char *uri) {
    Tab *t=active();
    if(!t){new_tab(uri,NULL);return;}
    if(!t->view && !strcmp(uri,"about:blank") && !t->session && !web_uri(t->uri)){
        gtk_widget_grab_focus(address);return;
    }
    GtkWidget *page=g_object_ref(t->page);
    gboolean resumed=!filters_busy && resume(t,FALSE);
    t=win && !closing_window && gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page)>=0?g_object_get_data(G_OBJECT(page),"tab"):NULL;
    g_object_unref(page);
    if(!resumed || !t || t!=active() || !t->view)return;
    apply_site(t,uri);
    gtk_widget_grab_focus(GTK_WIDGET(t->view));
    webkit_web_view_load_uri(t->view,uri);
}
static void entered(GtkEntry *e,gpointer data) {
    (void)data;char *u=resolve(gtk_entry_get_text(e));
    if(u){navigate(u);g_free(u);}else msg("Invalid or unsupported address.");
}
static gboolean confirm(const char *s) {
    GtkWidget *d=gtk_message_dialog_new(GTK_WINDOW(win),GTK_DIALOG_MODAL,GTK_MESSAGE_QUESTION,GTK_BUTTONS_NONE,"%s",s);
    gtk_window_set_title(GTK_WINDOW(d),"Confirm action");
    gtk_dialog_add_button(GTK_DIALOG(d),"_Cancel",GTK_RESPONSE_CANCEL);
    gtk_dialog_add_button(GTK_DIALOG(d),"_Proceed",GTK_RESPONSE_OK);
    gtk_dialog_set_default_response(GTK_DIALOG(d),GTK_RESPONSE_CANCEL);
    gboolean ok=gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_OK;gtk_widget_destroy(d);return ok;
}
static void list_records(const char *key) {
    gsize n=0;char **list=g_key_file_get_string_list(records,"Browser",key,&n,NULL);
    GtkWidget *d=gtk_dialog_new_with_buttons(key,GTK_WINDOW(win),GTK_DIALOG_MODAL,"Cancel",GTK_RESPONSE_CANCEL,"Open",GTK_RESPONSE_ACCEPT,NULL);
    gtk_window_set_default_size(GTK_WINDOW(d),440,460);
    gtk_dialog_add_button(GTK_DIALOG(d),"Remove",1);
    gtk_style_context_add_class(gtk_widget_get_style_context(d),"kw-dialog");
    GtkWidget *scroll=gtk_scrolled_window_new(NULL,NULL),*box=gtk_list_box_new();
    for(gsize i=0;i<n;i++){
        GtkWidget *l=gtk_label_new(list[i]);gtk_label_set_xalign(GTK_LABEL(l),0);
        gtk_label_set_ellipsize(GTK_LABEL(l),PANGO_ELLIPSIZE_END);
        gtk_widget_set_size_request(l,-1,64);
        gtk_widget_set_margin_start(l,16);gtk_widget_set_margin_end(l,16);
        gtk_container_add(GTK_CONTAINER(box),l);
    }
    gtk_container_add(GTK_CONTAINER(scroll),box);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(d))),scroll,TRUE,TRUE,0);
    gtk_widget_show_all(d);
    int response=gtk_dialog_run(GTK_DIALOG(d));
    GtkListBoxRow *row=gtk_list_box_get_selected_row(GTK_LIST_BOX(box));
    int i=row?gtk_list_box_row_get_index(row):-1;
    if(i>=0 && (gsize)i<n){
        if(response==GTK_RESPONSE_ACCEPT && web_uri(list[i]))navigate(list[i]);
        else if(response==1 && confirm("Remove the selected entry?")){
            GPtrArray *next=g_ptr_array_new();
            for(gsize j=0;j<n;j++)if(j!=(gsize)i)g_ptr_array_add(next,list[j]);
            g_key_file_set_string_list(records,"Browser",key,(const char *const *)next->pdata,next->len);
            save_records();g_ptr_array_unref(next);
        }
    }
    gtk_widget_destroy(d);g_strfreev(list);
}
static void find_text(void) {
    GtkWidget *d=gtk_dialog_new_with_buttons("Find on page",GTK_WINDOW(win),GTK_DIALOG_MODAL,
        "Cancel",GTK_RESPONSE_CANCEL,"Find",GTK_RESPONSE_ACCEPT,NULL);
    GtkWidget *e=gtk_entry_new();gtk_entry_set_activates_default(GTK_ENTRY(e),TRUE);
    gtk_dialog_set_default_response(GTK_DIALOG(d),GTK_RESPONSE_ACCEPT);
    gtk_container_add(GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(d))),e);
    gtk_widget_show_all(d);
    if(gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT){
        Tab *t=active();const char *q=gtk_entry_get_text(GTK_ENTRY(e));
        if(t && t->view){
            WebKitFindController *f=webkit_web_view_get_find_controller(t->view);
            if(*q)webkit_find_controller_search(f,q,WEBKIT_FIND_OPTIONS_CASE_INSENSITIVE|WEBKIT_FIND_OPTIONS_WRAP_AROUND,1000);
            else webkit_find_controller_search_finish(f);
        }
    }
    gtk_widget_destroy(d);
}
static void command(GtkWidget *w,gpointer data) {
    (void)w;const char *cmd=data;Tab *t=active();
    if(filters_busy)return;
    if(!strcmp(cmd,"tabs"))show_tabs();
    else if(!strcmp(cmd,"menu"))show_menu();
    else if(!strcmp(cmd,"settings"))show_settings();
    else if(!strcmp(cmd,"content"))show_content(FALSE);
    else if(!strcmp(cmd,"default-content"))show_content(TRUE);
    else if(!strcmp(cmd,"home-edit"))edit_home();
    else if(!strcmp(cmd,"memory"))show_memory();
    else if(!strcmp(cmd,"site-info"))show_site_info();
    else if(!strcmp(cmd,"permissions"))show_permissions();
    else if(!strcmp(cmd,"clear-data"))clear_data();
    else if(!strcmp(cmd,"save-page"))save_page();
    else if(!strcmp(cmd,"reader"))show_reader();
    else if(!strcmp(cmd,"passwords"))show_passwords();
    else if(!strcmp(cmd,"forget-site"))forget_site();
    else if(!strcmp(cmd,"search-edit"))edit_search();
    else if(!strcmp(cmd,"downloads"))show_downloads();
    else if(!strcmp(cmd,"reopen"))reopen_closed();
    else if(!strcmp(cmd,"private"))new_tab_full("about:blank",NULL,TRUE);
    else if(!strcmp(cmd,"fullscreen")){
        GdkWindow *g=gtk_widget_get_window(win);
        if(g && (gdk_window_get_state(g)&GDK_WINDOW_STATE_FULLSCREEN))gtk_window_unfullscreen(GTK_WINDOW(win));
        else gtk_window_fullscreen(GTK_WINDOW(win));
    }
    else if(!strcmp(cmd,"home")){
        navigate(home_uri?home_uri:"about:blank");
        if(!home_uri || !strcmp(home_uri,"about:blank"))gtk_widget_grab_focus(address);
    }else if(!strcmp(cmd,"new")){
        if(new_tab("about:blank",NULL)){gtk_widget_grab_focus(address);gtk_editable_select_region(GTK_EDITABLE(address),0,-1);}
    }else if(!strcmp(cmd,"close")){if(!downloads || confirm("Downloads are running. Close tab anyway?"))request_close(active());}
    else if(!strcmp(cmd,"History")||!strcmp(cmd,"Bookmarks"))list_records(cmd);
    else if(!strcmp(cmd,"bookmark")){
        if(t && web_uri(t->uri) && (!t->private_tab || confirm("Save this private tab URL to permanent bookmarks?"))){
            remember("Bookmarks",t->uri);msg("Bookmark saved.");
        }
    }
    else if(!strcmp(cmd,"motion")){
        set_motion(!reduce_motion);
    }else if(!strcmp(cmd,"eink")){
        set_eink(!eink);
    }else if(!strcmp(cmd,"clear-history")){
        if(confirm("Clear browsing history?")){
            g_key_file_remove_key(records,"Browser","History",NULL);save_records();msg("History cleared.");
        }
    }else if(!strcmp(cmd,"unload")){
        if(downloads){msg("Wait for downloads to finish.");return;}
        if(confirm("Unload background tabs? Unsaved forms and live page state may be lost."))
            for(int i=0;i<count();i++)if(can_unload(tab_at(i)))unload(tab_at(i));
    }else if(!strcmp(cmd,"suspend")){
        if(!can_release(t)){msg("Cannot unload a protected, loading, recording, playing or downloading page.");return;}
        GtkWidget *page=g_object_ref(t->page);
        gboolean ok=confirm("Unload this page to free memory? The tab remains; unsaved forms and live state may be lost.");
        t=win && !closing_window && gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page)>=0?g_object_get_data(G_OBJECT(page),"tab"):NULL;
        if(ok && t==active() && can_release(t)){unload(t);msg("Page unloaded. Tap Restore tab or Reload to return.");}
        g_object_unref(page);
    }else if(!strcmp(cmd,"reload")){
        if(t && !t->view){
            if(t->crashed || t->session || web_uri(t->uri))restore(t);
        }else if(t && t->crashed)msg("Wait for the stopped web process to be released, then retry.");
        else if(t && webkit_web_view_is_loading(t->view))webkit_web_view_stop_loading(t->view);
        else if(t)webkit_web_view_reload(t->view);
    }else if(t && t->view){
        if(!strcmp(cmd,"find-end"))webkit_find_controller_search_finish(webkit_web_view_get_find_controller(t->view));
        else if(!strcmp(cmd,"zoom-reset")){
            webkit_web_view_set_zoom_level(t->view,1.0);
            if(g_object_class_find_property(G_OBJECT_GET_CLASS(t->view),"magnification"))
                g_object_set(t->view,"magnification",1.0,NULL);
        }
        else if(!strcmp(cmd,"back"))webkit_web_view_go_back(t->view);
        else if(!strcmp(cmd,"forward"))webkit_web_view_go_forward(t->view);
        else if(!strcmp(cmd,"find"))find_text();
        else if(!strcmp(cmd,"find-next"))webkit_find_controller_search_next(webkit_web_view_get_find_controller(t->view));
        else if(!strcmp(cmd,"zoom-in")||!strcmp(cmd,"zoom-out")){
            double z=webkit_web_view_get_zoom_level(t->view);
            webkit_web_view_set_zoom_level(t->view,CLAMP(z+(!strcmp(cmd,"zoom-in")?0.1:-0.1),0.5,2.5));
        }else if(!strcmp(cmd,"page-up")||!strcmp(cmd,"page-down")){
            /* Isolated-world evaluation does not alter the page's script globals.
               Normal keyboard PageUp/PageDown also work without page scripts. */
            webkit_web_view_evaluate_javascript(t->view,!strcmp(cmd,"page-up")?
                "window.scrollBy({top:-innerHeight*0.85,behavior:'instant'})":
                "window.scrollBy({top:innerHeight*0.85,behavior:'instant'})",
                -1,"kaarne-web",NULL,NULL,NULL,NULL);
        }
    }
}
static gboolean destination(WebKitDownload *d,const char *name,gpointer p){
    (void)p;GtkWidget *chooser=gtk_file_chooser_dialog_new("Save download",GTK_WINDOW(win),
        GTK_FILE_CHOOSER_ACTION_SAVE,"Cancel",GTK_RESPONSE_CANCEL,"Save",GTK_RESPONSE_ACCEPT,NULL);
    char *base=g_path_get_basename(name && *name?name:"download");
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(chooser),base);g_free(base);
    const char *folder=g_get_user_special_dir(G_USER_DIRECTORY_DOWNLOAD);
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(chooser),folder?folder:g_get_home_dir());
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(chooser),TRUE);
    if(gtk_dialog_run(GTK_DIALOG(chooser))==GTK_RESPONSE_ACCEPT){
        char *dest=gtk_file_chooser_get_uri(GTK_FILE_CHOOSER(chooser));
        webkit_download_set_allow_overwrite(d,FALSE);
        if(dest){webkit_download_set_destination(d,dest);g_free(dest);}else webkit_download_cancel(d);
    }else webkit_download_cancel(d);
    gtk_widget_destroy(chooser);return TRUE;
}
static void download_item_free(gpointer p){
    DownloadItem *item=p;
    if(item->download){
        g_signal_handlers_disconnect_by_data(item->download,item);
        g_clear_object(&item->download);
    }
    g_free(item->name);g_free(item);
}
static void trim_downloads(void){
    /* Never evict an active transfer. Completed rows are plain metadata. */
    for(guint i=0;download_items->len>64 && i<download_items->len;){
        DownloadItem *item=g_ptr_array_index(download_items,i);
        if(!item->download)g_ptr_array_remove_index(download_items,i);
        else i++;
    }
}
static void dl_finished(WebKitDownload *d,gpointer p){
    DownloadItem *item=p;
    if(downloads)downloads--;
    g_object_set_data(G_OBJECT(d),"kw-finished",GINT_TO_POINTER(1));
    const char *dest=webkit_download_get_destination(d);
    item->name=dest?g_path_get_basename(dest):g_strdup("Pending download");
    item->progress=webkit_download_get_estimated_progress(d);
    if(win && !item->failed)msg("Download finished.");
    /* A finished WebKitDownload retains its DownloadProxy, request and
     * response. Keep only the displayed fields, not engine objects. */
    g_signal_handlers_disconnect_by_data(d,item);
    g_clear_object(&item->download);
    trim_downloads();
    maybe_release_context();
}
static void dl_failed(WebKitDownload *d,GError *e,gpointer p){
    (void)d;DownloadItem *item=p;item->failed=TRUE;if(win)msg(e->message);
}
static void dl_start(WebKitWebContext *c,WebKitDownload *d,gpointer p){
    (void)c;(void)p;downloads++;
    DownloadItem *item=g_new0(DownloadItem,1);
    item->download=g_object_ref(d);g_ptr_array_add(download_items,item);
    trim_downloads();
    g_signal_connect(d,"decide-destination",G_CALLBACK(destination),NULL);
    g_signal_connect(d,"finished",G_CALLBACK(dl_finished),item);
    g_signal_connect(d,"failed",G_CALLBACK(dl_failed),item);
}
static gboolean window_delete(GtkWidget *w,GdkEvent *e,gpointer p){
    (void)w;(void)e;(void)p;
    if(filters_busy)return TRUE;
    if(downloads && !confirm("Downloads are running. Quit anyway?"))return TRUE;
    if(live()>0 && !confirm("Close browser? Unsaved forms and active page state may be lost."))return TRUE;
    save_session();if(records_timer)save_records();closing_window=TRUE;return FALSE;
}
static gboolean key_pressed(GtkWidget *w,GdkEventKey *e,gpointer p){
    (void)w;(void)p;const char *cmd=NULL;
    guint modifiers=e->state & gtk_accelerator_get_default_mod_mask();
    if(modifiers==(GDK_CONTROL_MASK|GDK_SHIFT_MASK)){
        if(gdk_keyval_to_lower(e->keyval)==GDK_KEY_n)cmd="private";
        else if(gdk_keyval_to_lower(e->keyval)==GDK_KEY_t)cmd="reopen";
        else if(gdk_keyval_to_lower(e->keyval)==GDK_KEY_r)cmd="reader";
        else if(gdk_keyval_to_lower(e->keyval)==GDK_KEY_u)cmd="suspend";
    }else if(modifiers==GDK_CONTROL_MASK && e->keyval==GDK_KEY_Tab){
        if(count()>1){
            gtk_notebook_set_current_page(GTK_NOTEBOOK(tabs),(gtk_notebook_get_current_page(GTK_NOTEBOOK(tabs))+1)%count());
            Tab *t=active();if(t && !t->view && web_uri(t->uri))restore(t);
        }
        return TRUE;
    }else if(modifiers==GDK_CONTROL_MASK){
        switch(gdk_keyval_to_lower(e->keyval)){
        case GDK_KEY_l:gtk_widget_grab_focus(address);gtk_editable_select_region(GTK_EDITABLE(address),0,-1);return TRUE;
        case GDK_KEY_t:cmd="new";break;
        case GDK_KEY_h:cmd="History";break;
        case GDK_KEY_w:cmd="close";break;
        case GDK_KEY_q:gtk_window_close(GTK_WINDOW(win));return TRUE;
        case GDK_KEY_r:cmd="reload";break;
        case GDK_KEY_f:cmd="find";break;
        case GDK_KEY_d:cmd="bookmark";break;
        case GDK_KEY_minus:cmd="zoom-out";break;
        case GDK_KEY_equal:case GDK_KEY_plus:cmd="zoom-in";break;
        default:break;
        }
    }else if(modifiers==GDK_MOD1_MASK){
        if(e->keyval==GDK_KEY_Left)cmd="back";
        else if(e->keyval==GDK_KEY_Right)cmd="forward";
    }else if(!modifiers && e->keyval==GDK_KEY_F5)cmd="reload";
    else if(!modifiers && e->keyval==GDK_KEY_F11)cmd="fullscreen";
    if(cmd){command(NULL,(gpointer)cmd);return TRUE;}
    return FALSE;
}
#include "features.inc"
#include "content.inc"
#include "credentials.inc"
#include "chrome.inc"
static void startup(GApplication *a,gpointer p){
    (void)a;(void)p;
    char *dir=g_build_filename(g_get_user_data_dir(),"kaarne-web",NULL);
    char *cache=g_build_filename(g_get_user_cache_dir(),"kaarne-web",NULL);
    if(g_mkdir_with_parents(dir,0700)||g_mkdir_with_parents(cache,0700))g_error("Cannot create browser profile");
    records=g_key_file_new();record_path=g_build_filename(dir,"records.ini",NULL);
    download_items=g_ptr_array_new_with_free_func(download_item_free);
    session_path=g_build_filename(dir,"session.ini",NULL);
    g_key_file_load_from_file(records,record_path,G_KEY_FILE_NONE,NULL);
    search_engine=CLAMP(g_key_file_get_integer(records,"Settings","SearchEngine",NULL),0,(int)G_N_ELEMENTS(search_prefixes)-1);
    long pages=sysconf(_SC_PHYS_PAGES), page_size=sysconf(_SC_PAGESIZE);
    guint64 ram=pages>0 && page_size>0?(guint64)pages*(guint64)page_size:0;
    MemoryBudget budget=cgroup_budget();
    if(budget.limited && (!ram || budget.limit<ram))ram=MAX(budget.limit,1);
    low_memory=ram && ram<=512ULL*1024*1024;
    very_low_memory=ram && ram<=320ULL*1024*1024;
    const char *profile=g_getenv("KAARNE_WEB_MEMORY_PROFILE");
    if(profile && !strcmp(profile,"compact")){low_memory=TRUE;very_low_memory=TRUE;}
    if(profile && !strcmp(profile,"normal")){low_memory=FALSE;very_low_memory=FALSE;}
    max_live=very_low_memory?1:low_memory?2:8;
    web_memory_mb=very_low_memory?96:160;
    network_memory_mb=very_low_memory?32:48;
    const char *limits[]={g_getenv("KAARNE_WEB_WEB_MEMORY_MB"),g_getenv("KAARNE_WEB_NETWORK_MEMORY_MB")};
    guint *targets[]={&web_memory_mb,&network_memory_mb};
    for(guint i=0;i<G_N_ELEMENTS(limits);i++)if(limits[i]){
        char *end=NULL;guint64 n=g_ascii_strtoull(limits[i],&end,10);
        if(end && !*end && n>=16 && n<=4096)*targets[i]=(guint)n;
    }
    const char *limit=g_getenv("KAARNE_WEB_LIVE_TABS");
    if(limit){
        char *end=NULL;gint64 n=g_ascii_strtoll(limit,&end,10);
        if(end && !*end && n>=1 && n<=MAX_TABS)max_live=(int)n;
    }
    eink=KAARNE_DEFAULT_EINK;
    if(g_key_file_has_key(records,"Settings","EInk",NULL))eink=g_key_file_get_boolean(records,"Settings","EInk",NULL);
    reduce_motion=eink;
    if(g_key_file_has_key(records,"Settings","ReduceMotion",NULL))reduce_motion=g_key_file_get_boolean(records,"Settings","ReduceMotion",NULL);
    GtkSettings *gtk=gtk_settings_get_default();if(gtk && eink)g_object_set(gtk,"gtk-enable-animations",FALSE,NULL);
    default_content=recommended_content();
    if(g_key_file_has_key(records,"Settings","Content",NULL)){
        default_content=(guint)g_key_file_get_integer(records,"Settings","Content",NULL)&(FULL_CONTENT|MOBILE);
        if(!g_key_file_has_key(records,"Settings","ContentVersion",NULL))default_content|=FONTS|THIRD_SCRIPTS|THIRD_FRAMES;
        if(g_key_file_get_integer(records,"Settings","ContentVersion",NULL)<3 && (default_content&JAVASCRIPT))default_content|=SERVICE_WORKERS;
    }
    default_content=allowed_content(default_content);
    auto_unload=g_key_file_get_boolean(records,"Settings","AutoUnload",NULL);
    if(g_key_file_has_key(records,"Settings","RestoreSession",NULL))restore_sessions=g_key_file_get_boolean(records,"Settings","RestoreSession",NULL);
    if(low_memory)pressure_timer=g_timeout_add_seconds(5,memory_tick,NULL);
    home_uri=g_key_file_get_string(records,"Settings","Home",NULL);
    if(home_uri && !web_uri(home_uri)){g_free(home_uri);home_uri=NULL;}
    g_free(dir);g_free(cache);
}
static gboolean ensure_context(void){
    if(context_timer){g_source_remove(context_timer);context_timer=0;}
    if(context)return TRUE;
    if(!engine_load()){msg("WebKitGTK engine unavailable. Install a supported WebKitGTK 4.1 package.");return FALSE;}
    filters_init();
    char *dir=g_build_filename(g_get_user_data_dir(),"kaarne-web",NULL);
    char *cache=g_build_filename(g_get_user_cache_dir(),"kaarne-web",NULL);
    WebKitMemoryPressureSettings *pressure=webkit_memory_pressure_settings_new();
    if(low_memory){
        webkit_memory_pressure_settings_set_memory_limit(pressure,web_memory_mb);
        webkit_memory_pressure_settings_set_poll_interval(pressure,2);
        webkit_memory_pressure_settings_set_conservative_threshold(pressure,0.30);
        webkit_memory_pressure_settings_set_strict_threshold(pressure,0.65);
        webkit_memory_pressure_settings_set_kill_threshold(pressure,0);
        WebKitMemoryPressureSettings *network=webkit_memory_pressure_settings_new();
        webkit_memory_pressure_settings_set_memory_limit(network,network_memory_mb);
        webkit_memory_pressure_settings_set_poll_interval(network,2);
        webkit_memory_pressure_settings_set_conservative_threshold(network,0.30);
        webkit_memory_pressure_settings_set_strict_threshold(network,0.65);
        webkit_memory_pressure_settings_set_kill_threshold(network,0);
        webkit_website_data_manager_set_memory_pressure_settings(network);
        webkit_memory_pressure_settings_free(network);
    }
    WebKitWebsiteDataManager *manager=webkit_website_data_manager_new("base-data-directory",dir,"base-cache-directory",cache,NULL);
    context=g_object_new(WEBKIT_TYPE_WEB_CONTEXT,"website-data-manager",manager,"memory-pressure-settings",pressure,NULL);
    webkit_memory_pressure_settings_free(pressure);g_object_unref(manager);
    webkit_web_context_set_sandbox_enabled(context,TRUE);
    WebKitCacheModel cache_model=low_memory?WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER:WEBKIT_CACHE_MODEL_WEB_BROWSER;
    const char *cache_profile=g_getenv("KAARNE_WEB_CACHE_PROFILE");
    if(!g_strcmp0(cache_profile,"viewer"))cache_model=WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER;
    else if(!g_strcmp0(cache_profile,"document"))cache_model=WEBKIT_CACHE_MODEL_DOCUMENT_BROWSER;
    webkit_web_context_set_cache_model(context,cache_model);
    char *cookies=g_build_filename(dir,"cookies.sqlite",NULL);
    webkit_cookie_manager_set_persistent_storage(webkit_web_context_get_cookie_manager(context),cookies,WEBKIT_COOKIE_PERSISTENT_STORAGE_SQLITE);
    g_free(cookies);g_free(dir);g_free(cache);
    g_signal_connect(context,"download-started",G_CALLBACK(dl_start),NULL);
    return TRUE;
}
static int launch(GApplication *a,GApplicationCommandLine *line,gpointer p){
    (void)a;(void)p;int argc=0;char **argv=g_application_command_line_get_arguments(line,&argc);
    if(argc>2 || filters_busy){g_strfreev(argv);return 2;}
    if(!win){
        closing_window=FALSE;make_window();
        if(argc==1 && restore_sessions)restore_session();
        if(!count()){new_tab("about:blank",NULL);if(argc==1 && home_uri)navigate(home_uri);}
    }
    gtk_window_present(GTK_WINDOW(win));
    if(argc==2){char *u=resolve(argv[1]);if(u){navigate(u);g_free(u);}else msg("Invalid or unsupported address.");}
    else gtk_widget_grab_focus(address);
    g_strfreev(argv);return 0;
}
int main(int argc,char **argv){
    if(argc==2 && !strcmp(argv[1],"--self-test"))return self_test();
    if(argc==2 && !strcmp(argv[1],"--version")){if(!engine_load())return 1;g_print("Kaarne Web " KAARNE_VERSION " (WebKit %u.%u.%u)\n",webkit_get_major_version(),webkit_get_minor_version(),webkit_get_micro_version());return 0;}
    if(geteuid()==0){g_printerr("Run as the desktop user, not root.\n");return 1;}
    umask(077);
    if(argc==2 && !strcmp(argv[1],"--check-icons"))return check_icons();
    /* Desktop integration can forward URLs to an already scoped instance.
       Never fall back to starting an unscoped local browser. */
    gboolean remote_only=argc>=2 && !strcmp(argv[1],"--remote-only");
    if(remote_only){argv[1]=argv[0];argv++;argc--;}
    /* Opt-in measured soft heap targets. Never impose a hard JS heap cap.
       Keep the stock policy until native ARM tests quantify GC latency. */
    if(!g_strcmp0(g_getenv("KAARNE_WEB_JSC_PROFILE"),"compact")){
        g_setenv("JSC_largeHeapSize","8388608",FALSE);
        g_setenv("JSC_mediumHeapSize","2097152",FALSE);
        g_setenv("JSC_smallHeapSize","524288",FALSE);
    }
    const char *tune=g_getenv("KAARNE_WEB_RENDER_PROFILE");
    /* Cortex-A8 is single core; avoid parallel software raster/llvmpipe workers.
     * Explicit profile "default" restores engine defaults for A/B comparison. */
    if(!tune && KAARNE_DEFAULT_EINK && sysconf(_SC_NPROCESSORS_ONLN)==1)tune="single-worker";
    if(tune && (!strcmp(tune,"single-worker") || !strcmp(tune,"single-worker-shm"))){
        g_setenv("WEBKIT_SKIA_ENABLE_CPU_RENDERING","1",FALSE);
        g_setenv("WEBKIT_SKIA_CPU_PAINTING_THREADS","1",FALSE);
        g_setenv("LP_NUM_THREADS","1",FALSE);
        if(!strcmp(tune,"single-worker-shm"))g_setenv("WEBKIT_DMABUF_RENDERER_FORCE_SHM","1",FALSE);
    }
    app=gtk_application_new("io.github.blackf1re.KaarneWeb",G_APPLICATION_HANDLES_COMMAND_LINE | (remote_only?G_APPLICATION_IS_LAUNCHER:0));
    g_signal_connect(app,"startup",G_CALLBACK(startup),NULL);g_signal_connect(app,"command-line",G_CALLBACK(launch),NULL);
    int rc=g_application_run(G_APPLICATION(app),argc,argv);
    if(records_timer)save_records();
    if(session_timer)g_source_remove(session_timer);
    if(pressure_timer)g_source_remove(pressure_timer);
    if(context_timer)g_source_remove(context_timer);
    g_object_unref(app);if(context)g_object_unref(context);if(records)g_key_file_unref(records);
    if(download_items)g_ptr_array_unref(download_items);
    filters_cleanup();g_queue_clear_full(&recently_closed,g_free);g_free(session_path);g_free(session_digest);g_free(record_path);g_free(home_uri);return rc;
}
