/* SPDX-License-Identifier: GPL-2.0-or-later */
static guint64 available_kib(void){
    char *data=NULL;
    if(!g_file_get_contents("/proc/meminfo",&data,NULL,NULL))return 0;
    const char *line=strstr(data,"MemAvailable:");
    guint64 n=line?g_ascii_strtoull(line+13,NULL,10):0;
    g_free(data);return n;
}
static void save_session(void){
    if(!tabs || !session_path || restoring || closing_window)return;
    if(!restore_sessions){g_remove(session_path);return;}
    GKeyFile *file=g_key_file_new();
    int n=0, selected=0;gsize budget=2*1024*1024;
    for(int i=0;i<count();i++){
        Tab *t=tab_at(i);if(t->private_tab)continue;
        if(t==active())selected=n;
        char *group=g_strdup_printf("Tab%d",n++);
        g_key_file_set_string(file,group,"URL",web_uri(t->uri)?t->uri:"about:blank");
        if(t->title)g_key_file_set_string(file,group,"Title",t->title);
        g_key_file_set_integer(file,group,"Content",(int)t->content);
        g_key_file_set_boolean(file,group,"Pinned",t->pinned);
        g_key_file_set_boolean(file,group,"Override",t->content_override);
        g_key_file_set_double(file,group,"Zoom",t->view?webkit_web_view_get_zoom_level(t->view):t->zoom);
        /* Limit serialized opaque engine state to 256 KiB per tab. */
        WebKitWebViewSessionState *state=t->view?webkit_web_view_get_session_state(t->view):t->session;
        if(state){
            GBytes *bytes=webkit_web_view_session_state_serialize(state);
            gsize size=0;const guchar *raw=g_bytes_get_data(bytes,&size);
            if(size && size<=256*1024 && size<=budget){
                budget-=size;
                char *encoded=g_base64_encode(raw,size);g_key_file_set_string(file,group,"State",encoded);g_free(encoded);
            }
            g_bytes_unref(bytes);if(t->view)webkit_web_view_session_state_unref(state);
        }
        g_free(group);
    }
    g_key_file_set_integer(file,"Session","ContentVersion",2);
    g_key_file_set_integer(file,"Session","Count",n);g_key_file_set_integer(file,"Session","Active",selected);
    gsize len=0;char *data=g_key_file_to_data(file,&len,NULL);
    GError *error=NULL;
    if(!g_file_set_contents_full(session_path,data,len,G_FILE_SET_CONTENTS_CONSISTENT,0600,&error)){
        g_warning("Session save failed: %s",error->message);g_error_free(error);
    }
    g_free(data);g_key_file_unref(file);
}
static gboolean session_timeout(gpointer p){(void)p;session_timer=0;if(win)save_session();return G_SOURCE_REMOVE;}
static void schedule_session(void){
    if(!restoring && !closing_window && restore_sessions && !session_timer)
        session_timer=g_timeout_add_seconds(5,session_timeout,NULL);
}
static void restore_session(void){
    GStatBuf st;
    if(g_stat(session_path,&st)!=0 || st.st_size>4*1024*1024)return;
    GKeyFile *file=g_key_file_new();
    if(!g_key_file_load_from_file(file,session_path,G_KEY_FILE_NONE,NULL)){g_key_file_unref(file);return;}
    int n=CLAMP(g_key_file_get_integer(file,"Session","Count",NULL),0,MAX_TABS);
    int sel=g_key_file_get_integer(file,"Session","Active",NULL);
    restoring=TRUE;
    for(int i=0;i<n;i++){
        char *group=g_strdup_printf("Tab%d",i),*uri=g_key_file_get_string(file,group,"URL",NULL);
        if(uri && (web_uri(uri)||!strcmp(uri,"about:blank"))){
            Tab *t=new_tab("about:blank",NULL);
            if(t){
                g_free(t->uri);t->uri=g_strdup(uri);
                g_free(t->title);t->title=g_key_file_get_string(file,group,"Title",NULL);
                t->content=(guint)g_key_file_get_integer(file,group,"Content",NULL)&(FULL_CONTENT|MOBILE);
                if(!g_key_file_has_key(file,"Session","ContentVersion",NULL))t->content|=FONTS|THIRD_SCRIPTS|THIRD_FRAMES;
                t->pinned=g_key_file_get_boolean(file,group,"Pinned",NULL);
                t->content_override=g_key_file_get_boolean(file,group,"Override",NULL);
                double z=g_key_file_get_double(file,group,"Zoom",NULL);if(z>=0.5 && z<=2.5)t->zoom=z;
                char *encoded=g_key_file_get_string(file,group,"State",NULL);
                if(encoded && strlen(encoded)<=350000){
                    gsize size=0;guchar *raw=g_base64_decode(encoded,&size);
                    if(size && size<=256*1024){GBytes *bytes=g_bytes_new_take(raw,size);t->session=webkit_web_view_session_state_new(bytes);g_bytes_unref(bytes);}
                    else g_free(raw);
                }
                g_free(encoded);
                gtk_widget_destroy(t->placeholder);t->placeholder=NULL;placeholder(t);refresh(t,FALSE);
            }
        }
        g_free(uri);g_free(group);
    }
    if(count())gtk_notebook_set_current_page(GTK_NOTEBOOK(tabs),CLAMP(sel,0,count()-1));
    restoring=FALSE;g_key_file_unref(file);
}
static gboolean memory_tick(gpointer p){
    (void)p;if(!win || !tabs || closing_window || !context)return G_SOURCE_CONTINUE;
    guint64 avail=available_kib();
    if(!low_memory || !avail || avail>=32*1024)return G_SOURCE_CONTINUE;
    Tab *victim=NULL;
    for(int i=0;i<count();i++){Tab *t=tab_at(i);if(can_unload(t) && (!victim || t->last_used<victim->last_used))victim=t;}
    if(victim && auto_unload){unload(victim);msg("Low memory: background tab unloaded.");}
    else if(victim)msg("Low memory: unload background tabs in Settings.");
    return G_SOURCE_CONTINUE;
}
static void memory_toggle(GtkToggleButton *button,gpointer p){
    const char *key=p;gboolean value=gtk_toggle_button_get_active(button);
    if(!strcmp(key,"AutoUnload"))auto_unload=value;
    else restore_sessions=value;
    g_key_file_set_boolean(records,"Settings",key,value);save_records();
    if(!restore_sessions)g_remove(session_path);else schedule_session();
}
static void show_memory(void){
    GtkWidget *d=gtk_dialog_new_with_buttons("Memory and session",GTK_WINDOW(win),GTK_DIALOG_MODAL,"Close",GTK_RESPONSE_CLOSE,NULL);
    GtkWidget *box=gtk_dialog_get_content_area(GTK_DIALOG(d));gtk_container_set_border_width(GTK_CONTAINER(box),24);
    guint64 avail=available_kib();
    char *info=g_strdup_printf("Available system RAM: %" G_GUINT64_FORMAT " MiB\nLoaded tabs: %d / %d",avail/1024,live(),max_live);
    GtkWidget *label=gtk_label_new(info);g_free(info);gtk_box_pack_start(GTK_BOX(box),label,FALSE,FALSE,8);
    GtkWidget *a=gtk_check_button_new_with_label("Automatically unload background tabs");
    GtkWidget *s=gtk_check_button_new_with_label("Restore tabs after restart");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a),auto_unload);gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(s),restore_sessions);
    gtk_widget_set_size_request(a,-1,64);gtk_widget_set_size_request(s,-1,64);
    g_signal_connect(a,"toggled",G_CALLBACK(memory_toggle),"AutoUnload");g_signal_connect(s,"toggled",G_CALLBACK(memory_toggle),"RestoreSession");
    gtk_box_pack_start(GTK_BOX(box),a,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(box),s,FALSE,FALSE,0);
    GtkWidget *warning=gtk_label_new("Automatic unloading can lose unsaved forms and page state. Protected and active tabs are excluded.");
    gtk_label_set_line_wrap(GTK_LABEL(warning),TRUE);gtk_label_set_max_width_chars(GTK_LABEL(warning),38);
    gtk_box_pack_start(GTK_BOX(box),warning,FALSE,FALSE,8);
    gtk_widget_show_all(d);gtk_dialog_run(GTK_DIALOG(d));gtk_widget_destroy(d);
}
static void reopen_closed(void){
    const char *uri=g_queue_peek_head(&recently_closed);
    if(!uri){msg("No recently closed tabs.");return;}
    Tab *t=new_tab("about:blank",NULL);if(!t)return;
    char *copy=g_strdup(uri);g_free(g_queue_pop_head(&recently_closed));
    navigate(copy);g_free(copy);
}
static void show_site_info(void){
    Tab *t=active();
    if(!t || !t->view){msg("No website loaded.");return;}
    GTlsCertificate *cert=NULL;GTlsCertificateFlags errors=0;
    gboolean tls=webkit_web_view_get_tls_info(t->view,&cert,&errors);
    const char *uri=webkit_web_view_get_uri(t->view);
    GtkWidget *d=gtk_message_dialog_new(GTK_WINDOW(win),GTK_DIALOG_MODAL,GTK_MESSAGE_INFO,GTK_BUTTONS_CLOSE,
        "%s",tls && !errors?"HTTPS connection verified":"Connection not verified as HTTPS");
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d),"%s",uri?uri:"");
    if(cert){
        char *subject=g_tls_certificate_get_subject_name(cert);
        if(subject){gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d),"%s\n%s",uri?uri:"",subject);g_free(subject);}
    }
    gtk_dialog_add_button(GTK_DIALOG(d),"Permissions",1);
    int response=gtk_dialog_run(GTK_DIALOG(d));gtk_widget_destroy(d);if(response==1)show_permissions();
}
static void show_permissions(void){
    GtkWidget *d=gtk_message_dialog_new(GTK_WINDOW(win),GTK_DIALOG_MODAL,GTK_MESSAGE_INFO,GTK_BUTTONS_CLOSE,
        "Website permissions");
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d),"Camera, microphone, location and notifications require approval. Unknown requests are denied. No permanent grants are stored.");
    gtk_dialog_run(GTK_DIALOG(d));gtk_widget_destroy(d);
}
static gboolean permission(WebKitWebView *v,WebKitPermissionRequest *request,Tab *t){
    (void)v;
    const char *kind=NULL;
    if(WEBKIT_IS_GEOLOCATION_PERMISSION_REQUEST(request))kind="location";
    else if(WEBKIT_IS_USER_MEDIA_PERMISSION_REQUEST(request))kind="camera or microphone";
    else if(WEBKIT_IS_NOTIFICATION_PERMISSION_REQUEST(request))kind="notifications";
    if(!kind || t!=active()){webkit_permission_request_deny(request);return TRUE;}
    /* The public signal does not expose a trustworthy requesting frame origin
       for every type. Do not label an embedded origin as the top-level site. */
    char *s=g_strdup_printf("Allow this page or an embedded frame to access %s for this request?\n%s",kind,t->uri?t->uri:"");
    g_object_ref(request);gboolean yes=confirm(s);g_free(s);
    if(yes)webkit_permission_request_allow(request);else webkit_permission_request_deny(request);
    g_object_unref(request);return TRUE;
}
static void cleared(GObject *o,GAsyncResult *res,gpointer p){
    (void)p;GError *e=NULL;
    if(webkit_website_data_manager_clear_finish(WEBKIT_WEBSITE_DATA_MANAGER(o),res,&e))msg("Website data cleared.");
    else{msg(e?e->message:"Unable to clear website data.");g_clear_error(&e);}
}
static void clear_data(void){
    if(!confirm("Clear all stored website data, cookies and cache? This signs you out of sites."))return;
    ensure_context();
    webkit_website_data_manager_clear(webkit_web_context_get_website_data_manager(context),WEBKIT_WEBSITE_DATA_ALL,0,NULL,cleared,NULL);
}
static void page_saved(GObject *o,GAsyncResult *res,gpointer p){
    (void)p;GError *e=NULL;
    if(webkit_web_view_save_to_file_finish(WEBKIT_WEB_VIEW(o),res,&e))msg("Page saved.");
    else{msg(e?e->message:"Unable to save page.");g_clear_error(&e);}
}
static void save_page(void){
    Tab *t=active();if(!t || !t->view)return;
    WebKitWebView *v=g_object_ref(t->view);
    GtkWidget *d=gtk_file_chooser_dialog_new("Save page",GTK_WINDOW(win),GTK_FILE_CHOOSER_ACTION_SAVE,
        "Cancel",GTK_RESPONSE_CANCEL,"Save",GTK_RESPONSE_ACCEPT,NULL);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(d),"page.mhtml");
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(d),TRUE);
    if(gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT){
        GFile *file=gtk_file_chooser_get_file(GTK_FILE_CHOOSER(d));
        if(file){webkit_web_view_save_to_file(v,file,WEBKIT_SAVE_MODE_MHTML,NULL,page_saved,NULL);g_object_unref(file);}
    }
    gtk_widget_destroy(d);g_object_unref(v);
}
static void show_downloads(void){
    char *s=g_strdup_printf("%u active download(s). Completed files are stored in the chosen directory.",downloads);
    GtkWidget *d=gtk_message_dialog_new(GTK_WINDOW(win),GTK_DIALOG_MODAL,GTK_MESSAGE_INFO,GTK_BUTTONS_CLOSE,"%s",s);
    g_free(s);gtk_dialog_run(GTK_DIALOG(d));gtk_widget_destroy(d);
}
