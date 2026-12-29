#define _GNU_SOURCE
#include <string.h>
#include <stdio.h>
#include <dlfcn.h>

static void *(*real_dlsym)(void*, const char*) = NULL;
typedef int (*hluna_fn)(const char* uri, const char* payload, void* context);
static hluna_fn real_hluna = NULL;

static int fake_HLunaServiceCall(const char* uri, const char* payload, void* context) {
    if (uri && strstr(uri, "registerScreenSaverRequest")) {
        return 0;
    }
    if (real_hluna) return real_hluna(uri, payload, context);
    return 0;
}

void *dlsym(void *handle, const char *symbol) {
    if (!real_dlsym) real_dlsym = dlvsym(RTLD_NEXT, "dlsym", "GLIBC_2.4");
    void *res = real_dlsym(handle, symbol);
    if (symbol && strcmp(symbol, "HLunaServiceCall") == 0) {
        real_hluna = (hluna_fn)res;
        return (void*)fake_HLunaServiceCall;
    }
    return res;
}
