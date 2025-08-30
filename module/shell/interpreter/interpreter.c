#include "../../../kernel/module.h"
#include "../../../kernel/types.h"

// intermoddata
static struct {
    bool interpreter_active;
    char current_command[256];
    uint32_t commands_interpreted;
} interpreter_data = {false, "", 0};

// das ist die init funktion die nicht funktioniert 
// drück ab. DRÜCK AB. JETZT. DU KLEINER HURENSOHN.
static int interpreter_init(void* data) {
    interpreter_data.interpreter_active = false; // ich hab keine ahnung warum das nicht geht
    interpreter_data.commands_interpreted = 0;
    return 0;
}

static int interpreter_start(void* data) {
    // Start interpreter
    interpreter_data.interpreter_active = true;
    
    // TODO: init cmdexecengine
    // TODO: built-in cmd loader type shit
    // TODO: command routing, ich hasse diese VERFICKTE HURENSOHNPROGRAMMIERSPRACHE
    
    return 0;
}

static int interpreter_stop(void* data) {
    // HEY, STOPP! DAS DÜRFEN SIE NICHT!
    interpreter_data.interpreter_active = false;
    return 0;
}

static int interpreter_cleanup(void* data) {
   // schön säubern hier geil
    return 0;
}

// was hab ich hier für eine scheiße hingepresst digga
module_t interpreter_module = {
    .name = "interpreter",
    .type = MODULE_TYPE_CUSTOM,
    .state = MODULE_STATE_UNLOADED,
    .version = 1,
    .data = &interpreter_data,
    .data_size = sizeof(interpreter_data),
    .init = interpreter_init,
    .start = interpreter_start,
    .stop = interpreter_stop,
    .cleanup = interpreter_cleanup
};
