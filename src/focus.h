/* Optional exports belong to the host, never to another mod. The Android
 * SDL loader may give the runtime local symbol visibility. */
#pragma once
typedef int (*FocusPanel)(const RmHostApi *, int, int);
typedef void (*HostSymbol)(void);
static HostSymbol runtime_symbol(const RmHostApi *api,const char *name){
#if defined(_WIN32)
    (void)api;
    return (HostSymbol)GetProcAddress(GetModuleHandleW(NULL),name);
#elif defined(__ANDROID__)
    Dl_info info;
    void *h=NULL;
    if(dladdr((const void *)api->log,&info)&&info.dli_fname)
        h=dlopen(info.dli_fname,RTLD_NOW|RTLD_NOLOAD);
    HostSymbol fn=(HostSymbol)dlsym(h?h:RTLD_DEFAULT,name);
    if(h)dlclose(h);
    return fn;
#else
    (void)api;(void)name;
    return NULL;
#endif
}
static FocusPanel panel_focus(const RmHostApi *api){
    return (FocusPanel)runtime_symbol(api,"rm_native_panel_focus_v1");
}
static RmHudAddFn hud_export(const RmHostApi *api){
    return (RmHudAddFn)runtime_symbol(api,"rm_native_hud_add");
}
static void screen_font(const RmHostApi *api){
#if RM_NATIVE_API_VERSION >= 18
    RmNativeUiFontV1Fn get=(RmNativeUiFontV1Fn)runtime_symbol(api,"rm_native_ui_font_v1");
    const RmNativeUiFontV1 *font=get?get():NULL;
    int handle=0;
    if(font&&font->abi==1&&font->size>=sizeof *font&&font->use&&font->load_asset&&
       !font->load_asset(api,"assets/panels.otf",28.f,&handle)&&handle>0)font->use(api,handle);
#else
    (void)api;
#endif
}
