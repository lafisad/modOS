#include "module.h"
#include "types.h"

// Function prototypes for string functions
int strcmp(const char* s1, const char* s2);
void strncpy(char* dest, const char* src, size_t n);

// Simple module storage (in a real OS this would be more sophisticated)
#define MAX_MODULES 64
static module_t modules[MAX_MODULES];
static int module_count = 0;
static uint8_t module_locked[MAX_MODULES];
static uint8_t module_protected[MAX_MODULES];

// User override bit location (end of system memory)
#define USER_OVERRIDE_BIT_ADDR 0x7FFFF8

int module_system_init(void) {
    // Clear module array
    for (int i = 0; i < MAX_MODULES; i++) {
        modules[i].name[0] = '\0';
        modules[i].state = MODULE_STATE_UNLOADED;
        modules[i].data = NULL;
        modules[i].data_size = 0;
        modules[i].init = NULL;
        modules[i].start = NULL;
        modules[i].stop = NULL;
        modules[i].cleanup = NULL;
        module_locked[i] = 0;
        module_protected[i] = 0;
    }
    
    module_count = 0;
    return 0;
}

int module_load(const char* name, module_type_t type) {
    if (module_count >= MAX_MODULES) {
        return -1; // No space
    }
    
    // Check if module already exists
    for (int i = 0; i < module_count; i++) {
        if (strcmp(modules[i].name, name) == 0) {
            return -2; // Already exists
        }
    }
    
    // Create new module
    module_t* mod = &modules[module_count];
    strncpy(mod->name, name, 63);
    mod->name[63] = '\0';
    mod->type = type;
    mod->state = MODULE_STATE_LOADED;
    mod->version = 1;
    mod->data = NULL;
    mod->data_size = 0;
    
    // Set default function pointers (these would be loaded from actual module files)
    mod->init = NULL;
    mod->start = NULL;
    mod->stop = NULL;
    mod->cleanup = NULL;
    
    module_count++;
    return 0;
}

int module_register(module_t* mod_in) {
    if (!mod_in) {
        return -1;
    }
    if (module_count >= MAX_MODULES) {
        return -2;
    }
    // Reject duplicates by name
    for (int i = 0; i < module_count; i++) {
        if (strcmp(modules[i].name, mod_in->name) == 0) {
            return -3;
        }
    }
    // Copy-by-value into registry
    modules[module_count] = *mod_in;
    if (modules[module_count].state == MODULE_STATE_UNLOADED) {
        modules[module_count].state = MODULE_STATE_LOADED;
    }
    module_count++;
    return 0;
}

int module_unload(const char* name) {
    for (int i = 0; i < module_count; i++) {
        if (strcmp(modules[i].name, name) == 0) {
            if (module_protected[i] || module_locked[i]) {
                return -3; // Protected/locked
            }
            if (modules[i].state == MODULE_STATE_RUNNING) {
                if (modules[i].stop) {
                    modules[i].stop(modules[i].data);
                }
            }
            
            if (modules[i].cleanup) {
                modules[i].cleanup(modules[i].data);
            }
            
            // Remove module by shifting array
            for (int j = i; j < module_count - 1; j++) {
                modules[j] = modules[j + 1];
            }
            
            module_count--;
            return 0;
        }
    }
    
    return -1; // Not found
}

int module_start(const char* name) {
    for (int i = 0; i < module_count; i++) {
        if (strcmp(modules[i].name, name) == 0) {
            if (modules[i].state != MODULE_STATE_LOADED) {
                return -1; // Wrong state
            }
            
            if (modules[i].init) {
                if (modules[i].init(modules[i].data) != 0) {
                    modules[i].state = MODULE_STATE_ERROR;
                    return -2; // Init failed
                }
            }
            
            if (modules[i].start) {
                if (modules[i].start(modules[i].data) != 0) {
                    modules[i].state = MODULE_STATE_ERROR;
                    return -3; // Start failed
                }
            }
            
            modules[i].state = MODULE_STATE_RUNNING;
            return 0;
        }
    }
    
    return -1; // Not found
}

int module_stop(const char* name) {
    for (int i = 0; i < module_count; i++) {
        if (strcmp(modules[i].name, name) == 0) {
            if (modules[i].state != MODULE_STATE_RUNNING) {
                return -1; // Wrong state
            }
            
            if (modules[i].stop) {
                if (modules[i].stop(modules[i].data) != 0) {
                    return -2; // Stop failed
                }
            }
            
            modules[i].state = MODULE_STATE_LOADED;
            return 0;
        }
    }
    
    return -1; // Not found
}

module_t* module_get(const char* name) {
    for (int i = 0; i < module_count; i++) {
        if (strcmp(modules[i].name, name) == 0) {
            return &modules[i];
        }
    }
    
    return NULL;
}

// Check if user override is enabled
int user_override_enabled(void) {
    uint8_t* override_addr = (uint8_t*)USER_OVERRIDE_BIT_ADDR;
    return (*override_addr & 0x01) != 0;
}

// Protection/lock management
int module_protect(const char* name) {
    for (int i = 0; i < module_count; i++) {
        if (strcmp(modules[i].name, name) == 0) {
            module_protected[i] = 1;
            return 0;
        }
    }
    return -1;
}

int module_lock(const char* name) {
    for (int i = 0; i < module_count; i++) {
        if (strcmp(modules[i].name, name) == 0) {
            module_locked[i] = 1;
            return 0;
        }
    }
    return -1;
}

int module_is_locked(const char* name) {
    for (int i = 0; i < module_count; i++) {
        if (strcmp(modules[i].name, name) == 0) {
            return module_locked[i] || module_protected[i];
        }
    }
    return 0;
}

// Simple string functions (in a real OS these would be in libc)
int strcmp(const char* s1, const char* s2) {
    while (*s1 && *s2 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return *s1 - *s2;
}

void strncpy(char* dest, const char* src, size_t n) {
    size_t i;
    for (i = 0; i < n && src[i]; i++) {
        dest[i] = src[i];
    }
    for (; i < n; i++) {
        dest[i] = '\0';
    }
}
