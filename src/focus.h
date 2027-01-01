/* Optional RM panel focus export. A local SDL loader may hide Android symbols. */
#pragma once
typedef int (*FocusPanel)(const RmHostApi *, int, int);
static FocusPanel panel_focus(const RmHostApi *api){
#if defined(_WIN32)
    (void)api;
    return (FocusPanel)(void (*)(void))GetProcAddress(GetModuleHandleW(NULL),"rm_native_panel_focus_v1");
#elif defined(__ANDROID__)
    Dl_info info;
    void *h=NULL;
    if(dladdr((const void *)api->log,&info) && info.dli_fname)
        h=dlopen(info.dli_fname,RTLD_NOW|RTLD_NOLOAD);
    FocusPanel fn=(FocusPanel)dlsym(h?h:RTLD_DEFAULT,"rm_native_panel_focus_v1");
    if(h)dlclose(h);
    return fn;
#else
    (void)api;
    return NULL;
#endif
}
