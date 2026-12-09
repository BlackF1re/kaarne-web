#include <dlfcn.h>
/* Load WebKitGTK only when a site is opened. Keep the library resident once loaded. */
static __typeof__(&webkit_back_forward_list_get_current_item) kw_webkit_back_forward_list_get_current_item;
static __typeof__(&webkit_cookie_manager_set_persistent_storage) kw_webkit_cookie_manager_set_persistent_storage;
static __typeof__(&webkit_download_cancel) kw_webkit_download_cancel;
static __typeof__(&webkit_download_set_allow_overwrite) kw_webkit_download_set_allow_overwrite;
static __typeof__(&webkit_download_set_destination) kw_webkit_download_set_destination;
static __typeof__(&webkit_find_controller_search) kw_webkit_find_controller_search;
static __typeof__(&webkit_find_controller_search_finish) kw_webkit_find_controller_search_finish;
static __typeof__(&webkit_find_controller_search_next) kw_webkit_find_controller_search_next;
static __typeof__(&webkit_geolocation_permission_request_get_type) kw_webkit_geolocation_permission_request_get_type;
static __typeof__(&webkit_get_major_version) kw_webkit_get_major_version;
static __typeof__(&webkit_get_micro_version) kw_webkit_get_micro_version;
static __typeof__(&webkit_get_minor_version) kw_webkit_get_minor_version;
static __typeof__(&webkit_memory_pressure_settings_free) kw_webkit_memory_pressure_settings_free;
static __typeof__(&webkit_memory_pressure_settings_new) kw_webkit_memory_pressure_settings_new;
static __typeof__(&webkit_memory_pressure_settings_set_kill_threshold) kw_webkit_memory_pressure_settings_set_kill_threshold;
static __typeof__(&webkit_memory_pressure_settings_set_memory_limit) kw_webkit_memory_pressure_settings_set_memory_limit;
static __typeof__(&webkit_memory_pressure_settings_set_poll_interval) kw_webkit_memory_pressure_settings_set_poll_interval;
static __typeof__(&webkit_notification_permission_request_get_type) kw_webkit_notification_permission_request_get_type;
static __typeof__(&webkit_permission_request_allow) kw_webkit_permission_request_allow;
static __typeof__(&webkit_permission_request_deny) kw_webkit_permission_request_deny;
static __typeof__(&webkit_policy_decision_download) kw_webkit_policy_decision_download;
static __typeof__(&webkit_response_policy_decision_get_response) kw_webkit_response_policy_decision_get_response;
static __typeof__(&webkit_response_policy_decision_is_main_frame_main_resource) kw_webkit_response_policy_decision_is_main_frame_main_resource;
static __typeof__(&webkit_uri_response_get_mime_type) kw_webkit_uri_response_get_mime_type;
static __typeof__(&webkit_response_policy_decision_is_mime_type_supported) kw_webkit_response_policy_decision_is_mime_type_supported;
static __typeof__(&webkit_settings_get_user_agent) kw_webkit_settings_get_user_agent;
static __typeof__(&webkit_settings_new) kw_webkit_settings_new;
static __typeof__(&webkit_settings_set_auto_load_images) kw_webkit_settings_set_auto_load_images;
static __typeof__(&webkit_settings_set_enable_javascript) kw_webkit_settings_set_enable_javascript;
static __typeof__(&webkit_settings_set_enable_media) kw_webkit_settings_set_enable_media;
static __typeof__(&webkit_settings_set_enable_page_cache) kw_webkit_settings_set_enable_page_cache;
static __typeof__(&webkit_settings_set_enable_site_specific_quirks) kw_webkit_settings_set_enable_site_specific_quirks;
static __typeof__(&webkit_settings_set_enable_smooth_scrolling) kw_webkit_settings_set_enable_smooth_scrolling;
static __typeof__(&webkit_settings_set_enable_webaudio) kw_webkit_settings_set_enable_webaudio;
static __typeof__(&webkit_settings_set_enable_webgl) kw_webkit_settings_set_enable_webgl;
static __typeof__(&webkit_settings_set_enable_webrtc) kw_webkit_settings_set_enable_webrtc;
static __typeof__(&webkit_settings_set_hardware_acceleration_policy) kw_webkit_settings_set_hardware_acceleration_policy;
static __typeof__(&webkit_settings_set_javascript_can_open_windows_automatically) kw_webkit_settings_set_javascript_can_open_windows_automatically;
static __typeof__(&webkit_settings_set_media_playback_requires_user_gesture) kw_webkit_settings_set_media_playback_requires_user_gesture;
static __typeof__(&webkit_settings_set_user_agent) kw_webkit_settings_set_user_agent;
static __typeof__(&webkit_user_content_filter_store_load) kw_webkit_user_content_filter_store_load;
static __typeof__(&webkit_user_content_filter_store_load_finish) kw_webkit_user_content_filter_store_load_finish;
static __typeof__(&webkit_user_content_filter_store_new) kw_webkit_user_content_filter_store_new;
static __typeof__(&webkit_user_content_filter_store_save) kw_webkit_user_content_filter_store_save;
static __typeof__(&webkit_user_content_filter_store_save_finish) kw_webkit_user_content_filter_store_save_finish;
static __typeof__(&webkit_user_content_filter_unref) kw_webkit_user_content_filter_unref;
static __typeof__(&webkit_user_content_manager_add_filter) kw_webkit_user_content_manager_add_filter;
static __typeof__(&webkit_user_content_manager_add_style_sheet) kw_webkit_user_content_manager_add_style_sheet;
static __typeof__(&webkit_user_content_manager_new) kw_webkit_user_content_manager_new;
static __typeof__(&webkit_user_content_manager_remove_all_filters) kw_webkit_user_content_manager_remove_all_filters;
static __typeof__(&webkit_user_content_manager_remove_all_style_sheets) kw_webkit_user_content_manager_remove_all_style_sheets;
static __typeof__(&webkit_user_media_permission_request_get_type) kw_webkit_user_media_permission_request_get_type;
static __typeof__(&webkit_user_style_sheet_new) kw_webkit_user_style_sheet_new;
static __typeof__(&webkit_user_style_sheet_unref) kw_webkit_user_style_sheet_unref;
static __typeof__(&webkit_web_context_get_cookie_manager) kw_webkit_web_context_get_cookie_manager;
static __typeof__(&webkit_web_context_get_type) kw_webkit_web_context_get_type;
static __typeof__(&webkit_web_context_get_website_data_manager) kw_webkit_web_context_get_website_data_manager;
static __typeof__(&webkit_web_context_set_cache_model) kw_webkit_web_context_set_cache_model;
static __typeof__(&webkit_web_context_set_sandbox_enabled) kw_webkit_web_context_set_sandbox_enabled;
static __typeof__(&webkit_web_view_can_go_back) kw_webkit_web_view_can_go_back;
static __typeof__(&webkit_web_view_can_go_forward) kw_webkit_web_view_can_go_forward;
static __typeof__(&webkit_web_view_evaluate_javascript) kw_webkit_web_view_evaluate_javascript;
static __typeof__(&webkit_web_view_get_back_forward_list) kw_webkit_web_view_get_back_forward_list;
static __typeof__(&webkit_web_view_get_camera_capture_state) kw_webkit_web_view_get_camera_capture_state;
static __typeof__(&webkit_web_view_get_display_capture_state) kw_webkit_web_view_get_display_capture_state;
static __typeof__(&webkit_web_view_get_find_controller) kw_webkit_web_view_get_find_controller;
static __typeof__(&webkit_web_view_get_microphone_capture_state) kw_webkit_web_view_get_microphone_capture_state;
static __typeof__(&webkit_web_view_get_session_state) kw_webkit_web_view_get_session_state;
static __typeof__(&webkit_web_view_get_settings) kw_webkit_web_view_get_settings;
static __typeof__(&webkit_web_view_get_title) kw_webkit_web_view_get_title;
static __typeof__(&webkit_web_view_get_tls_info) kw_webkit_web_view_get_tls_info;
static __typeof__(&webkit_web_view_get_type) kw_webkit_web_view_get_type;
static __typeof__(&webkit_web_view_get_uri) kw_webkit_web_view_get_uri;
static __typeof__(&webkit_web_view_get_user_content_manager) kw_webkit_web_view_get_user_content_manager;
static __typeof__(&webkit_web_view_get_zoom_level) kw_webkit_web_view_get_zoom_level;
static __typeof__(&webkit_web_view_go_back) kw_webkit_web_view_go_back;
static __typeof__(&webkit_web_view_go_forward) kw_webkit_web_view_go_forward;
static __typeof__(&webkit_web_view_go_to_back_forward_list_item) kw_webkit_web_view_go_to_back_forward_list_item;
static __typeof__(&webkit_web_view_is_loading) kw_webkit_web_view_is_loading;
static __typeof__(&webkit_web_view_is_playing_audio) kw_webkit_web_view_is_playing_audio;
static __typeof__(&webkit_navigation_policy_decision_get_navigation_action) kw_webkit_navigation_policy_decision_get_navigation_action;
static __typeof__(&webkit_navigation_action_get_navigation_type) kw_webkit_navigation_action_get_navigation_type;
static __typeof__(&webkit_policy_decision_ignore) kw_webkit_policy_decision_ignore;
static __typeof__(&webkit_navigation_policy_decision_get_type) kw_webkit_navigation_policy_decision_get_type;
static __typeof__(&webkit_navigation_action_is_user_gesture) kw_webkit_navigation_action_is_user_gesture;
static __typeof__(&webkit_web_view_load_uri) kw_webkit_web_view_load_uri;
static __typeof__(&webkit_web_view_reload) kw_webkit_web_view_reload;
static __typeof__(&webkit_web_view_restore_session_state) kw_webkit_web_view_restore_session_state;
static __typeof__(&webkit_web_view_save_to_file) kw_webkit_web_view_save_to_file;
static __typeof__(&webkit_web_view_save_to_file_finish) kw_webkit_web_view_save_to_file_finish;
static __typeof__(&webkit_web_view_session_state_new) kw_webkit_web_view_session_state_new;
static __typeof__(&webkit_web_view_session_state_serialize) kw_webkit_web_view_session_state_serialize;
static __typeof__(&webkit_web_view_session_state_unref) kw_webkit_web_view_session_state_unref;
static __typeof__(&webkit_web_view_set_settings) kw_webkit_web_view_set_settings;
static __typeof__(&webkit_web_view_set_zoom_level) kw_webkit_web_view_set_zoom_level;
static __typeof__(&webkit_web_view_stop_loading) kw_webkit_web_view_stop_loading;
static __typeof__(&webkit_web_view_try_close) kw_webkit_web_view_try_close;
static __typeof__(&webkit_website_data_manager_clear) kw_webkit_website_data_manager_clear;
static __typeof__(&webkit_website_data_manager_clear_finish) kw_webkit_website_data_manager_clear_finish;
static __typeof__(&webkit_website_data_manager_new) kw_webkit_website_data_manager_new;
static __typeof__(&webkit_download_get_destination) kw_webkit_download_get_destination;
static __typeof__(&webkit_download_get_estimated_progress) kw_webkit_download_get_estimated_progress;
static __typeof__(&webkit_web_view_evaluate_javascript_finish) kw_webkit_web_view_evaluate_javascript_finish;
static __typeof__(&jsc_value_to_string) kw_jsc_value_to_string;
static __typeof__(&webkit_web_view_set_camera_capture_state) kw_webkit_web_view_set_camera_capture_state;
static __typeof__(&webkit_web_view_set_microphone_capture_state) kw_webkit_web_view_set_microphone_capture_state;
static __typeof__(&webkit_web_view_set_display_capture_state) kw_webkit_web_view_set_display_capture_state;
static __typeof__(&webkit_web_view_call_async_javascript_function) kw_webkit_web_view_call_async_javascript_function;
static __typeof__(&webkit_web_view_call_async_javascript_function_finish) kw_webkit_web_view_call_async_javascript_function_finish;
static __typeof__(&webkit_settings_get_all_features) kw_webkit_settings_get_all_features;
static __typeof__(&webkit_feature_list_get_length) kw_webkit_feature_list_get_length;
static __typeof__(&webkit_feature_list_get) kw_webkit_feature_list_get;
static __typeof__(&webkit_feature_get_identifier) kw_webkit_feature_get_identifier;
static __typeof__(&webkit_settings_set_feature_enabled) kw_webkit_settings_set_feature_enabled;
static __typeof__(&webkit_feature_list_unref) kw_webkit_feature_list_unref;
static __typeof__(&webkit_memory_pressure_settings_set_conservative_threshold) kw_webkit_memory_pressure_settings_set_conservative_threshold;
static __typeof__(&webkit_memory_pressure_settings_set_strict_threshold) kw_webkit_memory_pressure_settings_set_strict_threshold;
static __typeof__(&webkit_website_data_manager_set_memory_pressure_settings) kw_webkit_website_data_manager_set_memory_pressure_settings;
static gboolean engine_load(void){
    static void *handle;
    if(handle)return TRUE;
    handle=dlopen("libwebkit2gtk-4.1.so.0",RTLD_NOW|RTLD_LOCAL);
    if(!handle){g_printerr("WebKitGTK: %s\n",dlerror());return FALSE;}
    kw_webkit_back_forward_list_get_current_item=(__typeof__(kw_webkit_back_forward_list_get_current_item))dlsym(handle,"webkit_back_forward_list_get_current_item");
    if(!kw_webkit_back_forward_list_get_current_item){g_printerr("Missing WebKitGTK API: webkit_back_forward_list_get_current_item\n");goto fail;}
    kw_webkit_cookie_manager_set_persistent_storage=(__typeof__(kw_webkit_cookie_manager_set_persistent_storage))dlsym(handle,"webkit_cookie_manager_set_persistent_storage");
    if(!kw_webkit_cookie_manager_set_persistent_storage){g_printerr("Missing WebKitGTK API: webkit_cookie_manager_set_persistent_storage\n");goto fail;}
    kw_webkit_download_cancel=(__typeof__(kw_webkit_download_cancel))dlsym(handle,"webkit_download_cancel");
    if(!kw_webkit_download_cancel){g_printerr("Missing WebKitGTK API: webkit_download_cancel\n");goto fail;}
    kw_webkit_download_set_allow_overwrite=(__typeof__(kw_webkit_download_set_allow_overwrite))dlsym(handle,"webkit_download_set_allow_overwrite");
    if(!kw_webkit_download_set_allow_overwrite){g_printerr("Missing WebKitGTK API: webkit_download_set_allow_overwrite\n");goto fail;}
    kw_webkit_download_set_destination=(__typeof__(kw_webkit_download_set_destination))dlsym(handle,"webkit_download_set_destination");
    if(!kw_webkit_download_set_destination){g_printerr("Missing WebKitGTK API: webkit_download_set_destination\n");goto fail;}
    kw_webkit_find_controller_search=(__typeof__(kw_webkit_find_controller_search))dlsym(handle,"webkit_find_controller_search");
    if(!kw_webkit_find_controller_search){g_printerr("Missing WebKitGTK API: webkit_find_controller_search\n");goto fail;}
    kw_webkit_find_controller_search_finish=(__typeof__(kw_webkit_find_controller_search_finish))dlsym(handle,"webkit_find_controller_search_finish");
    if(!kw_webkit_find_controller_search_finish){g_printerr("Missing WebKitGTK API: webkit_find_controller_search_finish\n");goto fail;}
    kw_webkit_find_controller_search_next=(__typeof__(kw_webkit_find_controller_search_next))dlsym(handle,"webkit_find_controller_search_next");
    if(!kw_webkit_find_controller_search_next){g_printerr("Missing WebKitGTK API: webkit_find_controller_search_next\n");goto fail;}
    kw_webkit_geolocation_permission_request_get_type=(__typeof__(kw_webkit_geolocation_permission_request_get_type))dlsym(handle,"webkit_geolocation_permission_request_get_type");
    if(!kw_webkit_geolocation_permission_request_get_type){g_printerr("Missing WebKitGTK API: webkit_geolocation_permission_request_get_type\n");goto fail;}
    kw_webkit_get_major_version=(__typeof__(kw_webkit_get_major_version))dlsym(handle,"webkit_get_major_version");
    if(!kw_webkit_get_major_version){g_printerr("Missing WebKitGTK API: webkit_get_major_version\n");goto fail;}
    kw_webkit_get_micro_version=(__typeof__(kw_webkit_get_micro_version))dlsym(handle,"webkit_get_micro_version");
    if(!kw_webkit_get_micro_version){g_printerr("Missing WebKitGTK API: webkit_get_micro_version\n");goto fail;}
    kw_webkit_get_minor_version=(__typeof__(kw_webkit_get_minor_version))dlsym(handle,"webkit_get_minor_version");
    if(!kw_webkit_get_minor_version){g_printerr("Missing WebKitGTK API: webkit_get_minor_version\n");goto fail;}
    kw_webkit_memory_pressure_settings_free=(__typeof__(kw_webkit_memory_pressure_settings_free))dlsym(handle,"webkit_memory_pressure_settings_free");
    if(!kw_webkit_memory_pressure_settings_free){g_printerr("Missing WebKitGTK API: webkit_memory_pressure_settings_free\n");goto fail;}
    kw_webkit_memory_pressure_settings_new=(__typeof__(kw_webkit_memory_pressure_settings_new))dlsym(handle,"webkit_memory_pressure_settings_new");
    if(!kw_webkit_memory_pressure_settings_new){g_printerr("Missing WebKitGTK API: webkit_memory_pressure_settings_new\n");goto fail;}
    kw_webkit_memory_pressure_settings_set_kill_threshold=(__typeof__(kw_webkit_memory_pressure_settings_set_kill_threshold))dlsym(handle,"webkit_memory_pressure_settings_set_kill_threshold");
    if(!kw_webkit_memory_pressure_settings_set_kill_threshold){g_printerr("Missing WebKitGTK API: webkit_memory_pressure_settings_set_kill_threshold\n");goto fail;}
    kw_webkit_memory_pressure_settings_set_memory_limit=(__typeof__(kw_webkit_memory_pressure_settings_set_memory_limit))dlsym(handle,"webkit_memory_pressure_settings_set_memory_limit");
    if(!kw_webkit_memory_pressure_settings_set_memory_limit){g_printerr("Missing WebKitGTK API: webkit_memory_pressure_settings_set_memory_limit\n");goto fail;}
    kw_webkit_memory_pressure_settings_set_poll_interval=(__typeof__(kw_webkit_memory_pressure_settings_set_poll_interval))dlsym(handle,"webkit_memory_pressure_settings_set_poll_interval");
    if(!kw_webkit_memory_pressure_settings_set_poll_interval){g_printerr("Missing WebKitGTK API: webkit_memory_pressure_settings_set_poll_interval\n");goto fail;}
    kw_webkit_notification_permission_request_get_type=(__typeof__(kw_webkit_notification_permission_request_get_type))dlsym(handle,"webkit_notification_permission_request_get_type");
    if(!kw_webkit_notification_permission_request_get_type){g_printerr("Missing WebKitGTK API: webkit_notification_permission_request_get_type\n");goto fail;}
    kw_webkit_permission_request_allow=(__typeof__(kw_webkit_permission_request_allow))dlsym(handle,"webkit_permission_request_allow");
    if(!kw_webkit_permission_request_allow){g_printerr("Missing WebKitGTK API: webkit_permission_request_allow\n");goto fail;}
    kw_webkit_permission_request_deny=(__typeof__(kw_webkit_permission_request_deny))dlsym(handle,"webkit_permission_request_deny");
    if(!kw_webkit_permission_request_deny){g_printerr("Missing WebKitGTK API: webkit_permission_request_deny\n");goto fail;}
    kw_webkit_policy_decision_download=(__typeof__(kw_webkit_policy_decision_download))dlsym(handle,"webkit_policy_decision_download");
    if(!kw_webkit_policy_decision_download){g_printerr("Missing WebKitGTK API: webkit_policy_decision_download\n");goto fail;}
    kw_webkit_response_policy_decision_get_response=(__typeof__(kw_webkit_response_policy_decision_get_response))dlsym(handle,"webkit_response_policy_decision_get_response");
    if(!kw_webkit_response_policy_decision_get_response){g_printerr("Missing WebKitGTK API: webkit_response_policy_decision_get_response\n");goto fail;}
    kw_webkit_response_policy_decision_is_main_frame_main_resource=(__typeof__(kw_webkit_response_policy_decision_is_main_frame_main_resource))dlsym(handle,"webkit_response_policy_decision_is_main_frame_main_resource");
    if(!kw_webkit_response_policy_decision_is_main_frame_main_resource){g_printerr("Missing WebKitGTK API: webkit_response_policy_decision_is_main_frame_main_resource\n");goto fail;}
    kw_webkit_uri_response_get_mime_type=(__typeof__(kw_webkit_uri_response_get_mime_type))dlsym(handle,"webkit_uri_response_get_mime_type");
    if(!kw_webkit_uri_response_get_mime_type){g_printerr("Missing WebKitGTK API: webkit_uri_response_get_mime_type\n");goto fail;}
    kw_webkit_response_policy_decision_is_mime_type_supported=(__typeof__(kw_webkit_response_policy_decision_is_mime_type_supported))dlsym(handle,"webkit_response_policy_decision_is_mime_type_supported");
    if(!kw_webkit_response_policy_decision_is_mime_type_supported){g_printerr("Missing WebKitGTK API: webkit_response_policy_decision_is_mime_type_supported\n");goto fail;}
    kw_webkit_settings_get_user_agent=(__typeof__(kw_webkit_settings_get_user_agent))dlsym(handle,"webkit_settings_get_user_agent");
    if(!kw_webkit_settings_get_user_agent){g_printerr("Missing WebKitGTK API: webkit_settings_get_user_agent\n");goto fail;}
    kw_webkit_settings_new=(__typeof__(kw_webkit_settings_new))dlsym(handle,"webkit_settings_new");
    if(!kw_webkit_settings_new){g_printerr("Missing WebKitGTK API: webkit_settings_new\n");goto fail;}
    kw_webkit_settings_set_auto_load_images=(__typeof__(kw_webkit_settings_set_auto_load_images))dlsym(handle,"webkit_settings_set_auto_load_images");
    if(!kw_webkit_settings_set_auto_load_images){g_printerr("Missing WebKitGTK API: webkit_settings_set_auto_load_images\n");goto fail;}
    kw_webkit_settings_set_enable_javascript=(__typeof__(kw_webkit_settings_set_enable_javascript))dlsym(handle,"webkit_settings_set_enable_javascript");
    if(!kw_webkit_settings_set_enable_javascript){g_printerr("Missing WebKitGTK API: webkit_settings_set_enable_javascript\n");goto fail;}
    kw_webkit_settings_set_enable_media=(__typeof__(kw_webkit_settings_set_enable_media))dlsym(handle,"webkit_settings_set_enable_media");
    if(!kw_webkit_settings_set_enable_media){g_printerr("Missing WebKitGTK API: webkit_settings_set_enable_media\n");goto fail;}
    kw_webkit_settings_set_enable_page_cache=(__typeof__(kw_webkit_settings_set_enable_page_cache))dlsym(handle,"webkit_settings_set_enable_page_cache");
    if(!kw_webkit_settings_set_enable_page_cache){g_printerr("Missing WebKitGTK API: webkit_settings_set_enable_page_cache\n");goto fail;}
    kw_webkit_settings_set_enable_site_specific_quirks=(__typeof__(kw_webkit_settings_set_enable_site_specific_quirks))dlsym(handle,"webkit_settings_set_enable_site_specific_quirks");
    if(!kw_webkit_settings_set_enable_site_specific_quirks){g_printerr("Missing WebKitGTK API: webkit_settings_set_enable_site_specific_quirks\n");goto fail;}
    kw_webkit_settings_set_enable_smooth_scrolling=(__typeof__(kw_webkit_settings_set_enable_smooth_scrolling))dlsym(handle,"webkit_settings_set_enable_smooth_scrolling");
    if(!kw_webkit_settings_set_enable_smooth_scrolling){g_printerr("Missing WebKitGTK API: webkit_settings_set_enable_smooth_scrolling\n");goto fail;}
    kw_webkit_settings_set_enable_webaudio=(__typeof__(kw_webkit_settings_set_enable_webaudio))dlsym(handle,"webkit_settings_set_enable_webaudio");
    if(!kw_webkit_settings_set_enable_webaudio){g_printerr("Missing WebKitGTK API: webkit_settings_set_enable_webaudio\n");goto fail;}
    kw_webkit_settings_set_enable_webgl=(__typeof__(kw_webkit_settings_set_enable_webgl))dlsym(handle,"webkit_settings_set_enable_webgl");
    if(!kw_webkit_settings_set_enable_webgl){g_printerr("Missing WebKitGTK API: webkit_settings_set_enable_webgl\n");goto fail;}
    kw_webkit_settings_set_enable_webrtc=(__typeof__(kw_webkit_settings_set_enable_webrtc))dlsym(handle,"webkit_settings_set_enable_webrtc");
    if(!kw_webkit_settings_set_enable_webrtc){g_printerr("Missing WebKitGTK API: webkit_settings_set_enable_webrtc\n");goto fail;}
    kw_webkit_settings_set_hardware_acceleration_policy=(__typeof__(kw_webkit_settings_set_hardware_acceleration_policy))dlsym(handle,"webkit_settings_set_hardware_acceleration_policy");
    if(!kw_webkit_settings_set_hardware_acceleration_policy){g_printerr("Missing WebKitGTK API: webkit_settings_set_hardware_acceleration_policy\n");goto fail;}
    kw_webkit_settings_set_javascript_can_open_windows_automatically=(__typeof__(kw_webkit_settings_set_javascript_can_open_windows_automatically))dlsym(handle,"webkit_settings_set_javascript_can_open_windows_automatically");
    if(!kw_webkit_settings_set_javascript_can_open_windows_automatically){g_printerr("Missing WebKitGTK API: webkit_settings_set_javascript_can_open_windows_automatically\n");goto fail;}
    kw_webkit_settings_set_media_playback_requires_user_gesture=(__typeof__(kw_webkit_settings_set_media_playback_requires_user_gesture))dlsym(handle,"webkit_settings_set_media_playback_requires_user_gesture");
    if(!kw_webkit_settings_set_media_playback_requires_user_gesture){g_printerr("Missing WebKitGTK API: webkit_settings_set_media_playback_requires_user_gesture\n");goto fail;}
    kw_webkit_settings_set_user_agent=(__typeof__(kw_webkit_settings_set_user_agent))dlsym(handle,"webkit_settings_set_user_agent");
    if(!kw_webkit_settings_set_user_agent){g_printerr("Missing WebKitGTK API: webkit_settings_set_user_agent\n");goto fail;}
    kw_webkit_user_content_filter_store_load=(__typeof__(kw_webkit_user_content_filter_store_load))dlsym(handle,"webkit_user_content_filter_store_load");
    if(!kw_webkit_user_content_filter_store_load){g_printerr("Missing WebKitGTK API: webkit_user_content_filter_store_load\n");goto fail;}
    kw_webkit_user_content_filter_store_load_finish=(__typeof__(kw_webkit_user_content_filter_store_load_finish))dlsym(handle,"webkit_user_content_filter_store_load_finish");
    if(!kw_webkit_user_content_filter_store_load_finish){g_printerr("Missing WebKitGTK API: webkit_user_content_filter_store_load_finish\n");goto fail;}
    kw_webkit_user_content_filter_store_new=(__typeof__(kw_webkit_user_content_filter_store_new))dlsym(handle,"webkit_user_content_filter_store_new");
    if(!kw_webkit_user_content_filter_store_new){g_printerr("Missing WebKitGTK API: webkit_user_content_filter_store_new\n");goto fail;}
    kw_webkit_user_content_filter_store_save=(__typeof__(kw_webkit_user_content_filter_store_save))dlsym(handle,"webkit_user_content_filter_store_save");
    if(!kw_webkit_user_content_filter_store_save){g_printerr("Missing WebKitGTK API: webkit_user_content_filter_store_save\n");goto fail;}
    kw_webkit_user_content_filter_store_save_finish=(__typeof__(kw_webkit_user_content_filter_store_save_finish))dlsym(handle,"webkit_user_content_filter_store_save_finish");
    if(!kw_webkit_user_content_filter_store_save_finish){g_printerr("Missing WebKitGTK API: webkit_user_content_filter_store_save_finish\n");goto fail;}
    kw_webkit_user_content_filter_unref=(__typeof__(kw_webkit_user_content_filter_unref))dlsym(handle,"webkit_user_content_filter_unref");
    if(!kw_webkit_user_content_filter_unref){g_printerr("Missing WebKitGTK API: webkit_user_content_filter_unref\n");goto fail;}
    kw_webkit_user_content_manager_add_filter=(__typeof__(kw_webkit_user_content_manager_add_filter))dlsym(handle,"webkit_user_content_manager_add_filter");
    if(!kw_webkit_user_content_manager_add_filter){g_printerr("Missing WebKitGTK API: webkit_user_content_manager_add_filter\n");goto fail;}
    kw_webkit_user_content_manager_add_style_sheet=(__typeof__(kw_webkit_user_content_manager_add_style_sheet))dlsym(handle,"webkit_user_content_manager_add_style_sheet");
    if(!kw_webkit_user_content_manager_add_style_sheet){g_printerr("Missing WebKitGTK API: webkit_user_content_manager_add_style_sheet\n");goto fail;}
    kw_webkit_user_content_manager_new=(__typeof__(kw_webkit_user_content_manager_new))dlsym(handle,"webkit_user_content_manager_new");
    if(!kw_webkit_user_content_manager_new){g_printerr("Missing WebKitGTK API: webkit_user_content_manager_new\n");goto fail;}
    kw_webkit_user_content_manager_remove_all_filters=(__typeof__(kw_webkit_user_content_manager_remove_all_filters))dlsym(handle,"webkit_user_content_manager_remove_all_filters");
    if(!kw_webkit_user_content_manager_remove_all_filters){g_printerr("Missing WebKitGTK API: webkit_user_content_manager_remove_all_filters\n");goto fail;}
    kw_webkit_user_content_manager_remove_all_style_sheets=(__typeof__(kw_webkit_user_content_manager_remove_all_style_sheets))dlsym(handle,"webkit_user_content_manager_remove_all_style_sheets");
    if(!kw_webkit_user_content_manager_remove_all_style_sheets){g_printerr("Missing WebKitGTK API: webkit_user_content_manager_remove_all_style_sheets\n");goto fail;}
    kw_webkit_user_media_permission_request_get_type=(__typeof__(kw_webkit_user_media_permission_request_get_type))dlsym(handle,"webkit_user_media_permission_request_get_type");
    if(!kw_webkit_user_media_permission_request_get_type){g_printerr("Missing WebKitGTK API: webkit_user_media_permission_request_get_type\n");goto fail;}
    kw_webkit_user_style_sheet_new=(__typeof__(kw_webkit_user_style_sheet_new))dlsym(handle,"webkit_user_style_sheet_new");
    if(!kw_webkit_user_style_sheet_new){g_printerr("Missing WebKitGTK API: webkit_user_style_sheet_new\n");goto fail;}
    kw_webkit_user_style_sheet_unref=(__typeof__(kw_webkit_user_style_sheet_unref))dlsym(handle,"webkit_user_style_sheet_unref");
    if(!kw_webkit_user_style_sheet_unref){g_printerr("Missing WebKitGTK API: webkit_user_style_sheet_unref\n");goto fail;}
    kw_webkit_web_context_get_cookie_manager=(__typeof__(kw_webkit_web_context_get_cookie_manager))dlsym(handle,"webkit_web_context_get_cookie_manager");
    if(!kw_webkit_web_context_get_cookie_manager){g_printerr("Missing WebKitGTK API: webkit_web_context_get_cookie_manager\n");goto fail;}
    kw_webkit_web_context_get_type=(__typeof__(kw_webkit_web_context_get_type))dlsym(handle,"webkit_web_context_get_type");
    if(!kw_webkit_web_context_get_type){g_printerr("Missing WebKitGTK API: webkit_web_context_get_type\n");goto fail;}
    kw_webkit_web_context_get_website_data_manager=(__typeof__(kw_webkit_web_context_get_website_data_manager))dlsym(handle,"webkit_web_context_get_website_data_manager");
    if(!kw_webkit_web_context_get_website_data_manager){g_printerr("Missing WebKitGTK API: webkit_web_context_get_website_data_manager\n");goto fail;}
    kw_webkit_web_context_set_cache_model=(__typeof__(kw_webkit_web_context_set_cache_model))dlsym(handle,"webkit_web_context_set_cache_model");
    if(!kw_webkit_web_context_set_cache_model){g_printerr("Missing WebKitGTK API: webkit_web_context_set_cache_model\n");goto fail;}
    kw_webkit_web_context_set_sandbox_enabled=(__typeof__(kw_webkit_web_context_set_sandbox_enabled))dlsym(handle,"webkit_web_context_set_sandbox_enabled");
    if(!kw_webkit_web_context_set_sandbox_enabled){g_printerr("Missing WebKitGTK API: webkit_web_context_set_sandbox_enabled\n");goto fail;}
    kw_webkit_web_view_can_go_back=(__typeof__(kw_webkit_web_view_can_go_back))dlsym(handle,"webkit_web_view_can_go_back");
    if(!kw_webkit_web_view_can_go_back){g_printerr("Missing WebKitGTK API: webkit_web_view_can_go_back\n");goto fail;}
    kw_webkit_web_view_can_go_forward=(__typeof__(kw_webkit_web_view_can_go_forward))dlsym(handle,"webkit_web_view_can_go_forward");
    if(!kw_webkit_web_view_can_go_forward){g_printerr("Missing WebKitGTK API: webkit_web_view_can_go_forward\n");goto fail;}
    kw_webkit_web_view_evaluate_javascript=(__typeof__(kw_webkit_web_view_evaluate_javascript))dlsym(handle,"webkit_web_view_evaluate_javascript");
    if(!kw_webkit_web_view_evaluate_javascript){g_printerr("Missing WebKitGTK API: webkit_web_view_evaluate_javascript\n");goto fail;}
    kw_webkit_web_view_get_back_forward_list=(__typeof__(kw_webkit_web_view_get_back_forward_list))dlsym(handle,"webkit_web_view_get_back_forward_list");
    if(!kw_webkit_web_view_get_back_forward_list){g_printerr("Missing WebKitGTK API: webkit_web_view_get_back_forward_list\n");goto fail;}
    kw_webkit_web_view_get_camera_capture_state=(__typeof__(kw_webkit_web_view_get_camera_capture_state))dlsym(handle,"webkit_web_view_get_camera_capture_state");
    if(!kw_webkit_web_view_get_camera_capture_state){g_printerr("Missing WebKitGTK API: webkit_web_view_get_camera_capture_state\n");goto fail;}
    kw_webkit_web_view_get_display_capture_state=(__typeof__(kw_webkit_web_view_get_display_capture_state))dlsym(handle,"webkit_web_view_get_display_capture_state");
    if(!kw_webkit_web_view_get_display_capture_state){g_printerr("Missing WebKitGTK API: webkit_web_view_get_display_capture_state\n");goto fail;}
    kw_webkit_web_view_get_find_controller=(__typeof__(kw_webkit_web_view_get_find_controller))dlsym(handle,"webkit_web_view_get_find_controller");
    if(!kw_webkit_web_view_get_find_controller){g_printerr("Missing WebKitGTK API: webkit_web_view_get_find_controller\n");goto fail;}
    kw_webkit_web_view_get_microphone_capture_state=(__typeof__(kw_webkit_web_view_get_microphone_capture_state))dlsym(handle,"webkit_web_view_get_microphone_capture_state");
    if(!kw_webkit_web_view_get_microphone_capture_state){g_printerr("Missing WebKitGTK API: webkit_web_view_get_microphone_capture_state\n");goto fail;}
    kw_webkit_web_view_get_session_state=(__typeof__(kw_webkit_web_view_get_session_state))dlsym(handle,"webkit_web_view_get_session_state");
    if(!kw_webkit_web_view_get_session_state){g_printerr("Missing WebKitGTK API: webkit_web_view_get_session_state\n");goto fail;}
    kw_webkit_web_view_get_settings=(__typeof__(kw_webkit_web_view_get_settings))dlsym(handle,"webkit_web_view_get_settings");
    if(!kw_webkit_web_view_get_settings){g_printerr("Missing WebKitGTK API: webkit_web_view_get_settings\n");goto fail;}
    kw_webkit_web_view_get_title=(__typeof__(kw_webkit_web_view_get_title))dlsym(handle,"webkit_web_view_get_title");
    if(!kw_webkit_web_view_get_title){g_printerr("Missing WebKitGTK API: webkit_web_view_get_title\n");goto fail;}
    kw_webkit_web_view_get_tls_info=(__typeof__(kw_webkit_web_view_get_tls_info))dlsym(handle,"webkit_web_view_get_tls_info");
    if(!kw_webkit_web_view_get_tls_info){g_printerr("Missing WebKitGTK API: webkit_web_view_get_tls_info\n");goto fail;}
    kw_webkit_web_view_get_type=(__typeof__(kw_webkit_web_view_get_type))dlsym(handle,"webkit_web_view_get_type");
    if(!kw_webkit_web_view_get_type){g_printerr("Missing WebKitGTK API: webkit_web_view_get_type\n");goto fail;}
    kw_webkit_web_view_get_uri=(__typeof__(kw_webkit_web_view_get_uri))dlsym(handle,"webkit_web_view_get_uri");
    if(!kw_webkit_web_view_get_uri){g_printerr("Missing WebKitGTK API: webkit_web_view_get_uri\n");goto fail;}
    kw_webkit_web_view_get_user_content_manager=(__typeof__(kw_webkit_web_view_get_user_content_manager))dlsym(handle,"webkit_web_view_get_user_content_manager");
    if(!kw_webkit_web_view_get_user_content_manager){g_printerr("Missing WebKitGTK API: webkit_web_view_get_user_content_manager\n");goto fail;}
    kw_webkit_web_view_get_zoom_level=(__typeof__(kw_webkit_web_view_get_zoom_level))dlsym(handle,"webkit_web_view_get_zoom_level");
    if(!kw_webkit_web_view_get_zoom_level){g_printerr("Missing WebKitGTK API: webkit_web_view_get_zoom_level\n");goto fail;}
    kw_webkit_web_view_go_back=(__typeof__(kw_webkit_web_view_go_back))dlsym(handle,"webkit_web_view_go_back");
    if(!kw_webkit_web_view_go_back){g_printerr("Missing WebKitGTK API: webkit_web_view_go_back\n");goto fail;}
    kw_webkit_web_view_go_forward=(__typeof__(kw_webkit_web_view_go_forward))dlsym(handle,"webkit_web_view_go_forward");
    if(!kw_webkit_web_view_go_forward){g_printerr("Missing WebKitGTK API: webkit_web_view_go_forward\n");goto fail;}
    kw_webkit_web_view_go_to_back_forward_list_item=(__typeof__(kw_webkit_web_view_go_to_back_forward_list_item))dlsym(handle,"webkit_web_view_go_to_back_forward_list_item");
    if(!kw_webkit_web_view_go_to_back_forward_list_item){g_printerr("Missing WebKitGTK API: webkit_web_view_go_to_back_forward_list_item\n");goto fail;}
    kw_webkit_web_view_is_loading=(__typeof__(kw_webkit_web_view_is_loading))dlsym(handle,"webkit_web_view_is_loading");
    if(!kw_webkit_web_view_is_loading){g_printerr("Missing WebKitGTK API: webkit_web_view_is_loading\n");goto fail;}
    kw_webkit_web_view_is_playing_audio=(__typeof__(kw_webkit_web_view_is_playing_audio))dlsym(handle,"webkit_web_view_is_playing_audio");
    if(!kw_webkit_web_view_is_playing_audio){g_printerr("Missing WebKitGTK API: webkit_web_view_is_playing_audio\n");goto fail;}
    kw_webkit_navigation_policy_decision_get_navigation_action=(__typeof__(kw_webkit_navigation_policy_decision_get_navigation_action))dlsym(handle,"webkit_navigation_policy_decision_get_navigation_action");
    if(!kw_webkit_navigation_policy_decision_get_navigation_action){g_printerr("Missing WebKitGTK API: webkit_navigation_policy_decision_get_navigation_action\n");goto fail;}
    kw_webkit_navigation_action_get_navigation_type=(__typeof__(kw_webkit_navigation_action_get_navigation_type))dlsym(handle,"webkit_navigation_action_get_navigation_type");
    if(!kw_webkit_navigation_action_get_navigation_type){g_printerr("Missing WebKitGTK API: webkit_navigation_action_get_navigation_type\n");goto fail;}
    kw_webkit_policy_decision_ignore=(__typeof__(kw_webkit_policy_decision_ignore))dlsym(handle,"webkit_policy_decision_ignore");
    if(!kw_webkit_policy_decision_ignore){g_printerr("Missing WebKitGTK API: webkit_policy_decision_ignore\n");goto fail;}
    kw_webkit_navigation_policy_decision_get_type=(__typeof__(kw_webkit_navigation_policy_decision_get_type))dlsym(handle,"webkit_navigation_policy_decision_get_type");
    if(!kw_webkit_navigation_policy_decision_get_type){g_printerr("Missing WebKitGTK API: webkit_navigation_policy_decision_get_type\n");goto fail;}
    kw_webkit_navigation_action_is_user_gesture=(__typeof__(kw_webkit_navigation_action_is_user_gesture))dlsym(handle,"webkit_navigation_action_is_user_gesture");
    if(!kw_webkit_navigation_action_is_user_gesture){g_printerr("Missing WebKitGTK API: webkit_navigation_action_is_user_gesture\n");goto fail;}
    kw_webkit_web_view_load_uri=(__typeof__(kw_webkit_web_view_load_uri))dlsym(handle,"webkit_web_view_load_uri");
    if(!kw_webkit_web_view_load_uri){g_printerr("Missing WebKitGTK API: webkit_web_view_load_uri\n");goto fail;}
    kw_webkit_web_view_reload=(__typeof__(kw_webkit_web_view_reload))dlsym(handle,"webkit_web_view_reload");
    if(!kw_webkit_web_view_reload){g_printerr("Missing WebKitGTK API: webkit_web_view_reload\n");goto fail;}
    kw_webkit_web_view_restore_session_state=(__typeof__(kw_webkit_web_view_restore_session_state))dlsym(handle,"webkit_web_view_restore_session_state");
    if(!kw_webkit_web_view_restore_session_state){g_printerr("Missing WebKitGTK API: webkit_web_view_restore_session_state\n");goto fail;}
    kw_webkit_web_view_save_to_file=(__typeof__(kw_webkit_web_view_save_to_file))dlsym(handle,"webkit_web_view_save_to_file");
    if(!kw_webkit_web_view_save_to_file){g_printerr("Missing WebKitGTK API: webkit_web_view_save_to_file\n");goto fail;}
    kw_webkit_web_view_save_to_file_finish=(__typeof__(kw_webkit_web_view_save_to_file_finish))dlsym(handle,"webkit_web_view_save_to_file_finish");
    if(!kw_webkit_web_view_save_to_file_finish){g_printerr("Missing WebKitGTK API: webkit_web_view_save_to_file_finish\n");goto fail;}
    kw_webkit_web_view_session_state_new=(__typeof__(kw_webkit_web_view_session_state_new))dlsym(handle,"webkit_web_view_session_state_new");
    if(!kw_webkit_web_view_session_state_new){g_printerr("Missing WebKitGTK API: webkit_web_view_session_state_new\n");goto fail;}
    kw_webkit_web_view_session_state_serialize=(__typeof__(kw_webkit_web_view_session_state_serialize))dlsym(handle,"webkit_web_view_session_state_serialize");
    if(!kw_webkit_web_view_session_state_serialize){g_printerr("Missing WebKitGTK API: webkit_web_view_session_state_serialize\n");goto fail;}
    kw_webkit_web_view_session_state_unref=(__typeof__(kw_webkit_web_view_session_state_unref))dlsym(handle,"webkit_web_view_session_state_unref");
    if(!kw_webkit_web_view_session_state_unref){g_printerr("Missing WebKitGTK API: webkit_web_view_session_state_unref\n");goto fail;}
    kw_webkit_web_view_set_settings=(__typeof__(kw_webkit_web_view_set_settings))dlsym(handle,"webkit_web_view_set_settings");
    if(!kw_webkit_web_view_set_settings){g_printerr("Missing WebKitGTK API: webkit_web_view_set_settings\n");goto fail;}
    kw_webkit_web_view_set_zoom_level=(__typeof__(kw_webkit_web_view_set_zoom_level))dlsym(handle,"webkit_web_view_set_zoom_level");
    if(!kw_webkit_web_view_set_zoom_level){g_printerr("Missing WebKitGTK API: webkit_web_view_set_zoom_level\n");goto fail;}
    kw_webkit_web_view_stop_loading=(__typeof__(kw_webkit_web_view_stop_loading))dlsym(handle,"webkit_web_view_stop_loading");
    if(!kw_webkit_web_view_stop_loading){g_printerr("Missing WebKitGTK API: webkit_web_view_stop_loading\n");goto fail;}
    kw_webkit_web_view_try_close=(__typeof__(kw_webkit_web_view_try_close))dlsym(handle,"webkit_web_view_try_close");
    if(!kw_webkit_web_view_try_close){g_printerr("Missing WebKitGTK API: webkit_web_view_try_close\n");goto fail;}
    kw_webkit_website_data_manager_clear=(__typeof__(kw_webkit_website_data_manager_clear))dlsym(handle,"webkit_website_data_manager_clear");
    if(!kw_webkit_website_data_manager_clear){g_printerr("Missing WebKitGTK API: webkit_website_data_manager_clear\n");goto fail;}
    kw_webkit_website_data_manager_clear_finish=(__typeof__(kw_webkit_website_data_manager_clear_finish))dlsym(handle,"webkit_website_data_manager_clear_finish");
    if(!kw_webkit_website_data_manager_clear_finish){g_printerr("Missing WebKitGTK API: webkit_website_data_manager_clear_finish\n");goto fail;}
    kw_webkit_website_data_manager_new=(__typeof__(kw_webkit_website_data_manager_new))dlsym(handle,"webkit_website_data_manager_new");
    if(!kw_webkit_website_data_manager_new){g_printerr("Missing WebKitGTK API: webkit_website_data_manager_new\n");goto fail;}
    kw_webkit_download_get_destination=(__typeof__(kw_webkit_download_get_destination))dlsym(handle,"webkit_download_get_destination");
    if(!kw_webkit_download_get_destination){g_printerr("Missing WebKitGTK API: webkit_download_get_destination\n");goto fail;}
    kw_webkit_download_get_estimated_progress=(__typeof__(kw_webkit_download_get_estimated_progress))dlsym(handle,"webkit_download_get_estimated_progress");
    if(!kw_webkit_download_get_estimated_progress){g_printerr("Missing WebKitGTK API: webkit_download_get_estimated_progress\n");goto fail;}
    kw_webkit_web_view_evaluate_javascript_finish=(__typeof__(kw_webkit_web_view_evaluate_javascript_finish))dlsym(handle,"webkit_web_view_evaluate_javascript_finish");
    if(!kw_webkit_web_view_evaluate_javascript_finish){g_printerr("Missing WebKitGTK API: webkit_web_view_evaluate_javascript_finish\n");goto fail;}
    kw_jsc_value_to_string=(__typeof__(kw_jsc_value_to_string))dlsym(handle,"jsc_value_to_string");
    if(!kw_jsc_value_to_string){g_printerr("Missing WebKitGTK API: jsc_value_to_string\n");goto fail;}
    kw_webkit_web_view_set_camera_capture_state=(__typeof__(kw_webkit_web_view_set_camera_capture_state))dlsym(handle,"webkit_web_view_set_camera_capture_state");
    if(!kw_webkit_web_view_set_camera_capture_state){g_printerr("Missing WebKitGTK API: webkit_web_view_set_camera_capture_state\n");goto fail;}
    kw_webkit_web_view_set_microphone_capture_state=(__typeof__(kw_webkit_web_view_set_microphone_capture_state))dlsym(handle,"webkit_web_view_set_microphone_capture_state");
    if(!kw_webkit_web_view_set_microphone_capture_state){g_printerr("Missing WebKitGTK API: webkit_web_view_set_microphone_capture_state\n");goto fail;}
    kw_webkit_web_view_set_display_capture_state=(__typeof__(kw_webkit_web_view_set_display_capture_state))dlsym(handle,"webkit_web_view_set_display_capture_state");
    if(!kw_webkit_web_view_set_display_capture_state){g_printerr("Missing WebKitGTK API: webkit_web_view_set_display_capture_state\n");goto fail;}
    kw_webkit_web_view_call_async_javascript_function=(__typeof__(kw_webkit_web_view_call_async_javascript_function))dlsym(handle,"webkit_web_view_call_async_javascript_function");
    if(!kw_webkit_web_view_call_async_javascript_function){g_printerr("Missing WebKitGTK API: webkit_web_view_call_async_javascript_function\n");goto fail;}
    kw_webkit_web_view_call_async_javascript_function_finish=(__typeof__(kw_webkit_web_view_call_async_javascript_function_finish))dlsym(handle,"webkit_web_view_call_async_javascript_function_finish");
    if(!kw_webkit_web_view_call_async_javascript_function_finish){g_printerr("Missing WebKitGTK API: webkit_web_view_call_async_javascript_function_finish\n");goto fail;}
    kw_webkit_settings_get_all_features=(__typeof__(kw_webkit_settings_get_all_features))dlsym(handle,"webkit_settings_get_all_features");
    if(!kw_webkit_settings_get_all_features){g_printerr("Missing WebKitGTK API: webkit_settings_get_all_features\n");goto fail;}
    kw_webkit_feature_list_get_length=(__typeof__(kw_webkit_feature_list_get_length))dlsym(handle,"webkit_feature_list_get_length");
    if(!kw_webkit_feature_list_get_length){g_printerr("Missing WebKitGTK API: webkit_feature_list_get_length\n");goto fail;}
    kw_webkit_feature_list_get=(__typeof__(kw_webkit_feature_list_get))dlsym(handle,"webkit_feature_list_get");
    if(!kw_webkit_feature_list_get){g_printerr("Missing WebKitGTK API: webkit_feature_list_get\n");goto fail;}
    kw_webkit_feature_get_identifier=(__typeof__(kw_webkit_feature_get_identifier))dlsym(handle,"webkit_feature_get_identifier");
    if(!kw_webkit_feature_get_identifier){g_printerr("Missing WebKitGTK API: webkit_feature_get_identifier\n");goto fail;}
    kw_webkit_settings_set_feature_enabled=(__typeof__(kw_webkit_settings_set_feature_enabled))dlsym(handle,"webkit_settings_set_feature_enabled");
    if(!kw_webkit_settings_set_feature_enabled){g_printerr("Missing WebKitGTK API: webkit_settings_set_feature_enabled\n");goto fail;}
    kw_webkit_feature_list_unref=(__typeof__(kw_webkit_feature_list_unref))dlsym(handle,"webkit_feature_list_unref");
    if(!kw_webkit_feature_list_unref){g_printerr("Missing WebKitGTK API: webkit_feature_list_unref\n");goto fail;}
    kw_webkit_memory_pressure_settings_set_conservative_threshold=(__typeof__(kw_webkit_memory_pressure_settings_set_conservative_threshold))dlsym(handle,"webkit_memory_pressure_settings_set_conservative_threshold");
    if(!kw_webkit_memory_pressure_settings_set_conservative_threshold){g_printerr("Missing WebKitGTK API: webkit_memory_pressure_settings_set_conservative_threshold\n");goto fail;}
    kw_webkit_memory_pressure_settings_set_strict_threshold=(__typeof__(kw_webkit_memory_pressure_settings_set_strict_threshold))dlsym(handle,"webkit_memory_pressure_settings_set_strict_threshold");
    if(!kw_webkit_memory_pressure_settings_set_strict_threshold){g_printerr("Missing WebKitGTK API: webkit_memory_pressure_settings_set_strict_threshold\n");goto fail;}
    kw_webkit_website_data_manager_set_memory_pressure_settings=(__typeof__(kw_webkit_website_data_manager_set_memory_pressure_settings))dlsym(handle,"webkit_website_data_manager_set_memory_pressure_settings");
    if(!kw_webkit_website_data_manager_set_memory_pressure_settings){g_printerr("Missing WebKitGTK API: webkit_website_data_manager_set_memory_pressure_settings\n");goto fail;}
    return TRUE;
fail:
    dlclose(handle);handle=NULL;return FALSE;
}
#define webkit_back_forward_list_get_current_item kw_webkit_back_forward_list_get_current_item
#define webkit_cookie_manager_set_persistent_storage kw_webkit_cookie_manager_set_persistent_storage
#define webkit_download_cancel kw_webkit_download_cancel
#define webkit_download_set_allow_overwrite kw_webkit_download_set_allow_overwrite
#define webkit_download_set_destination kw_webkit_download_set_destination
#define webkit_find_controller_search kw_webkit_find_controller_search
#define webkit_find_controller_search_finish kw_webkit_find_controller_search_finish
#define webkit_find_controller_search_next kw_webkit_find_controller_search_next
#define webkit_geolocation_permission_request_get_type kw_webkit_geolocation_permission_request_get_type
#define webkit_get_major_version kw_webkit_get_major_version
#define webkit_get_micro_version kw_webkit_get_micro_version
#define webkit_get_minor_version kw_webkit_get_minor_version
#define webkit_memory_pressure_settings_free kw_webkit_memory_pressure_settings_free
#define webkit_memory_pressure_settings_new kw_webkit_memory_pressure_settings_new
#define webkit_memory_pressure_settings_set_kill_threshold kw_webkit_memory_pressure_settings_set_kill_threshold
#define webkit_memory_pressure_settings_set_memory_limit kw_webkit_memory_pressure_settings_set_memory_limit
#define webkit_memory_pressure_settings_set_poll_interval kw_webkit_memory_pressure_settings_set_poll_interval
#define webkit_notification_permission_request_get_type kw_webkit_notification_permission_request_get_type
#define webkit_permission_request_allow kw_webkit_permission_request_allow
#define webkit_permission_request_deny kw_webkit_permission_request_deny
#define webkit_policy_decision_download kw_webkit_policy_decision_download
#define webkit_response_policy_decision_get_response kw_webkit_response_policy_decision_get_response
#define webkit_response_policy_decision_is_main_frame_main_resource kw_webkit_response_policy_decision_is_main_frame_main_resource
#define webkit_uri_response_get_mime_type kw_webkit_uri_response_get_mime_type
#define webkit_response_policy_decision_is_mime_type_supported kw_webkit_response_policy_decision_is_mime_type_supported
#define webkit_settings_get_user_agent kw_webkit_settings_get_user_agent
#define webkit_settings_new kw_webkit_settings_new
#define webkit_settings_set_auto_load_images kw_webkit_settings_set_auto_load_images
#define webkit_settings_set_enable_javascript kw_webkit_settings_set_enable_javascript
#define webkit_settings_set_enable_media kw_webkit_settings_set_enable_media
#define webkit_settings_set_enable_page_cache kw_webkit_settings_set_enable_page_cache
#define webkit_settings_set_enable_site_specific_quirks kw_webkit_settings_set_enable_site_specific_quirks
#define webkit_settings_set_enable_smooth_scrolling kw_webkit_settings_set_enable_smooth_scrolling
#define webkit_settings_set_enable_webaudio kw_webkit_settings_set_enable_webaudio
#define webkit_settings_set_enable_webgl kw_webkit_settings_set_enable_webgl
#define webkit_settings_set_enable_webrtc kw_webkit_settings_set_enable_webrtc
#define webkit_settings_set_hardware_acceleration_policy kw_webkit_settings_set_hardware_acceleration_policy
#define webkit_settings_set_javascript_can_open_windows_automatically kw_webkit_settings_set_javascript_can_open_windows_automatically
#define webkit_settings_set_media_playback_requires_user_gesture kw_webkit_settings_set_media_playback_requires_user_gesture
#define webkit_settings_set_user_agent kw_webkit_settings_set_user_agent
#define webkit_user_content_filter_store_load kw_webkit_user_content_filter_store_load
#define webkit_user_content_filter_store_load_finish kw_webkit_user_content_filter_store_load_finish
#define webkit_user_content_filter_store_new kw_webkit_user_content_filter_store_new
#define webkit_user_content_filter_store_save kw_webkit_user_content_filter_store_save
#define webkit_user_content_filter_store_save_finish kw_webkit_user_content_filter_store_save_finish
#define webkit_user_content_filter_unref kw_webkit_user_content_filter_unref
#define webkit_user_content_manager_add_filter kw_webkit_user_content_manager_add_filter
#define webkit_user_content_manager_add_style_sheet kw_webkit_user_content_manager_add_style_sheet
#define webkit_user_content_manager_new kw_webkit_user_content_manager_new
#define webkit_user_content_manager_remove_all_filters kw_webkit_user_content_manager_remove_all_filters
#define webkit_user_content_manager_remove_all_style_sheets kw_webkit_user_content_manager_remove_all_style_sheets
#define webkit_user_media_permission_request_get_type kw_webkit_user_media_permission_request_get_type
#define webkit_user_style_sheet_new kw_webkit_user_style_sheet_new
#define webkit_user_style_sheet_unref kw_webkit_user_style_sheet_unref
#define webkit_web_context_get_cookie_manager kw_webkit_web_context_get_cookie_manager
#define webkit_web_context_get_type kw_webkit_web_context_get_type
#define webkit_web_context_get_website_data_manager kw_webkit_web_context_get_website_data_manager
#define webkit_web_context_set_cache_model kw_webkit_web_context_set_cache_model
#define webkit_web_context_set_sandbox_enabled kw_webkit_web_context_set_sandbox_enabled
#define webkit_web_view_can_go_back kw_webkit_web_view_can_go_back
#define webkit_web_view_can_go_forward kw_webkit_web_view_can_go_forward
#define webkit_web_view_evaluate_javascript kw_webkit_web_view_evaluate_javascript
#define webkit_web_view_get_back_forward_list kw_webkit_web_view_get_back_forward_list
#define webkit_web_view_get_camera_capture_state kw_webkit_web_view_get_camera_capture_state
#define webkit_web_view_get_display_capture_state kw_webkit_web_view_get_display_capture_state
#define webkit_web_view_get_find_controller kw_webkit_web_view_get_find_controller
#define webkit_web_view_get_microphone_capture_state kw_webkit_web_view_get_microphone_capture_state
#define webkit_web_view_get_session_state kw_webkit_web_view_get_session_state
#define webkit_web_view_get_settings kw_webkit_web_view_get_settings
#define webkit_web_view_get_title kw_webkit_web_view_get_title
#define webkit_web_view_get_tls_info kw_webkit_web_view_get_tls_info
#define webkit_web_view_get_type kw_webkit_web_view_get_type
#define webkit_web_view_get_uri kw_webkit_web_view_get_uri
#define webkit_web_view_get_user_content_manager kw_webkit_web_view_get_user_content_manager
#define webkit_web_view_get_zoom_level kw_webkit_web_view_get_zoom_level
#define webkit_web_view_go_back kw_webkit_web_view_go_back
#define webkit_web_view_go_forward kw_webkit_web_view_go_forward
#define webkit_web_view_go_to_back_forward_list_item kw_webkit_web_view_go_to_back_forward_list_item
#define webkit_web_view_is_loading kw_webkit_web_view_is_loading
#define webkit_web_view_is_playing_audio kw_webkit_web_view_is_playing_audio
#define webkit_navigation_policy_decision_get_navigation_action kw_webkit_navigation_policy_decision_get_navigation_action
#define webkit_navigation_action_get_navigation_type kw_webkit_navigation_action_get_navigation_type
#define webkit_policy_decision_ignore kw_webkit_policy_decision_ignore
#define webkit_navigation_policy_decision_get_type kw_webkit_navigation_policy_decision_get_type
#define webkit_navigation_action_is_user_gesture kw_webkit_navigation_action_is_user_gesture
#define webkit_web_view_load_uri kw_webkit_web_view_load_uri
#define webkit_web_view_reload kw_webkit_web_view_reload
#define webkit_web_view_restore_session_state kw_webkit_web_view_restore_session_state
#define webkit_web_view_save_to_file kw_webkit_web_view_save_to_file
#define webkit_web_view_save_to_file_finish kw_webkit_web_view_save_to_file_finish
#define webkit_web_view_session_state_new kw_webkit_web_view_session_state_new
#define webkit_web_view_session_state_serialize kw_webkit_web_view_session_state_serialize
#define webkit_web_view_session_state_unref kw_webkit_web_view_session_state_unref
#define webkit_web_view_set_settings kw_webkit_web_view_set_settings
#define webkit_web_view_set_zoom_level kw_webkit_web_view_set_zoom_level
#define webkit_web_view_stop_loading kw_webkit_web_view_stop_loading
#define webkit_web_view_try_close kw_webkit_web_view_try_close
#define webkit_website_data_manager_clear kw_webkit_website_data_manager_clear
#define webkit_website_data_manager_clear_finish kw_webkit_website_data_manager_clear_finish
#define webkit_website_data_manager_new kw_webkit_website_data_manager_new
#undef WEBKIT_WEB_VIEW
#define WEBKIT_WEB_VIEW(v) ((WebKitWebView *)(v))
#undef WEBKIT_USER_CONTENT_FILTER_STORE
#define WEBKIT_USER_CONTENT_FILTER_STORE(v) ((WebKitUserContentFilterStore *)(v))
#undef WEBKIT_WEBSITE_DATA_MANAGER
#define WEBKIT_WEBSITE_DATA_MANAGER(v) ((WebKitWebsiteDataManager *)(v))
#undef WEBKIT_RESPONSE_POLICY_DECISION
#define WEBKIT_RESPONSE_POLICY_DECISION(v) ((WebKitResponsePolicyDecision *)(v))
#undef WEBKIT_TYPE_WEB_VIEW
#define WEBKIT_TYPE_WEB_VIEW (webkit_web_view_get_type())
#undef WEBKIT_TYPE_WEB_CONTEXT
#define WEBKIT_TYPE_WEB_CONTEXT (webkit_web_context_get_type())
#undef WEBKIT_IS_GEOLOCATION_PERMISSION_REQUEST
#define WEBKIT_IS_GEOLOCATION_PERMISSION_REQUEST(v) (G_TYPE_CHECK_INSTANCE_TYPE((v),webkit_geolocation_permission_request_get_type()))
#undef WEBKIT_IS_USER_MEDIA_PERMISSION_REQUEST
#define WEBKIT_IS_USER_MEDIA_PERMISSION_REQUEST(v) (G_TYPE_CHECK_INSTANCE_TYPE((v),webkit_user_media_permission_request_get_type()))
#undef WEBKIT_IS_NOTIFICATION_PERMISSION_REQUEST
#define WEBKIT_IS_NOTIFICATION_PERMISSION_REQUEST(v) (G_TYPE_CHECK_INSTANCE_TYPE((v),webkit_notification_permission_request_get_type()))

#define webkit_download_get_destination kw_webkit_download_get_destination

#define webkit_download_get_estimated_progress kw_webkit_download_get_estimated_progress

#define webkit_web_view_evaluate_javascript_finish kw_webkit_web_view_evaluate_javascript_finish

#define jsc_value_to_string kw_jsc_value_to_string

#define webkit_web_view_set_camera_capture_state kw_webkit_web_view_set_camera_capture_state

#define webkit_web_view_set_microphone_capture_state kw_webkit_web_view_set_microphone_capture_state

#define webkit_web_view_set_display_capture_state kw_webkit_web_view_set_display_capture_state

#define webkit_web_view_call_async_javascript_function kw_webkit_web_view_call_async_javascript_function

#define webkit_web_view_call_async_javascript_function_finish kw_webkit_web_view_call_async_javascript_function_finish

#define webkit_settings_get_all_features kw_webkit_settings_get_all_features

#define webkit_feature_list_get_length kw_webkit_feature_list_get_length

#define webkit_feature_list_get kw_webkit_feature_list_get

#define webkit_feature_get_identifier kw_webkit_feature_get_identifier

#define webkit_settings_set_feature_enabled kw_webkit_settings_set_feature_enabled

#define webkit_feature_list_unref kw_webkit_feature_list_unref

#define webkit_memory_pressure_settings_set_conservative_threshold kw_webkit_memory_pressure_settings_set_conservative_threshold

#define webkit_memory_pressure_settings_set_strict_threshold kw_webkit_memory_pressure_settings_set_strict_threshold

#define webkit_website_data_manager_set_memory_pressure_settings kw_webkit_website_data_manager_set_memory_pressure_settings
