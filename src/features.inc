/* SPDX-License-Identifier: GPL-2.0-or-later */
static guint64 available_kib(void){
    char *data=NULL;
    guint64 n=0;
    if(g_file_get_contents("/proc/meminfo",&data,NULL,NULL)){
        const char *line=strstr(data,"MemAvailable:");
        if(line)n=MAX(g_ascii_strtoull(line+13,NULL,10),1);
        g_free(data);
    }
    MemoryBudget b=cgroup_budget();
    if(b.measured){guint64 headroom=MAX(b.headroom/1024,1);n=n?MIN(n,headroom):headroom;}
    return n;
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
        WebKitWebViewSessionState *state=t->view?(t->crashed?NULL:webkit_web_view_get_session_state(t->view)):t->session;
        if(state || t->serialized){
            GBytes *bytes=state?webkit_web_view_session_state_serialize(state):g_bytes_ref(t->serialized);
            if(!bytes){if(t->view && state)webkit_web_view_session_state_unref(state);g_free(group);continue;}
            gsize size=0;const guchar *raw=g_bytes_get_data(bytes,&size);
            if(size && size<=256*1024 && size<=budget){
                budget-=size;
                char *encoded=g_base64_encode(raw,size);g_key_file_set_string(file,group,"State",encoded);g_free(encoded);
            }
            g_bytes_unref(bytes);if(t->view)webkit_web_view_session_state_unref(state);
        }
        g_free(group);
    }
    g_key_file_set_integer(file,"Session","ContentVersion",3);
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
    gsize budget=2*1024*1024;
    for(int i=0;i<n;i++){
        char *group=g_strdup_printf("Tab%d",i),*uri=g_key_file_get_string(file,group,"URL",NULL);
        if(uri && (web_uri(uri)||!strcmp(uri,"about:blank"))){
            Tab *t=new_tab("about:blank",NULL);
            if(t){
                g_free(t->uri);t->uri=g_strdup(uri);
                g_free(t->title);t->title=g_key_file_get_string(file,group,"Title",NULL);
                t->content=(guint)g_key_file_get_integer(file,group,"Content",NULL)&(FULL_CONTENT|MOBILE);
                if(!g_key_file_has_key(file,"Session","ContentVersion",NULL))t->content|=FONTS|THIRD_SCRIPTS|THIRD_FRAMES;
                if(g_key_file_get_integer(file,"Session","ContentVersion",NULL)<3 && (t->content&JAVASCRIPT))t->content|=SERVICE_WORKERS;
                t->pinned=g_key_file_get_boolean(file,group,"Pinned",NULL);
                t->content_override=g_key_file_get_boolean(file,group,"Override",NULL);
                double z=g_key_file_get_double(file,group,"Zoom",NULL);if(z>=0.5 && z<=2.5)t->zoom=z;
                char *encoded=g_key_file_get_string(file,group,"State",NULL);
                if(encoded && strlen(encoded)<=350000){
                    gsize size=0;guchar *raw=g_base64_decode(encoded,&size);
                    if(size && size<=256*1024 && size<=budget){budget-=size;t->serialized=g_bytes_new_take(raw,size);}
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
    /* Never silently discard an active page. Warn even when there is no
       eligible background tab, including the common one-view profile. */
    Tab *victim=NULL;
    for(int i=0;i<count();i++){Tab *t=tab_at(i);if(can_unload(t) && (!victim || t->last_used<victim->last_used))victim=t;}
    if(victim && auto_unload){unload(victim);msg("Low memory: background tab unloaded.");}
    else if(victim)msg("Low memory: unload background tabs in Settings.");
    else if(avail<20*1024)msg("Very low memory: save your work, close the page or use lighter website options.");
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
    char *mem=NULL,*psi=NULL;guint64 swap_total=0,swap_free=0;
    if(g_file_get_contents("/proc/meminfo",&mem,NULL,NULL)){
        char *line=strstr(mem,"SwapTotal:");if(line)swap_total=g_ascii_strtoull(line+10,NULL,10);
        line=strstr(mem,"SwapFree:");if(line)swap_free=g_ascii_strtoull(line+9,NULL,10);g_free(mem);
    }
    double stall=-1;
    if(g_file_get_contents("/proc/pressure/memory",&psi,NULL,NULL)){
        char *line=strstr(psi,"some avg10=");if(line)stall=g_ascii_strtod(line+11,NULL);g_free(psi);
    }
    char *pressure=stall>=0?g_strdup_printf("%.2f%%",stall):g_strdup("unavailable");
    char *info=g_strdup_printf("RAM headroom (system / cgroup): %" G_GUINT64_FORMAT " MiB\nSwap used: %" G_GUINT64_FORMAT " MiB\nMemory stall (10 s): %s\nLoaded tabs: %d / %d",avail/1024,(swap_total>=swap_free?swap_total-swap_free:0)/1024,pressure,live(),max_live);g_free(pressure);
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
        "%s",tls && !errors && !t->mixed_content?"HTTPS connection verified":"Connection not verified as HTTPS");
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d),"%s",uri?uri:"");
    if(cert){
        char *subject=g_tls_certificate_get_subject_name(cert);
        if(subject){gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d),"%s\n%s",uri?uri:"",subject);g_free(subject);}
    }
    gtk_dialog_add_button(GTK_DIALOG(d),"Permissions",1);
    int response=gtk_dialog_run(GTK_DIALOG(d));gtk_widget_destroy(d);if(response==1)show_permissions();
}
static void show_permissions(void){
    Tab *t=active();if(!t || !t->view)return;
    GtkWidget *page=g_object_ref(t->page);char *key=site_key(t->uri);
    gboolean blocked=key && g_key_file_get_boolean(records,key,"DenyPermissions",NULL);
    GtkWidget *d=gtk_message_dialog_new(GTK_WINDOW(win),GTK_DIALOG_MODAL,GTK_MESSAGE_INFO,GTK_BUTTONS_CLOSE,
        "Website permissions");
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d),"%s",blocked?"New sensitive requests are blocked for this site.":"Sensitive requests require approval; no permanent grants are stored.");
    gtk_dialog_add_button(GTK_DIALOG(d),"Stop capture",1);
    if(key && !t->private_tab)gtk_dialog_add_button(GTK_DIALOG(d),blocked?"Ask again":"Block site",2);
    int response=gtk_dialog_run(GTK_DIALOG(d));gtk_widget_destroy(d);
    int index=gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page);
    if(response==1 && index>=0 && tab_at(index)->view){
        WebKitWebView *view=tab_at(index)->view;
        webkit_web_view_set_camera_capture_state(view,WEBKIT_MEDIA_CAPTURE_STATE_NONE);
        webkit_web_view_set_microphone_capture_state(view,WEBKIT_MEDIA_CAPTURE_STATE_NONE);
        webkit_web_view_set_display_capture_state(view,WEBKIT_MEDIA_CAPTURE_STATE_NONE);
    }
    if(response==2 && key){g_key_file_set_boolean(records,key,"DenyPermissions",!blocked);save_records();}
    g_free(key);g_object_unref(page);
}
static gboolean permission(WebKitWebView *v,WebKitPermissionRequest *request,Tab *t){
    (void)v;
    const char *kind=NULL;
    if(WEBKIT_IS_GEOLOCATION_PERMISSION_REQUEST(request))kind="location";
    else if(WEBKIT_IS_USER_MEDIA_PERMISSION_REQUEST(request))kind="camera or microphone";
    else if(WEBKIT_IS_NOTIFICATION_PERMISSION_REQUEST(request))kind="notifications";
    char *key=site_key(t->uri);
    gboolean blocked=key && g_key_file_get_boolean(records,key,"DenyPermissions",NULL);g_free(key);
    if(blocked || !kind || t!=active() || t->mixed_content || !t->uri || !g_str_has_prefix(t->uri,"https://")){webkit_permission_request_deny(request);return TRUE;}
    /* The public signal does not expose a trustworthy requesting frame origin
       for every type. Do not label an embedded origin as the top-level site. */
    char *s=g_strdup_printf("Allow this page or an embedded frame to access %s for this request?\n%s",kind,t->uri?t->uri:"");
    GtkWidget *page=g_object_ref(t->page);
    char *uri=g_strdup(t->uri);
    g_object_ref(request);gboolean yes=confirm(s);g_free(s);
    int index=gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page);
    if(yes && index>=0 && tab_at(index)==active() && tab_at(index)->view==v && !g_strcmp0(uri,tab_at(index)->uri))
        webkit_permission_request_allow(request);
    else webkit_permission_request_deny(request);
    g_object_unref(page);g_free(uri);
    g_object_unref(request);return TRUE;
}
static void cleared(GObject *o,GAsyncResult *res,gpointer p){
    (void)p;GError *e=NULL;
    if(webkit_website_data_manager_clear_finish(WEBKIT_WEBSITE_DATA_MANAGER(o),res,&e))msg("Website data cleared.");
    else{msg(e?e->message:"Unable to clear website data.");g_clear_error(&e);}
}
static void clear_data(void){
    if(!confirm("Clear all stored website data, cookies and cache? This signs you out of sites."))return;
    if(!ensure_context())return;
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
static void cancel_download(GtkButton *b,gpointer p){
    WebKitDownload *d=p;
    if(!g_object_get_data(G_OBJECT(d),"kw-finished"))webkit_download_cancel(d);
    gtk_widget_set_sensitive(GTK_WIDGET(b),FALSE);
}
static void show_downloads(void){
    GtkWidget *d=gtk_dialog_new_with_buttons("Downloads",GTK_WINDOW(win),GTK_DIALOG_MODAL,"Close",GTK_RESPONSE_CLOSE,NULL);
    gtk_window_set_default_size(GTK_WINDOW(d),440,440);
    GtkWidget *outer=gtk_dialog_get_content_area(GTK_DIALOG(d)),*scroll=gtk_scrolled_window_new(NULL,NULL);
    GtkWidget *box=gtk_box_new(GTK_ORIENTATION_VERTICAL,8);gtk_container_set_border_width(GTK_CONTAINER(box),16);
    gtk_container_add(GTK_CONTAINER(scroll),box);gtk_box_pack_start(GTK_BOX(outer),scroll,TRUE,TRUE,0);
    if(!download_items->len)gtk_box_pack_start(GTK_BOX(box),gtk_label_new("No downloads in this session."),FALSE,FALSE,0);
    for(guint i=0;i<download_items->len;i++){
        DownloadItem *entry=g_ptr_array_index(download_items,i);
        WebKitDownload *item=entry->download;
        const char *dest=item?webkit_download_get_destination(item):NULL;
        char *name=item?(dest?g_path_get_basename(dest):g_strdup("Pending download")):g_strdup(entry->name);
        gboolean done=!item;
        const char *state=entry->failed?"Failed / cancelled":done?"Complete":"Downloading";
        double progress=item?webkit_download_get_estimated_progress(item):entry->progress;
        char *caption=g_strdup_printf("%s\n%s — %.0f%%",name,state,100*progress);
        GtkWidget *row=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8),*label=gtk_label_new(caption);
        gtk_label_set_ellipsize(GTK_LABEL(label),PANGO_ELLIPSIZE_END);gtk_label_set_max_width_chars(GTK_LABEL(label),30);
        gtk_label_set_xalign(GTK_LABEL(label),0);gtk_widget_set_size_request(row,-1,64);
        gtk_box_pack_start(GTK_BOX(row),label,TRUE,TRUE,0);
        if(!done){
            GtkWidget *cancel=gtk_button_new_with_label("Cancel");
            g_signal_connect_data(cancel,"clicked",G_CALLBACK(cancel_download),item,NULL,0);
            g_object_set_data_full(G_OBJECT(cancel),"download-ref",g_object_ref(item),g_object_unref);
            gtk_box_pack_end(GTK_BOX(row),cancel,FALSE,FALSE,0);
        }
        gtk_box_pack_start(GTK_BOX(box),row,FALSE,FALSE,0);g_free(name);g_free(caption);
    }
    gtk_widget_show_all(d);gtk_dialog_run(GTK_DIALOG(d));gtk_widget_destroy(d);
}
static void edit_search(void){
    GtkWidget *d=gtk_dialog_new_with_buttons("Search engine",GTK_WINDOW(win),GTK_DIALOG_MODAL,"Cancel",GTK_RESPONSE_CANCEL,"Save",GTK_RESPONSE_ACCEPT,NULL);
    GtkWidget *box=gtk_dialog_get_content_area(GTK_DIALOG(d)),*combo=gtk_combo_box_text_new();
    gtk_container_set_border_width(GTK_CONTAINER(box),24);gtk_widget_set_size_request(combo,280,64);
    static const char *names[]={"DuckDuckGo","Google","Bing","Brave Search"};
    for(guint i=0;i<G_N_ELEMENTS(names);i++)gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo),names[i]);
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo),search_engine);gtk_box_pack_start(GTK_BOX(box),combo,FALSE,FALSE,0);
    gtk_widget_show_all(d);
    if(gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT){
        int n=gtk_combo_box_get_active(GTK_COMBO_BOX(combo));
        if(n>=0 && n<(int)G_N_ELEMENTS(names)){search_engine=n;g_key_file_set_integer(records,"Settings","SearchEngine",n);save_records();}
    }
    gtk_widget_destroy(d);
}
static void reader_ready(GObject *o,GAsyncResult *res,gpointer p){
    GtkWidget *page=p;GError *error=NULL;
    JSCValue *value=webkit_web_view_evaluate_javascript_finish(WEBKIT_WEB_VIEW(o),res,&error);
    if(!value){if(win)msg(error?error->message:"Reader unavailable.");g_clear_error(&error);g_object_unref(page);return;}
    char *text=jsc_value_to_string(value);g_object_unref(value);
    Tab *t=win && tabs && gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page)>=0?g_object_get_data(G_OBJECT(page),"tab"):NULL;
    if(!t || t!=active() || G_OBJECT(t->view)!=o || !text || !*text){
        g_free(text);g_object_unref(page);return;
    }
    /* User explicitly requested reader. Ask before discarding live state.
       The GTK reader contains only the bounded text snapshot, no WebView. */
    if(!downloads && !t->pinned && !webkit_web_view_is_loading(t->view) &&
       !webkit_web_view_is_playing_audio(t->view) &&
       webkit_web_view_get_camera_capture_state(t->view)==WEBKIT_MEDIA_CAPTURE_STATE_NONE &&
       webkit_web_view_get_microphone_capture_state(t->view)==WEBKIT_MEDIA_CAPTURE_STATE_NONE &&
       webkit_web_view_get_display_capture_state(t->view)==WEBKIT_MEDIA_CAPTURE_STATE_NONE){
        gboolean release=confirm("Unload the original webpage while reading? Unsaved forms and live state may be lost. Reload to return.");
        t=win && tabs && gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page)>=0?g_object_get_data(G_OBJECT(page),"tab"):NULL;
        if(!t || t!=active() || G_OBJECT(t->view)!=o){g_free(text);g_object_unref(page);return;}
        if(release && !downloads && !t->pinned && !webkit_web_view_is_loading(t->view) &&
           !webkit_web_view_is_playing_audio(t->view) &&
           webkit_web_view_get_camera_capture_state(t->view)==WEBKIT_MEDIA_CAPTURE_STATE_NONE &&
           webkit_web_view_get_microphone_capture_state(t->view)==WEBKIT_MEDIA_CAPTURE_STATE_NONE &&
           webkit_web_view_get_display_capture_state(t->view)==WEBKIT_MEDIA_CAPTURE_STATE_NONE)unload(t);
    }
    g_object_unref(page);
    GtkWidget *d=gtk_dialog_new_with_buttons("Reader",GTK_WINDOW(win),GTK_DIALOG_MODAL,"Close",GTK_RESPONSE_CLOSE,NULL);
    gtk_window_set_default_size(GTK_WINDOW(d),MIN(660,MAX(300,gtk_widget_get_allocated_width(win)-24)),MIN(680,MAX(160,gtk_widget_get_allocated_height(win)-80)));
    GtkWidget *scroll=gtk_scrolled_window_new(NULL,NULL),*view=gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(view),FALSE);gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(view),FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(view),GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(view),24);gtk_text_view_set_right_margin(GTK_TEXT_VIEW(view),24);
    GtkTextBuffer *buffer=gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));gtk_text_buffer_set_text(buffer,text,-1);
    GtkTextTag *tag=gtk_text_buffer_create_tag(buffer,"reader-size","size-points",16.0,NULL);
    GtkTextIter first,last;gtk_text_buffer_get_bounds(buffer,&first,&last);gtk_text_buffer_apply_tag(buffer,tag,&first,&last);
    gtk_container_add(GTK_CONTAINER(scroll),view);gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(d))),scroll,TRUE,TRUE,0);
    gtk_widget_show_all(d);gtk_dialog_run(GTK_DIALOG(d));gtk_widget_destroy(d);g_free(text);
}
static void show_reader(void){
    Tab *t=active();if(!t || !t->view)return;
    webkit_web_view_evaluate_javascript(t->view,"(()=>{const a=document.querySelector('article,main,[role=main]')||document.body;return a?(a.innerText||'').slice(0,200000):''})()",-1,"kaarne-reader",NULL,NULL,reader_ready,g_object_ref(t->page));
}

static gboolean release_context(gpointer p){
    (void)p;context_timer=0;
    if(win && tabs && !live() && !downloads && context){
        /* The engine library stays resident, but the unused context and its
           network process can be released. Active views are never affected. */
        g_clear_object(&context);
    }
    return G_SOURCE_REMOVE;
}
static void maybe_release_context(void){
    if(win && tabs && context && !live() && !downloads && !context_timer)
        context_timer=g_timeout_add_seconds(15,release_context,NULL);
}
