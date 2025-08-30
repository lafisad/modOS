#ifndef MODOS_MODULE_H
#define MODOS_MODULE_H

#include "types.h"

// Module types
typedef enum {
    MODULE_TYPE_INIT = 0,
    MODULE_TYPE_BOOTSTRAP,
    MODULE_TYPE_BOOT,
    MODULE_TYPE_STAGER,
    MODULE_TYPE_SHELL,
    MODULE_TYPE_CUSTOM
} module_type_t;

// Module states
typedef enum {
    MODULE_STATE_UNLOADED = 0,
    MODULE_STATE_LOADING,
    MODULE_STATE_LOADED,
    MODULE_STATE_RUNNING,
    MODULE_STATE_ERROR,
    MODULE_STATE_UNLOADING
} module_state_t;

// Module structure
typedef struct {
    char name[64];
    module_type_t type;
    module_state_t state;
    uint32_t version;
    void* data;
    size_t data_size;
    int (*init)(void*);
    int (*start)(void*);
    int (*stop)(void*);
    int (*cleanup)(void*);
} module_t;

// Module system functions
int module_system_init(void);
int module_load(const char* name, module_type_t type);
int module_unload(const char* name);
int module_start(const char* name);
int module_stop(const char* name);
module_t* module_get(const char* name);
int module_register(module_t* mod);
// Critical/lock management
int module_protect(const char* name);   // Mark as non-removable (crucial)
int module_lock(const char* name);      // Runtime lock (e.g., after init/bootstrap)
int module_is_locked(const char* name); // Query lock

#endif // MODOS_MODULE_H
