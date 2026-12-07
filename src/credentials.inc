/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Explicit, origin-bound credential storage in the OS Secret Service.
 * Never collect password fields or persist secrets in the browser profile. */
#ifdef KAARNE_SECRET
#include <libsecret/secret.h>
static __typeof__(&secret_password_store_sync) kw_secret_store;
static __typeof__(&secret_password_lookup_sync) kw_secret_lookup;
static __typeof__(&secret_password_clear_sync) kw_secret_clear;
static __typeof__(&secret_password_free) kw_secret_free;
static const SecretSchema login_schema={
    .name="io.github.blackf1re.KaarneWeb.Login",
    .flags=SECRET_SCHEMA_NONE,
    .attributes={{"origin",SECRET_SCHEMA_ATTRIBUTE_STRING},{"username",SECRET_SCHEMA_ATTRIBUTE_STRING},{NULL,0}}
};
static gboolean secret_load(void){
    static void *handle;
    if(handle)return TRUE;
    handle=dlopen("libsecret-1.so.0",RTLD_NOW|RTLD_LOCAL);
    if(!handle)return FALSE;
    kw_secret_store=(__typeof__(kw_secret_store))dlsym(handle,"secret_password_store_sync");
    kw_secret_lookup=(__typeof__(kw_secret_lookup))dlsym(handle,"secret_password_lookup_sync");
    kw_secret_clear=(__typeof__(kw_secret_clear))dlsym(handle,"secret_password_clear_sync");
    kw_secret_free=(__typeof__(kw_secret_free))dlsym(handle,"secret_password_free");
    if(kw_secret_store && kw_secret_lookup && kw_secret_clear && kw_secret_free)return TRUE;
    dlclose(handle);handle=NULL;return FALSE;
}
static char *verified_origin(Tab *t){
    if(!t || !t->view || t->private_tab || t->mixed_content || webkit_web_view_is_loading(t->view))return NULL;
    GTlsCertificate *cert=NULL;GTlsCertificateFlags errors=0;
    if(!webkit_web_view_get_tls_info(t->view,&cert,&errors) || errors)return NULL;
    const char *uri=webkit_web_view_get_uri(t->view);
    if(!uri)return NULL;
    GUri *u=g_uri_parse(uri,G_URI_FLAGS_NONE,NULL);if(!u)return NULL;
    const char *host=g_uri_get_host(u),*scheme=g_uri_get_scheme(u);int port=g_uri_get_port(u);
    char *origin=NULL;
    if(host && scheme && !g_ascii_strcasecmp(scheme,"https") && !g_uri_get_userinfo(u)){
        char *lower=g_ascii_strdown(host,-1);
        origin=g_uri_join(G_URI_FLAGS_NONE,"https",NULL,lower,port==443?-1:port,"",NULL,NULL);
        g_free(lower);
    }
    g_uri_unref(u);return origin;
}
static void fill_done(GObject *o,GAsyncResult *res,gpointer p){
    (void)p;GError *error=NULL;
    JSCValue *value=webkit_web_view_call_async_javascript_function_finish(WEBKIT_WEB_VIEW(o),res,&error);
    if(value){char *s=jsc_value_to_string(value);msg(s);g_free(s);g_object_unref(value);}
    else{msg("Login not filled.");g_clear_error(&error);}
}
static void show_passwords(void){
    Tab *t=active();char *origin=verified_origin(t);
    if(!origin){msg("Saved logins require a loaded, verified HTTPS page in a regular tab.");return;}
    if(!secret_load()){g_free(origin);msg("System Secret Service client unavailable.");return;}
    GtkWidget *page=g_object_ref(t->page);
    char *original=g_strdup(t->uri);
    GtkWidget *d=gtk_dialog_new_with_buttons("Saved login",GTK_WINDOW(win),GTK_DIALOG_MODAL,
        "Cancel",GTK_RESPONSE_CANCEL,"Store",1,"Fill",2,"Delete",3,NULL);
    GtkWidget *box=gtk_dialog_get_content_area(GTK_DIALOG(d));gtk_container_set_border_width(GTK_CONTAINER(box),24);
    gtk_box_set_spacing(GTK_BOX(box),8);
    GtkWidget *title=gtk_label_new(origin);gtk_label_set_line_wrap(GTK_LABEL(title),TRUE);
    gtk_box_pack_start(GTK_BOX(box),title,FALSE,FALSE,0);
    GtkWidget *user=gtk_entry_new(),*password=gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(user),"Username");
    gtk_entry_set_placeholder_text(GTK_ENTRY(password),"Password (Store only)");
    gtk_entry_set_visibility(GTK_ENTRY(password),FALSE);
    gtk_entry_set_input_purpose(GTK_ENTRY(password),GTK_INPUT_PURPOSE_PASSWORD);
    gtk_entry_set_max_length(GTK_ENTRY(user),512);gtk_entry_set_max_length(GTK_ENTRY(password),4096);
    gtk_widget_set_size_request(user,300,56);gtk_widget_set_size_request(password,300,56);
    gtk_box_pack_start(GTK_BOX(box),user,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(box),password,FALSE,FALSE,0);
    gtk_widget_show_all(d);int response=gtk_dialog_run(GTK_DIALOG(d));
    const char *name=gtk_entry_get_text(GTK_ENTRY(user));
    GError *error=NULL;
    if(response>=1 && response<=3 && *name){
        if(response==1){
            const char *secret=gtk_entry_get_text(GTK_ENTRY(password));
            if(*secret && kw_secret_store(&login_schema,SECRET_COLLECTION_DEFAULT,origin,secret,NULL,&error,"origin",origin,"username",name,NULL))
                msg("Login saved in system keyring.");
            else msg("Login not saved.");
        }else if(response==3){
            if(confirm("Delete this login from the system keyring?") &&
               kw_secret_clear(&login_schema,NULL,&error,"origin",origin,"username",name,NULL))
                msg("Login deleted.");
        }else{
            char *secret=kw_secret_lookup(&login_schema,NULL,&error,"origin",origin,"username",name,NULL);
            int index=gtk_notebook_page_num(GTK_NOTEBOOK(tabs),page);
            Tab *current=index>=0?tab_at(index):NULL;
            char *now=verified_origin(current);
            if(secret && current==active() && !g_strcmp0(now,origin) && !g_strcmp0(original,current->uri)){
                GVariantBuilder args;g_variant_builder_init(&args,G_VARIANT_TYPE_VARDICT);
                g_variant_builder_add(&args,"{sv}","expected",g_variant_new_string(origin));
                g_variant_builder_add(&args,"{sv}","login",g_variant_new_string(name));
                g_variant_builder_add(&args,"{sv}","secret",g_variant_new_string(secret));
                GVariant *values=g_variant_ref_sink(g_variant_builder_end(&args));
                /* Check the actual main-frame origin again inside the renderer.
                 * Never fill frames, cross-origin forms or ambiguous fields. */
                const char *script=
                    "if(location.origin!==expected||document.visibilityState!=='visible')return 'Origin changed';"
                    "const visible=e=>!e.disabled&&!e.readOnly&&e.getClientRects().length&&getComputedStyle(e).visibility==='visible';"
                    "const fields=[...document.querySelectorAll('input[type=password]')].filter(visible);"
                    "if(fields.length!==1)return 'No unambiguous login form';"
                    "const p=fields[0],f=p.form;if(!f||new URL(f.action||location.href,location.href).origin!==expected)return 'Form origin rejected';"
                    "const candidates=[...f.querySelectorAll('input[autocomplete=username],input[type=email],input[type=text]')].filter(visible);"
                    "if(candidates.length!==1)return 'No unambiguous username field';"
                    "const put=(el,v)=>{Object.getOwnPropertyDescriptor(HTMLInputElement.prototype,'value').set.call(el,v);el.dispatchEvent(new Event('input',{bubbles:true}));el.dispatchEvent(new Event('change',{bubbles:true}));};"
                    "put(candidates[0],login);put(p,secret);return 'Login filled; submit manually';";
                webkit_web_view_call_async_javascript_function(current->view,script,-1,values,"kaarne-credentials",NULL,NULL,fill_done,NULL);
                g_variant_unref(values);
            }else msg("Login not found or page changed.");
            g_free(now);if(secret)kw_secret_free(secret);
        }
    }
    if(error){msg(error->message);g_error_free(error);}
    gtk_entry_set_text(GTK_ENTRY(password),"");
    gtk_widget_destroy(d);g_object_unref(page);g_free(original);g_free(origin);
}
#else
static void show_passwords(void){msg("This build has no Secret Service support.");}
#endif
