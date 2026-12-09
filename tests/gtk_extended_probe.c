/* SPDX-License-Identifier: GPL-2.0-or-later */
/* GTK memory and compatibility probe: a single trusted local fixture, no public browsing. */
#include <glib.h>
#include <glib-unix.h>
#include <gio/gio.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
static GMainLoop *loop;
static unsigned frames;
static gboolean ready,loaded,passed;
static gint64 start;
static int result=1;
static gboolean draw_frame(GtkWidget *w,cairo_t *cr,gpointer p){
    (void)w;(void)cr;(void)p;frames++;return FALSE;
}
static gboolean announce(gpointer p){
    (void)p;
    if(loaded && passed && frames && !ready){
        ready=TRUE;g_print("READY frames=%u load_ms=%" G_GINT64_FORMAT "\n",frames,(g_get_monotonic_time()-start)/1000);
    }
    return G_SOURCE_CONTINUE;
}
static void evaluated(GObject *o,GAsyncResult *res,gpointer p){
    (void)p;GError *error=NULL;
    JSCValue *value=webkit_web_view_call_async_javascript_function_finish(WEBKIT_WEB_VIEW(o),res,&error);
    if(error){g_printerr("Fixture JS: %s\n",error->message);g_error_free(error);g_main_loop_quit(loop);return;}
    char *s=value?jsc_value_to_string(value):NULL;
    if(value)g_object_unref(value);
    if(s)g_print("FIXTURE %s\n",s);
    passed=s && g_str_has_prefix(s,"PASS:");g_free(s);
    if(!passed)g_main_loop_quit(loop);
}
static void changed(WebKitWebView *v,WebKitLoadEvent event,gpointer p){
    (void)p;if(event==WEBKIT_LOAD_FINISHED){
        loaded=TRUE;
        webkit_web_view_call_async_javascript_function(v,
            "if(window.fixtureReady) await window.fixtureReady; "
            "return window.fixtureOK === true ? 'PASS:'+innerWidth+'x'+innerHeight+':'+devicePixelRatio+(window.fixtureCaps?':CAPS='+window.fixtureCaps:'') : 'FAIL';",
            -1,NULL,NULL,NULL,NULL,evaluated,NULL);
    }
}
static gboolean failed(WebKitWebView *v,WebKitLoadEvent ev,const char *u,GError *e,gpointer p){
    (void)v;(void)ev;(void)u;(void)p;g_printerr("Load failed: %s\n",e->message);g_main_loop_quit(loop);return TRUE;
}
static void terminated(WebKitWebView *v,WebKitWebProcessTerminationReason reason,gpointer p){
    (void)v;(void)p;g_printerr("Renderer terminated: %d\n",(int)reason);g_main_loop_quit(loop);
}
static gboolean timeout(gpointer p){(void)p;g_printerr("Probe timeout\n");g_main_loop_quit(loop);return G_SOURCE_REMOVE;}
static gboolean stop(gpointer p){(void)p;result=ready?0:1;g_main_loop_quit(loop);return G_SOURCE_REMOVE;}
static gboolean safe_uri(const char *uri){
    GUri *u=g_uri_parse(uri,G_URI_FLAGS_NONE,NULL);
    if(!u)return FALSE;
    gboolean ok=!g_strcmp0(g_uri_get_scheme(u),"http")&&!g_strcmp0(g_uri_get_host(u),"127.0.0.1")&&!g_uri_get_userinfo(u)&&g_uri_get_port(u)>0;
    g_uri_unref(u);return ok;
}
static gboolean policy(WebKitWebView *v,WebKitPolicyDecision *d,WebKitPolicyDecisionType type,gpointer p){
    (void)v;(void)p;
    if(type==WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION){webkit_policy_decision_ignore(d);return TRUE;}
    if(type==WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION){
        WebKitNavigationAction *a=webkit_navigation_policy_decision_get_navigation_action(WEBKIT_NAVIGATION_POLICY_DECISION(d));
        if(!safe_uri(webkit_uri_request_get_uri(webkit_navigation_action_get_request(a)))){webkit_policy_decision_ignore(d);return TRUE;}
    }
    return FALSE;
}
static guint limit(const char *name,guint fallback){
    const char *value=g_getenv(name);char *end=NULL;
    if(!value)return fallback;
    guint64 n=g_ascii_strtoull(value,&end,10);
    return end && !*end && n>=16 && n<=4096?(guint)n:fallback;
}
static WebKitMemoryPressureSettings *pressure(guint mb){
    WebKitMemoryPressureSettings *s=webkit_memory_pressure_settings_new();
    webkit_memory_pressure_settings_set_memory_limit(s,mb);
    webkit_memory_pressure_settings_set_poll_interval(s,2);
    webkit_memory_pressure_settings_set_conservative_threshold(s,.30);
    webkit_memory_pressure_settings_set_strict_threshold(s,.65);
    webkit_memory_pressure_settings_set_kill_threshold(s,0);return s;
}
int main(int argc,char **argv){
    if(argc!=5 || geteuid()==0 || !safe_uri(argv[1]) ||
       (strcmp(argv[2],"normal") && strcmp(argv[2],"compact")) ||
       g_getenv("WEBKIT_DISABLE_SANDBOX_THIS_IS_DANGEROUS")){
        g_printerr("Usage (regular user): %s http://127.0.0.1:PORT/path normal|compact width height\n",argv[0]);return 2;
    }
    int width=atoi(argv[3]),height=atoi(argv[4]);
    if(width<200 || width>4096 || height<200 || height>4096)return 2;
    gboolean compact=!strcmp(argv[2],"compact");
    if(!gtk_init_check(NULL,NULL))return 2;
    g_print("ENGINE %u.%u.%u profile=%s viewport=%dx%d\n",webkit_get_major_version(),webkit_get_minor_version(),webkit_get_micro_version(),argv[2],width,height);
    guint web_mb=limit("KAARNE_PROBE_WEB_MB",96),net_mb=limit("KAARNE_PROBE_NET_MB",32);
    g_print("LIMITS web=%u network=%u\n",web_mb,net_mb);
    WebKitMemoryPressureSettings *web=compact?pressure(web_mb):NULL,*net=compact?pressure(net_mb):NULL;
    if(net)webkit_website_data_manager_set_memory_pressure_settings(net);
    WebKitWebsiteDataManager *manager=webkit_website_data_manager_new_ephemeral();
    WebKitWebContext *context=g_object_new(WEBKIT_TYPE_WEB_CONTEXT,"website-data-manager",manager,"memory-pressure-settings",web,NULL);
    g_object_unref(manager);webkit_web_context_set_sandbox_enabled(context,TRUE);
    if(web)webkit_memory_pressure_settings_free(web);
    if(net)webkit_memory_pressure_settings_free(net);
    WebKitCacheModel cache_model=compact?WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER:WEBKIT_CACHE_MODEL_WEB_BROWSER;
    if(!g_strcmp0(g_getenv("KAARNE_PROBE_CACHE"),"document"))cache_model=WEBKIT_CACHE_MODEL_DOCUMENT_BROWSER;
    webkit_web_context_set_cache_model(context,cache_model);
    WebKitSettings *settings=webkit_settings_new();
    if(g_getenv("KAARNE_PROBE_SOFTWARE_CANVAS")){
        WebKitFeatureList *features=webkit_settings_get_all_features();
        gboolean found=FALSE;
        for(gsize i=0;i<webkit_feature_list_get_length(features);i++){
            WebKitFeature *feature=webkit_feature_list_get(features,i);
            const char *id=webkit_feature_get_identifier(feature);
            if(!g_strcmp0(id,"CanvasUsesAcceleratedDrawing") || !g_strcmp0(id,"CanvasUsesAcceleratedDrawingEnabled")){
                webkit_settings_set_feature_enabled(settings,feature,FALSE);
                found=!webkit_settings_get_feature_enabled(settings,feature);
                g_print("CANVAS %s enabled=%d\n",id,!found);
                break;
            }
        }
        webkit_feature_list_unref(features);
        if(!found){g_printerr("Requested Canvas feature unavailable\n");return 3;}
    }
    gboolean no_gl=!g_strcmp0(g_getenv("KAARNE_PROBE_NO_GL"),"1");
    gboolean no_media=!g_strcmp0(g_getenv("KAARNE_PROBE_NO_MEDIA"),"1");
    webkit_settings_set_enable_webgl(settings,!no_gl);
    webkit_settings_set_enable_media(settings,!no_media);
    webkit_settings_set_enable_webaudio(settings,!no_media);
    webkit_settings_set_enable_webrtc(settings,!no_media);
    if(!g_strcmp0(g_getenv("KAARNE_EXPECT_READER"),"1")){
        webkit_settings_set_enable_webrtc(settings,TRUE);
        webkit_settings_set_enable_media_stream(settings,TRUE);
    }
    g_print("FEATURE_POLICY webgl=%d media=%d audio=%d\n",
        webkit_settings_get_enable_webgl(settings),webkit_settings_get_enable_media(settings),
        webkit_settings_get_enable_webaudio(settings));
    webkit_settings_set_enable_javascript(settings,TRUE);
    webkit_settings_set_auto_load_images(settings,TRUE);
    webkit_settings_set_enable_page_cache(settings,!compact);
    webkit_settings_set_enable_smooth_scrolling(settings,FALSE);
    webkit_settings_set_media_playback_requires_user_gesture(settings,TRUE);
    char *mobile=g_strconcat(webkit_settings_get_user_agent(settings)," Mobile",NULL);
    webkit_settings_set_user_agent(settings,mobile);g_free(mobile);
    webkit_settings_set_hardware_acceleration_policy(settings,WEBKIT_HARDWARE_ACCELERATION_POLICY_NEVER);
    GtkWidget *window=gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_decorated(GTK_WINDOW(window),FALSE);
    gtk_window_set_default_size(GTK_WINDOW(window),width,height);
    WebKitWebView *view=WEBKIT_WEB_VIEW(g_object_new(WEBKIT_TYPE_WEB_VIEW,"web-context",context,"settings",settings,NULL));
    g_signal_connect_after(view,"draw",G_CALLBACK(draw_frame),NULL);
    gtk_container_add(GTK_CONTAINER(window),GTK_WIDGET(view));gtk_widget_show_all(window);
    g_object_unref(settings);loop=g_main_loop_new(NULL,FALSE);
    g_signal_connect(view,"load-changed",G_CALLBACK(changed),NULL);
    g_signal_connect(view,"load-failed",G_CALLBACK(failed),NULL);
    g_signal_connect(view,"web-process-terminated",G_CALLBACK(terminated),NULL);
    g_signal_connect(view,"decide-policy",G_CALLBACK(policy),NULL);
    start=g_get_monotonic_time();webkit_web_view_load_uri(view,argv[1]);
    g_timeout_add(100,announce,NULL);g_timeout_add_seconds(120,timeout,NULL);
    g_unix_signal_add(SIGTERM,stop,NULL);g_main_loop_run(loop);
    gtk_widget_destroy(window);
    g_object_unref(context);g_main_loop_unref(loop);return result;
}
