/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Device-independent browser chrome; GTK handles focus, input and accessibility. */
static void style(GtkWidget *w,const char *name){
    gtk_style_context_add_class(gtk_widget_get_style_context(w),name);
}
static gboolean icon_draw(GtkWidget *w,cairo_t *cr,gpointer data){
    (void)data;
    const char *name=g_object_get_data(G_OBJECT(w),"kw-icon");
    if(!name)return FALSE;
    GdkRGBA color;
    gtk_style_context_get_color(gtk_widget_get_style_context(w),gtk_widget_get_state_flags(w),&color);
    gdk_cairo_set_source_rgba(cr,&color);
    cairo_translate(cr,(gtk_widget_get_allocated_width(w)-32)/2.0,(gtk_widget_get_allocated_height(w)-32)/2.0);
    cairo_scale(cr,32.0/24.0,32.0/24.0);
    cairo_set_line_width(cr,1.7);cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
#define M(x,y) cairo_move_to(cr,x,y)
#define L(x,y) cairo_line_to(cr,x,y)
#define R(x,y,w,h) cairo_rectangle(cr,x,y,w,h)
    if(!strcmp(name,"back")||!strcmp(name,"forward")){
        if(!strcmp(name,"forward")){cairo_translate(cr,24,0);cairo_scale(cr,-1,1);}
        M(19,12);L(5,12);M(12,5);L(5,12);L(12,19);
    }else if(!strcmp(name,"home")){
        M(3,11);L(12,3);L(21,11);M(5,10);L(5,21);L(10,21);L(10,15);L(14,15);L(14,21);L(19,21);L(19,10);
    }else if(!strcmp(name,"reload")){
        cairo_arc(cr,12,12,8,-.65,4.9);M(20,4);L(20,10);L(14,10);
    }else if(!strcmp(name,"stop")){R(6,6,12,12);}
    else if(!strcmp(name,"menu")){for(int y=5;y<=19;y+=7){M(5,y);L(19,y);}}
    else if(!strcmp(name,"tabs")){R(4,4,13,13);M(9,20);L(20,20);L(20,9);}
    else if(!strcmp(name,"new")){M(12,4);L(12,20);M(4,12);L(20,12);}
    else if(!strcmp(name,"close")){M(6,6);L(18,18);M(18,6);L(6,18);}
    else if(!strcmp(name,"bookmark")){M(6,4);L(18,4);L(18,21);L(12,17);L(6,21);cairo_close_path(cr);}
    else if(!strcmp(name,"history")){cairo_arc(cr,12,12,9,0,6.283);M(12,7);L(12,12);L(16,14);}
    else if(!strcmp(name,"find")){cairo_arc(cr,10,10,6,0,6.283);M(15,15);L(21,21);}
    else if(!strcmp(name,"settings")){
        for(int i=0;i<3;i++){int y=5+7*i;int x=i==1?15:9;M(3,y);L(x-2,y);M(x+2,y);L(21,y);M(x,y-3);L(x,y+3);}
    }else if(!strcmp(name,"up")||!strcmp(name,"down")){
        if(!strcmp(name,"down")){cairo_translate(cr,0,24);cairo_scale(cr,1,-1);}
        M(5,14);L(12,7);L(19,14);
    }else if(!strcmp(name,"go")){M(5,12);L(19,12);M(12,5);L(19,12);L(12,19);}
    cairo_stroke(cr);
#undef M
#undef L
#undef R
    return FALSE;
}
static GtkWidget *glyph(const char *name){
    GtkWidget *w=gtk_drawing_area_new();
    gtk_widget_set_size_request(w,32,32);
    g_object_set_data(G_OBJECT(w),"kw-icon",(gpointer)name);
    g_signal_connect(w,"draw",G_CALLBACK(icon_draw),NULL);return w;
}
static GtkWidget *tool(const char *icon,const char *label,const char *cmd){
    GtkWidget *b=gtk_button_new();style(b,"kw-tool");
    gtk_widget_set_size_request(b,64,64);
    gtk_widget_set_tooltip_text(b,label);
    atk_object_set_name(gtk_widget_get_accessible(b),label);
    gtk_container_add(GTK_CONTAINER(b),glyph(icon));
    if(cmd)g_signal_connect(b,"clicked",G_CALLBACK(command),(gpointer)cmd);
    return b;
}
static GtkWidget *text_button(const char *label,const char *cmd){
    GtkWidget *b=gtk_button_new_with_label(label);style(b,"kw-control");
    gtk_widget_set_size_request(b,64,64);
    if(cmd)g_signal_connect(b,"clicked",G_CALLBACK(command),(gpointer)cmd);
    return b;
}
static GtkWidget *heading(const char *s){
    GtkWidget *l=gtk_label_new(s);style(l,"kw-heading");gtk_label_set_xalign(GTK_LABEL(l),0);return l;
}
static GtkWidget *panel(GtkWidget *popover){
    GtkWidget *b=gtk_box_new(GTK_ORIENTATION_VERTICAL,8);
    gtk_widget_set_margin_start(b,16);gtk_widget_set_margin_end(b,16);
    gtk_widget_set_margin_top(b,16);gtk_widget_set_margin_bottom(b,16);
    gtk_container_add(GTK_CONTAINER(popover),b);return b;
}
static void update_count(void){
    if(tab_count){char *s=g_strdup_printf("%d",count());gtk_label_set_text(GTK_LABEL(tab_count),s);g_free(s);}
}
static void pop_command(GtkWidget *w,gpointer data){
    if(menu_popover)gtk_popover_popdown(GTK_POPOVER(menu_popover));
    if(tabs_popover)gtk_popover_popdown(GTK_POPOVER(tabs_popover));
    command(w,data);
}
static void panel_row(GtkWidget *box,const char *icon,const char *label,const char *cmd){
    GtkWidget *b=gtk_button_new();style(b,"kw-row");gtk_widget_set_size_request(b,280,64);
    GtkWidget *row=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,16);
    if(icon)gtk_box_pack_start(GTK_BOX(row),glyph(icon),FALSE,FALSE,0);
    GtkWidget *l=gtk_label_new(label);gtk_label_set_xalign(GTK_LABEL(l),0);
    gtk_box_pack_start(GTK_BOX(row),l,TRUE,TRUE,0);gtk_container_add(GTK_CONTAINER(b),row);
    g_signal_connect(b,"clicked",G_CALLBACK(pop_command),(gpointer)cmd);
    gtk_box_pack_start(GTK_BOX(box),b,FALSE,FALSE,0);
}
static void divider(GtkWidget *box){
    GtkWidget *line=gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_start(line,16);gtk_widget_set_margin_end(line,16);
    gtk_box_pack_start(GTK_BOX(box),line,FALSE,FALSE,0);
}
static void clear_panel(GtkWidget *p){
    GList *children=gtk_container_get_children(GTK_CONTAINER(p));
    for(GList *l=children;l;l=l->next)gtk_widget_destroy(GTK_WIDGET(l->data));
    g_list_free(children);
}
static GtkWidget *scroll_panel(GtkWidget *parent,int height){
    GtkWidget *sc=gtk_scrolled_window_new(NULL,NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(sc),height);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(sc),TRUE);
    gtk_widget_set_size_request(sc,300,-1);
    gtk_box_pack_start(GTK_BOX(parent),sc,TRUE,TRUE,0);
    GtkWidget *body=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    gtk_container_add(GTK_CONTAINER(sc),body);return body;
}
static int panel_height(void){
    int h=gtk_widget_get_allocated_height(win);
    return CLAMP(h-200,100,560);
}
static void show_menu(void){
    clear_panel(menu_popover);
    GtkWidget *root=panel(menu_popover);
    gtk_box_pack_start(GTK_BOX(root),heading("Menu"),FALSE,FALSE,0);
    GtkWidget *quick=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    const char *icons[]={"back","forward","reload","bookmark"};
    const char *names[]={"Back","Forward","Reload / stop","Add bookmark"};
    const char *cmds[]={"back","forward","reload","bookmark"};
    for(unsigned i=0;i<G_N_ELEMENTS(icons);i++){
        GtkWidget *b=tool(icons[i],names[i],NULL);
        if(i==0)gtk_widget_set_sensitive(b,gtk_widget_get_sensitive(back));
        if(i==1)gtk_widget_set_sensitive(b,gtk_widget_get_sensitive(forward));
        g_signal_connect(b,"clicked",G_CALLBACK(pop_command),(gpointer)cmds[i]);
        gtk_box_pack_start(GTK_BOX(quick),b,TRUE,TRUE,0);
    }
    gtk_box_pack_start(GTK_BOX(root),quick,FALSE,FALSE,0);
    divider(root);
    GtkWidget *body=scroll_panel(root,panel_height());
    panel_row(body,"bookmark","Bookmarks","Bookmarks");divider(body);
    panel_row(body,"history","History","History");divider(body);
    panel_row(body,"find","Find on page","find");divider(body);
    panel_row(body,"down","Find next","find-next");divider(body);
    panel_row(body,"close","Clear find highlights","find-end");divider(body);
    panel_row(body,"up","Page up","page-up");divider(body);
    panel_row(body,"down","Page down","page-down");divider(body);
    panel_row(body,"settings","Page options","content");divider(body);
    panel_row(body,"history","Downloads","downloads");divider(body);
    panel_row(body,"history","Recently closed","reopen");divider(body);
    panel_row(body,"settings","Connection and permissions","site-info");divider(body);
    panel_row(body,"settings","Save page","save-page");divider(body);
    panel_row(body,"bookmark","Read as text / unload","reader");divider(body);
    panel_row(body,"close","Unload current page","suspend");divider(body);
    panel_row(body,"settings","Saved login","passwords");divider(body);
    panel_row(body,"settings","Fullscreen","fullscreen");divider(body);
    panel_row(body,"settings","Settings","settings");
    gtk_widget_show_all(menu_popover);gtk_popover_popup(GTK_POPOVER(menu_popover));
}
static void select_tab(GtkWidget *w,gpointer data){
    (void)w;GtkWidget *page=data;
    int i=gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page);
    if(i>=0){
        gtk_popover_popdown(GTK_POPOVER(tabs_popover));
        gtk_notebook_set_current_page(GTK_NOTEBOOK(tabs),i);
        Tab *t=active();if(t && !t->view && (t->session || web_uri(t->uri)))restore(t);
    }
}
static void close_from_list(GtkWidget *w,gpointer data){
    (void)w;GtkWidget *page=data;
    if(downloads && !confirm("Downloads are running. Close tab anyway?"))return;
    int i=gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page);
    if(i>=0){gtk_popover_popdown(GTK_POPOVER(tabs_popover));request_close(tab_at(i));}
}
static void show_tabs(void){
    clear_panel(tabs_popover);
    GtkWidget *root=panel(tabs_popover);
    GtkWidget *top=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    char *s=g_strdup_printf("Tabs  ·  %d",count());
    gtk_box_pack_start(GTK_BOX(top),heading(s),TRUE,TRUE,0);g_free(s);
    GtkWidget *add=tool("new","New tab",NULL);
    g_signal_connect(add,"clicked",G_CALLBACK(pop_command),"new");
    gtk_box_pack_end(GTK_BOX(top),add,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(root),top,FALSE,FALSE,0);
    GtkWidget *priv=gtk_button_new_with_label("New private tab");style(priv,"kw-control");
    gtk_widget_set_size_request(priv,-1,64);g_signal_connect(priv,"clicked",G_CALLBACK(pop_command),"private");
    gtk_box_pack_start(GTK_BOX(root),priv,FALSE,FALSE,0);
    GtkWidget *body=scroll_panel(root,panel_height());
    for(int i=0;i<count();i++){
        Tab *t=tab_at(i);GtkWidget *row=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
        GtkWidget *b=gtk_button_new();style(b,"kw-row");gtk_widget_set_size_request(b,240,72);
        if(t==active())style(b,"kw-selected");
        GtkWidget *labels=gtk_box_new(GTK_ORIENTATION_VERTICAL,2);
        const char *title=t->title?t->title:(t->uri && strcmp(t->uri,"about:blank")?t->uri:"New tab");
        GtkWidget *l=gtk_label_new(title);gtk_label_set_xalign(GTK_LABEL(l),0);
        gtk_label_set_max_width_chars(GTK_LABEL(l),22);gtk_label_set_ellipsize(GTK_LABEL(l),PANGO_ELLIPSIZE_END);
        GtkWidget *meta=gtk_label_new(t->private_tab?"Private":t->pinned?"Keep loaded":t->view?(t==active()?"Current tab":"Loaded"):(t->session || web_uri(t->uri)?"Unloaded":"New tab"));
        style(meta,"kw-meta");gtk_label_set_xalign(GTK_LABEL(meta),0);
        gtk_box_pack_start(GTK_BOX(labels),l,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(labels),meta,FALSE,FALSE,0);
        gtk_container_add(GTK_CONTAINER(b),labels);
        g_signal_connect(b,"clicked",G_CALLBACK(select_tab),g_object_ref(t->page));
        g_object_set_data_full(G_OBJECT(b),"page-ref",t->page,g_object_unref);
        gtk_box_pack_start(GTK_BOX(row),b,TRUE,TRUE,0);
        GtkWidget *close=tool("close","Close tab",NULL);
        g_signal_connect(close,"clicked",G_CALLBACK(close_from_list),t->page);
        gtk_box_pack_end(GTK_BOX(row),close,FALSE,FALSE,0);
        gtk_box_pack_start(GTK_BOX(body),row,FALSE,FALSE,0);
        if(i+1<count())divider(body);
    }
    gtk_widget_show_all(tabs_popover);gtk_popover_popup(GTK_POPOVER(tabs_popover));
}
static void set_eink(gboolean enabled){
    eink=enabled;g_key_file_set_boolean(records,"Settings","EInk",eink);save_records();
    GtkSettings *settings=gtk_settings_get_default();
    if(settings)g_object_set(settings,"gtk-enable-animations",!eink,NULL);
    for(int i=0;i<count();i++)apply_profile(tab_at(i));
}
static void set_motion(gboolean enabled){
    reduce_motion=enabled;g_key_file_set_boolean(records,"Settings","ReduceMotion",reduce_motion);save_records();
    for(int i=0;i<count();i++)apply_motion(tab_at(i));
}
static void toggle_eink(GtkToggleButton *b,gpointer p){(void)p;set_eink(gtk_toggle_button_get_active(b));}
static void toggle_motion(GtkToggleButton *b,gpointer p){(void)p;set_motion(gtk_toggle_button_get_active(b));}
static void show_settings(void){
    GtkWidget *d=gtk_dialog_new_with_buttons("Settings",GTK_WINDOW(win),GTK_DIALOG_MODAL,"Close",GTK_RESPONSE_CLOSE,NULL);
    style(d,"kw-dialog");gtk_window_set_default_size(GTK_WINDOW(d),440,420);
    GtkWidget *content=gtk_dialog_get_content_area(GTK_DIALOG(d));
    GtkWidget *sc=gtk_scrolled_window_new(NULL,NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(sc),CLAMP(gtk_widget_get_allocated_height(win)-150,120,660));
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(sc),TRUE);
    gtk_box_pack_start(GTK_BOX(content),sc,TRUE,TRUE,0);
    GtkWidget *box=gtk_box_new(GTK_ORIENTATION_VERTICAL,8);
    gtk_container_set_border_width(GTK_CONTAINER(box),24);gtk_container_add(GTK_CONTAINER(sc),box);
    gtk_box_pack_start(GTK_BOX(box),heading("Display"),FALSE,FALSE,0);
    GtkWidget *e=gtk_check_button_new_with_label("E Ink mode");
    GtkWidget *m=gtk_check_button_new_with_label("Reduce page animations");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(e),eink);gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(m),reduce_motion);
    gtk_widget_set_size_request(e,-1,64);gtk_widget_set_size_request(m,-1,64);
    g_signal_connect(e,"toggled",G_CALLBACK(toggle_eink),NULL);g_signal_connect(m,"toggled",G_CALLBACK(toggle_motion),NULL);
    gtk_box_pack_start(GTK_BOX(box),e,FALSE,FALSE,0);divider(box);gtk_box_pack_start(GTK_BOX(box),m,FALSE,FALSE,0);
    GtkWidget *zoom=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    gtk_box_pack_start(GTK_BOX(zoom),text_button("−","zoom-out"),TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(zoom),text_button("100%","zoom-reset"),TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(zoom),text_button("+","zoom-in"),TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(box),zoom,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(box),text_button("Default website options","default-content"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(box),text_button("Home page","home-edit"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(box),text_button("Search engine","search-edit"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(box),heading("Memory and history"),FALSE,FALSE,0);
    char *s=g_strdup_printf("%d of %d live tabs",live(),max_live);
    GtkWidget *meta=gtk_label_new(s);g_free(s);style(meta,"kw-meta");gtk_label_set_xalign(GTK_LABEL(meta),0);
    gtk_box_pack_start(GTK_BOX(box),meta,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(box),text_button("Unload background tabs","unload"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(box),text_button("Memory and session","memory"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(box),text_button("Clear history","clear-history"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(box),text_button("Clear website data","clear-data"),FALSE,FALSE,0);
    gtk_widget_show_all(d);gtk_dialog_run(GTK_DIALOG(d));gtk_widget_destroy(d);
}
static void edit_home(void){
    GtkWidget *d=gtk_dialog_new_with_buttons("Home page",GTK_WINDOW(win),GTK_DIALOG_MODAL,
        "Cancel",GTK_RESPONSE_CANCEL,"Save",GTK_RESPONSE_ACCEPT,NULL);
    style(d,"kw-dialog");
    GtkWidget *box=gtk_dialog_get_content_area(GTK_DIALOG(d));
    gtk_container_set_border_width(GTK_CONTAINER(box),24);
    GtkWidget *e=gtk_entry_new();gtk_entry_set_placeholder_text(GTK_ENTRY(e),"Empty: native start page");
    gtk_entry_set_text(GTK_ENTRY(e),home_uri?home_uri:"");
    gtk_widget_set_size_request(e,300,56);gtk_box_pack_start(GTK_BOX(box),e,FALSE,FALSE,0);
    gtk_widget_show_all(d);
    if(gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT){
        char *s=g_strdup(gtk_entry_get_text(GTK_ENTRY(e)));g_strstrip(s);
        if(!*s || web_uri(s)){
            g_free(home_uri);home_uri=*s?g_strdup(s):NULL;
            g_key_file_set_string(records,"Settings","Home",home_uri?home_uri:"");save_records();
        }else msg("Home page must be an HTTP or HTTPS URL.");
        g_free(s);
    }
    gtk_widget_destroy(d);
}
static void show_content(gboolean defaults){
    Tab *t=active();
    if(!defaults && !t)return;
    GtkWidget *page=!defaults?g_object_ref(t->page):NULL;
    guint value=allowed_content(defaults?default_content:t->content);
    GtkWidget *d=gtk_dialog_new_with_buttons(defaults?"Default website options":"This tab",GTK_WINDOW(win),GTK_DIALOG_MODAL,
        "Cancel",GTK_RESPONSE_CANCEL,defaults?"Save":"Apply / reload",GTK_RESPONSE_ACCEPT,NULL);
    style(d,"kw-dialog");gtk_window_set_default_size(GTK_WINDOW(d),440,560);
    GtkWidget *outer=gtk_dialog_get_content_area(GTK_DIALOG(d));
    GtkWidget *sc=gtk_scrolled_window_new(NULL,NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(sc),CLAMP(gtk_widget_get_allocated_height(win)-170,120,560));
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(sc),TRUE);
    gtk_box_pack_start(GTK_BOX(outer),sc,TRUE,TRUE,0);
    GtkWidget *box=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    gtk_container_set_border_width(GTK_CONTAINER(box),24);gtk_container_add(GTK_CONTAINER(sc),box);
    static const char *names[]={"Mobile website","JavaScript","Images","Audio and video","WebGL","Web Audio","WebRTC","Autoplay","Downloaded fonts","Third-party scripts","Third-party frames","Allow known ad / tracker domains","Service workers (if supported)","Speculative prefetch (if supported)"};
    GtkWidget *checks[G_N_ELEMENTS(names)];
    for(guint i=0;i<G_N_ELEMENTS(names);i++){
        checks[i]=gtk_check_button_new_with_label(names[i]);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(checks[i]),!!(value&(1u<<i)));
        if(reader_no_media() && ((1u<<i)&MEDIA_CONTENT)){
            /* Preserve bit positions for old profiles, omit unavailable controls. */
            gtk_widget_set_no_show_all(checks[i],TRUE);
            gtk_widget_set_sensitive(checks[i],FALSE);
        }else {
            gtk_widget_set_size_request(checks[i],-1,64);gtk_box_pack_start(GTK_BOX(box),checks[i],FALSE,FALSE,0);
            divider(box);
            continue;
        }
        gtk_box_pack_start(GTK_BOX(box),checks[i],FALSE,FALSE,0);
    }
    GtkWidget *pin=NULL,*site_save=NULL;
    if(!defaults){
        pin=gtk_check_button_new_with_label("Keep tab loaded");gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(pin),t->pinned);
        gtk_widget_set_size_request(pin,-1,64);gtk_box_pack_start(GTK_BOX(box),pin,FALSE,FALSE,0);
        site_save=gtk_check_button_new_with_label("Remember for this website");
        gtk_widget_set_sensitive(site_save,!t->private_tab && web_uri(t->uri));gtk_widget_set_size_request(site_save,-1,64);
        gtk_box_pack_start(GTK_BOX(box),site_save,FALSE,FALSE,0);
    }
    GtkWidget *hint=gtk_label_new(defaults?"Applies to new tabs.":"Changes reload the page and can lose unsaved forms.");
    gtk_label_set_line_wrap(GTK_LABEL(hint),TRUE);style(hint,"kw-meta");gtk_box_pack_start(GTK_BOX(box),hint,FALSE,FALSE,0);
    gtk_dialog_add_button(GTK_DIALOG(d),"Full",1);gtk_dialog_add_button(GTK_DIALOG(d),"Text only",2);
    gtk_dialog_add_button(GTK_DIALOG(d),"Light",3);
    gtk_dialog_add_button(GTK_DIALOG(d),"Default",4);
    if(!defaults && !t->private_tab)gtk_dialog_add_button(GTK_DIALOG(d),"Forget site",5);
    gtk_widget_show_all(d);
    int response;
    while((response=gtk_dialog_run(GTK_DIALOG(d)))>=1 && response<=4){
        guint preset=response==1?FULL_CONTENT:response==3?(JAVASCRIPT|IMAGES|THIRD_SCRIPTS|THIRD_FRAMES):response==4?recommended_content():0;
        preset=allowed_content(preset);
        for(guint i=response==4?0:1;i<G_N_ELEMENTS(names);i++)gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(checks[i]),!!(preset&(1u<<i)));
    }
    if(response==GTK_RESPONSE_ACCEPT){
        guint next=0;
        for(guint i=0;i<G_N_ELEMENTS(names);i++)if(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(checks[i])))next|=1u<<i;
        next=allowed_content(next);
        if(defaults){default_content=next;g_key_file_set_integer(records,"Settings","Content",(int)next);g_key_file_set_integer(records,"Settings","ContentVersion",3);save_records();}
        else{
            int index=gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page);
            if(index>=0){
                t=tab_at(index);t->pinned=gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(pin));schedule_session();
                gboolean changed=t->content!=next;
                t->content=next;t->content_override=TRUE;
                if(site_save && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(site_save))){remember_site(t);t->content_override=FALSE;}
                if(changed){
                    if(t->view){apply_content(t);webkit_web_view_reload(t->view);}
                }
            }
        }
    }
    gtk_widget_destroy(d);if(page)g_object_unref(page);
    if(response==5)forget_site();
}
static void entry_go(GtkEntry *e,GtkEntryIconPosition pos,GdkEvent *event,gpointer p){
    (void)event;(void)p;if(pos==GTK_ENTRY_ICON_SECONDARY)entered(e,NULL);else show_site_info();
}
static void chrome_css(void){
    static const char css[]=
      ".kw-window,.kw-dialog,.kw-popover{background-color:#fff;color:#222;}"
      ".kw-toolbar{background-color:#fff;border-bottom:2px solid #ccc;padding:8px 16px;}"
      ".kw-toolbar button,.kw-popover button,.kw-dialog button{font:20px Sans;}"
      ".kw-tool,.kw-row{background-image:none;background-color:#fff;color:#222;border:0;box-shadow:none;border-radius:8px;padding:0;}"
      ".kw-tool:hover,.kw-row:hover{background-color:#fff;color:#222;}"
      ".kw-tool:active,.kw-row:active,.kw-selected{background-color:#eee;color:#000;}"
      ".kw-tool:disabled,.kw-tool:disabled drawingarea{color:#999;}"
      ".kw-tool:focus,.kw-row:focus,.kw-control:focus,.kw-address:focus{outline:3px solid #222;outline-offset:-3px;}"
      ".kw-address{font:20px Sans;background-image:none;background-color:#fff;color:#222;border:2px solid #ccc;border-radius:16px;box-shadow:none;padding:0 12px;}"
      ".kw-address selection{background-color:#222;color:#fff;}"
      ".kw-popover{border:2px solid #ccc;border-radius:16px;box-shadow:none;padding:0;}"
      ".kw-row{padding:0 12px;font:24px Sans;}"
      ".kw-heading{font:bold 24px Sans;color:#222;}"
      ".kw-meta{font:18px Sans;color:#555;}"
      ".kw-control{background-image:none;background-color:#fff;color:#222;border:2px solid #777;border-radius:16px;box-shadow:none;padding:4px 12px;}"
      ".kw-control:active{background-color:#eee;}"
      ".kw-dialog checkbutton{font:24px Sans;color:#222;}"
      ".kw-dialog separator,.kw-popover separator{background-color:#ccc;min-height:1px;}"
      ".kw-status{background-color:#eee;color:#222;font:18px Sans;padding:4px 16px;}"
      ".kw-window notebook{border:0;padding:0;}";
    GtkCssProvider *p=gtk_css_provider_new();gtk_css_provider_load_from_data(p,css,-1,NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(p),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(p);
}
static void make_window(void){
    chrome_css();
    win=gtk_application_window_new(app);style(win,"kw-window");
    gtk_window_set_wmclass(GTK_WINDOW(win),"kaarne-web","KaarneWeb");
    gtk_window_set_title(GTK_WINDOW(win),"Kaarne Web");
    gtk_window_set_default_size(GTK_WINDOW(win),720,800);
    g_signal_connect(win,"key-press-event",G_CALLBACK(key_pressed),NULL);
    g_signal_connect(win,"delete-event",G_CALLBACK(window_delete),NULL);
    GtkWidget *layout=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    gtk_container_add(GTK_CONTAINER(win),layout);
    GtkWidget *bar=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);style(bar,"kw-toolbar");
    back=tool("back","Back","back");forward=tool("forward","Forward","forward");
    GtkWidget *home=tool("home","Home","home");
    gtk_widget_set_sensitive(back,FALSE);gtk_widget_set_sensitive(forward,FALSE);
    gtk_box_pack_start(GTK_BOX(bar),back,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(bar),forward,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(bar),home,FALSE,FALSE,0);
    address=gtk_entry_new();style(address,"kw-address");
    gtk_entry_set_placeholder_text(GTK_ENTRY(address),"Address or search");
    gtk_entry_set_width_chars(GTK_ENTRY(address),4);gtk_widget_set_size_request(address,100,56);
    gtk_widget_set_valign(address,GTK_ALIGN_CENTER);
    gtk_entry_set_icon_from_icon_name(GTK_ENTRY(address),GTK_ENTRY_ICON_SECONDARY,"go-next-symbolic");
    gtk_entry_set_icon_activatable(GTK_ENTRY(address),GTK_ENTRY_ICON_PRIMARY,TRUE);
    gtk_entry_set_icon_activatable(GTK_ENTRY(address),GTK_ENTRY_ICON_SECONDARY,TRUE);
    gtk_entry_set_icon_tooltip_text(GTK_ENTRY(address),GTK_ENTRY_ICON_SECONDARY,"Go");
    g_signal_connect(address,"icon-release",G_CALLBACK(entry_go),NULL);
    g_signal_connect(address,"activate",G_CALLBACK(entered),NULL);
    gtk_box_pack_start(GTK_BOX(bar),address,TRUE,TRUE,0);
    reload_button=tool("reload","Reload","reload");gtk_box_pack_start(GTK_BOX(bar),reload_button,FALSE,FALSE,0);
    GtkWidget *tb=gtk_button_new();style(tb,"kw-tool");gtk_widget_set_size_request(tb,64,64);
    atk_object_set_name(gtk_widget_get_accessible(tb),"Tabs");
    GtkWidget *pair=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0);
    gtk_widget_set_halign(pair,GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(pair),glyph("tabs"),FALSE,FALSE,0);
    tab_count=gtk_label_new("0");style(tab_count,"kw-meta");
    gtk_box_pack_start(GTK_BOX(pair),tab_count,FALSE,FALSE,0);
    gtk_container_add(GTK_CONTAINER(tb),pair);
    gtk_box_pack_start(GTK_BOX(bar),tb,FALSE,FALSE,0);
    GtkWidget *mb=tool("menu","Menu","menu");gtk_box_pack_start(GTK_BOX(bar),mb,FALSE,FALSE,0);
    tabs_popover=gtk_popover_new(tb);style(tabs_popover,"kw-popover");gtk_popover_set_position(GTK_POPOVER(tabs_popover),GTK_POS_BOTTOM);
    menu_popover=gtk_popover_new(mb);style(menu_popover,"kw-popover");gtk_popover_set_position(GTK_POPOVER(menu_popover),GTK_POS_BOTTOM);
    g_signal_connect(tb,"clicked",G_CALLBACK(command),"tabs");
    gtk_box_pack_start(GTK_BOX(layout),bar,FALSE,FALSE,0);
    status=gtk_label_new("");style(status,"kw-status");gtk_label_set_xalign(GTK_LABEL(status),0);
    gtk_label_set_ellipsize(GTK_LABEL(status),PANGO_ELLIPSIZE_END);gtk_widget_set_no_show_all(status,TRUE);
    gtk_box_pack_start(GTK_BOX(layout),status,FALSE,FALSE,0);
    tabs=gtk_notebook_new();gtk_notebook_set_show_tabs(GTK_NOTEBOOK(tabs),FALSE);
    gtk_notebook_set_show_border(GTK_NOTEBOOK(tabs),FALSE);
    gtk_box_pack_start(GTK_BOX(layout),tabs,TRUE,TRUE,0);
    g_signal_connect(tabs,"switch-page",G_CALLBACK(switched),NULL);
    gtk_widget_show_all(win);
    g_object_add_weak_pointer(G_OBJECT(win),(gpointer *)&win);
}
