// do@Redlive

#pragma once
#include <stdint.h>

#ifdef _WIN32
#define DODOE_PLUGIN_EXPORT __declspec(dllexport)
#else
#define DODOE_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum DodoePluginEvent {
    DODOE_START = 1, DODOE_UPDATE, DODOE_FIXED_UPDATE, DODOE_STOP
};

typedef struct DodoePluginHostV1 {
    uint32_t api_version;
    const char* id;
    const char* directory;
    const char* project_directory;
    int editor_module;
    void (*log)(const char* message);
} DodoePluginHostV1;

typedef struct DodoePluginToolV1 {
    const char* path;
    int (*invoke)(void* instance);
} DodoePluginToolV1;

typedef struct DodoePluginV1 {
    void* instance;
    void (*disable)(void* instance);
    void (*runtime_event)(void* instance, int event_id, float dt);
    uint32_t tool_count;
    const DodoePluginToolV1* tools;
} DodoePluginV1;

// UTF-8. Keep pointers valid until disable returns. No exceptions across the ABI.
typedef int (*DodoePluginEnableFn)(const DodoePluginHostV1*, DodoePluginV1*);
#ifndef DODOE_PLUGIN_HOST
DODOE_PLUGIN_EXPORT int DodoePluginEnableV1(const DodoePluginHostV1* host, DodoePluginV1* out);
#endif

#ifdef __cplusplus
}
#endif
