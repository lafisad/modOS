#ifndef MODSCRIPT_CONFIG_H
#define MODSCRIPT_CONFIG_H

#include <stddef.h>

typedef enum {
    PERM_SYSTEM,
    PERM_USER,
    PERM_HARDWARE
} PermissionLevel;

typedef enum {
    STATE_ENABLED,
    STATE_DISABLED
} ModuleState;

typedef struct ModuleEntry {
    char* name;
    char* desc;
    char* loc;
    char* author;
    PermissionLevel level;
    ModuleState state;
    struct ModuleEntry** children;
    size_t child_count;
} ModuleEntry;

typedef struct {
    char* config_type;
    ModuleEntry** entries;
    size_t entry_count;
} ModScriptConfig;

#endif // MODSCRIPT_CONFIG_H
