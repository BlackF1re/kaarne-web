/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Experimental software WPEPlatform presentation on GTK3/X11.
 * One copied Cairo surface, no EGL display and no GPU buffer import.
 * Single view for the engine probe; not a production widget. */
#include <gtk/gtk.h>
#include <wpe/wpe-platform.h>

typedef struct { WPEView parent; cairo_surface_t *surface; GtkWidget *area; guint ack; WPEBuffer *pending; } KwView;
typedef struct { WPEViewClass parent; } KwViewClass;
typedef struct { WPEToplevel parent; } KwTop;
typedef struct { WPEToplevelClass parent; } KwTopClass;
typedef struct { WPEDisplay parent; } KwDisplay;
typedef struct { WPEDisplayClass parent; } KwDisplayClass;
G_DEFINE_TYPE(KwView,kw_view,WPE_TYPE_VIEW)
G_DEFINE_TYPE(KwTop,kw_top,WPE_TYPE_TOPLEVEL)
G_DEFINE_TYPE(KwDisplay,kw_display,WPE_TYPE_DISPLAY)

static gboolean kw_ack(gpointer data){
    KwView *v=data;v->ack=0;
    WPEBuffer *b=g_steal_pointer(&v->pending);
    if(b){
        wpe_view_buffer_rendered(WPE_VIEW(v),b);
        wpe_view_buffer_released(WPE_VIEW(v),b);
        g_object_unref(b);
    }
    return G_SOURCE_REMOVE;
}
static gboolean kw_render(WPEView *view,WPEBuffer *buffer,const WPERectangle *damage,guint n,GError **error){
    (void)damage;(void)n;
    KwView *v=(KwView*)view;
    if(!WPE_IS_BUFFER_SHM(buffer) || v->pending){
        g_set_error_literal(error,WPE_VIEW_ERROR,WPE_VIEW_ERROR_RENDER_FAILED,"Expected one SHM buffer at a time");
        return FALSE;
    }
    WPEBufferSHM *shm=WPE_BUFFER_SHM(buffer);
    int width=wpe_buffer_get_width(buffer),height=wpe_buffer_get_height(buffer);
    guint stride=wpe_buffer_shm_get_stride(shm);
    GBytes *bytes=wpe_buffer_shm_get_data(shm);
    gsize size=0;const unsigned char *src=bytes?g_bytes_get_data(bytes,&size):NULL;
    if(wpe_buffer_shm_get_format(shm)!=WPE_PIXEL_FORMAT_ARGB8888 ||
       !src || width<=0 || height<=0 || width>4096 || height>4096 ||
       stride<(guint)width*4 || (gsize)height>size/stride){
        g_set_error_literal(error,WPE_VIEW_ERROR,WPE_VIEW_ERROR_RENDER_FAILED,"Invalid SHM frame");return FALSE;
    }
    gboolean new_surface=!v->surface || cairo_image_surface_get_width(v->surface)!=width || cairo_image_surface_get_height(v->surface)!=height;
    if(new_surface){
        if(v->surface)cairo_surface_destroy(v->surface);
        v->surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,width,height);
    }
    if(cairo_surface_status(v->surface)!=CAIRO_STATUS_SUCCESS){
        g_set_error_literal(error,WPE_VIEW_ERROR,WPE_VIEW_ERROR_RENDER_FAILED,"Unable to allocate presentation buffer");return FALSE;
    }
    cairo_surface_flush(v->surface);
    unsigned char *dst=cairo_image_surface_get_data(v->surface);
    int dst_stride=cairo_image_surface_get_stride(v->surface);
    /* Compare complete rows, not just producer damage, for correctness when
       producer buffers rotate. Coalesce changed rows into one dirty band. */
    int first=height,last=-1;
    for(int y=0;y<height;y++){
        unsigned char *to=dst+(gsize)y*dst_stride;
        const unsigned char *from=src+(gsize)y*stride;
        if(!new_surface && !memcmp(to,from,(gsize)width*4))continue;
        memcpy(to,from,(gsize)width*4);
        if(first==height)first=y;
        last=y;
    }
    if(last>=first){
        cairo_surface_mark_dirty_rectangle(v->surface,0,first,width,last-first+1);
        if(v->area)gtk_widget_queue_draw_area(v->area,0,first,width,last-first+1);
    }else if(!frames && v->area)gtk_widget_queue_draw(v->area);
    /* Source bytes are no longer needed. Acknowledge asynchronously after
       returning from the render vfunc, rather than reentering the engine. */
    v->pending=g_object_ref(buffer);
    v->ack=g_idle_add_full(G_PRIORITY_DEFAULT_IDLE,kw_ack,g_object_ref(v),g_object_unref);
    return TRUE;
}
static void kw_view_dispose(GObject *object){
    KwView *v=(KwView*)object;
    if(v->ack){g_source_remove(v->ack);v->ack=0;}
    if(v->pending){wpe_view_buffer_released(WPE_VIEW(v),v->pending);g_clear_object(&v->pending);}
    if(v->surface){cairo_surface_destroy(v->surface);v->surface=NULL;}
    if(v->area){g_object_remove_weak_pointer(G_OBJECT(v->area),(gpointer*)&v->area);v->area=NULL;}
    G_OBJECT_CLASS(kw_view_parent_class)->dispose(object);
}
static void kw_view_class_init(KwViewClass *klass){
    G_OBJECT_CLASS(klass)->dispose=kw_view_dispose;
    WPE_VIEW_CLASS(klass)->render_buffer=kw_render;
}
static void kw_view_init(KwView *v){(void)v;}
static gboolean resize_view(WPEToplevel *t,WPEView *v,gpointer p){
    (void)p;int w,h;wpe_toplevel_get_size(t,&w,&h);wpe_view_resized(v,w,h);return FALSE;
}
static gboolean kw_resize(WPEToplevel *t,int w,int h){
    wpe_toplevel_resized(t,w,h);wpe_toplevel_foreach_view(t,resize_view,NULL);return TRUE;
}
static void kw_top_class_init(KwTopClass *klass){WPE_TOPLEVEL_CLASS(klass)->resize=kw_resize;}
static void kw_top_init(KwTop *t){(void)t;}
static gboolean kw_connect(WPEDisplay *d,GError **e){(void)d;(void)e;return TRUE;}
static WPEView *kw_create_view(WPEDisplay *d){return WPE_VIEW(g_object_new(kw_view_get_type(),"display",d,NULL));}
static WPEToplevel *kw_create_top(WPEDisplay *d,guint max){
    (void)max;
    WPEToplevel *t=WPE_TOPLEVEL(g_object_new(kw_top_get_type(),"display",d,NULL));
    wpe_toplevel_state_changed(t,WPE_TOPLEVEL_STATE_ACTIVE);return t;
}
static void kw_display_class_init(KwDisplayClass *klass){
    WPEDisplayClass *d=WPE_DISPLAY_CLASS(klass);
    d->connect=kw_connect;d->create_view=kw_create_view;d->create_toplevel=kw_create_top;
    /* No get_egl_display, DRM device or DMA-BUF capability. */
}
static void kw_display_init(KwDisplay *d){(void)d;}
static gboolean kw_paint(GtkWidget *widget,cairo_t *cr,gpointer data){
    (void)widget;KwView *v=data;
    cairo_set_source_rgb(cr,1,1,1);cairo_paint(cr);
    if(v->surface){
        cairo_set_source_surface(cr,v->surface,0,0);cairo_paint(cr);
        frames++;
    }
    return FALSE;
}
static void kw_allocate(GtkWidget *w,GtkAllocation *a,gpointer p){
    (void)w;WPEView *v=p;WPEToplevel *t=wpe_view_get_toplevel(v);
    if(t && a->width>0 && a->height>0)wpe_toplevel_resize(t,a->width,a->height);
}
static void kw_map(GtkWidget *w,gpointer p){(void)w;wpe_view_set_visible(p,TRUE);wpe_view_map(p);}
static void kw_unmap(GtkWidget *w,gpointer p){(void)w;wpe_view_unmap(p);wpe_view_set_visible(p,FALSE);}
static WPEModifiers kw_mod(guint state){
    guint out=0;
    if(state&GDK_CONTROL_MASK)out|=WPE_MODIFIER_KEYBOARD_CONTROL;
    if(state&GDK_SHIFT_MASK)out|=WPE_MODIFIER_KEYBOARD_SHIFT;
    if(state&GDK_MOD1_MASK)out|=WPE_MODIFIER_KEYBOARD_ALT;
    if(state&GDK_SUPER_MASK)out|=WPE_MODIFIER_KEYBOARD_META;
    if(state&GDK_LOCK_MASK)out|=WPE_MODIFIER_KEYBOARD_CAPS_LOCK;
    if(state&GDK_BUTTON1_MASK)out|=WPE_MODIFIER_POINTER_BUTTON1;
    if(state&GDK_BUTTON2_MASK)out|=WPE_MODIFIER_POINTER_BUTTON2;
    if(state&GDK_BUTTON3_MASK)out|=WPE_MODIFIER_POINTER_BUTTON3;
    return (WPEModifiers)out;
}
static gboolean kw_focus(GtkWidget *w,GdkEventFocus *e,gpointer p){
    (void)w;if(e->in)wpe_view_focus_in(p);else wpe_view_focus_out(p);return FALSE;
}
static gboolean kw_input(GtkWidget *w,GdkEvent *e,gpointer p){
    WPEView *v=p;WPEEvent *event=NULL;
    switch(e->type){
    case GDK_BUTTON_PRESS:case GDK_BUTTON_RELEASE:{
        GdkEventButton *b=&e->button;gboolean down=e->type==GDK_BUTTON_PRESS;
        if(down)gtk_widget_grab_focus(w);
        guint count=down?wpe_view_compute_press_count(v,b->x,b->y,b->button,b->time):1;
        event=wpe_event_pointer_button_new(down?WPE_EVENT_POINTER_DOWN:WPE_EVENT_POINTER_UP,v,WPE_INPUT_SOURCE_MOUSE,b->time,kw_mod(b->state),b->button,b->x,b->y,count);break;
    }
    case GDK_MOTION_NOTIFY:{
        GdkEventMotion *m=&e->motion;
        event=wpe_event_pointer_move_new(WPE_EVENT_POINTER_MOVE,v,WPE_INPUT_SOURCE_MOUSE,m->time,kw_mod(m->state),m->x,m->y,0,0);break;
    }
    case GDK_SCROLL:{
        GdkEventScroll *s=&e->scroll;double dx=0,dy=0;
        gboolean smooth=gdk_event_get_scroll_deltas(e,&dx,&dy);
        if(!smooth){if(s->direction==GDK_SCROLL_UP)dy=-1;else if(s->direction==GDK_SCROLL_DOWN)dy=1;else if(s->direction==GDK_SCROLL_LEFT)dx=-1;else if(s->direction==GDK_SCROLL_RIGHT)dx=1;}
        event=wpe_event_scroll_new(v,WPE_INPUT_SOURCE_MOUSE,s->time,kw_mod(s->state),dx*40,dy*40,smooth,FALSE,s->x,s->y);break;
    }
    case GDK_KEY_PRESS:case GDK_KEY_RELEASE:{
        GdkEventKey *k=&e->key;
        event=wpe_event_keyboard_new(e->type==GDK_KEY_PRESS?WPE_EVENT_KEYBOARD_KEY_DOWN:WPE_EVENT_KEYBOARD_KEY_UP,v,WPE_INPUT_SOURCE_KEYBOARD,k->time,kw_mod(k->state),k->hardware_keycode,k->keyval);break;
    }
    default:break;
    }
    if(event){wpe_view_event(v,event);wpe_event_unref(event);return TRUE;}
    return FALSE;
}
static GtkWidget *kw_attach(WPEView *view){
    KwView *v=(KwView*)view;
    GtkWidget *area=gtk_drawing_area_new();v->area=area;
    g_object_add_weak_pointer(G_OBJECT(area),(gpointer*)&v->area);
    gtk_widget_set_can_focus(area,TRUE);
    gtk_widget_add_events(area,GDK_BUTTON_PRESS_MASK|GDK_BUTTON_RELEASE_MASK|GDK_POINTER_MOTION_MASK|GDK_SCROLL_MASK|GDK_SMOOTH_SCROLL_MASK|GDK_KEY_PRESS_MASK|GDK_KEY_RELEASE_MASK|GDK_FOCUS_CHANGE_MASK);
    g_signal_connect(area,"draw",G_CALLBACK(kw_paint),v);
    g_signal_connect(area,"size-allocate",G_CALLBACK(kw_allocate),v);
    g_signal_connect(area,"map",G_CALLBACK(kw_map),v);
    g_signal_connect(area,"unmap",G_CALLBACK(kw_unmap),v);
    g_signal_connect(area,"event",G_CALLBACK(kw_input),v);
    g_signal_connect(area,"focus-in-event",G_CALLBACK(kw_focus),v);
    g_signal_connect(area,"focus-out-event",G_CALLBACK(kw_focus),v);
    return area;
}
