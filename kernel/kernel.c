#include "module.h"
#include "types.h"

// Forward declarations for module exports we will register
extern module_t shell_module;
extern module_t parser_module;
extern module_t interpreter_module;
extern module_t boot_module;
extern module_t bootstrap_module;
extern module_t init_module;
extern module_t stager_module;

// Forward declarations
static inline uint8_t inb(uint16_t port);
static inline void outb(uint16_t port, uint8_t val);
static char get_key(void);
static void handle_keyboard(void);
static void execute_command(void);
static void print_prompt(void);
static int strcmp(const char* s1, const char* s2);
static void memset(void* dest, int val, size_t n);
static void show_modulectl(void);
static void load_core_modules(void);
static void log_message(const char* msg, uint8_t color);
static void clear_log_pane(void);

// VGA constants
#define VGA_BUFFER 0xB8000
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define LEFT_PANE_WIDTH 40
#define RIGHT_PANE_WIDTH 40
#define LOG_START_X 41

// Colors
#define COLOR_BLACK 0x00
#define COLOR_BLUE 0x01
#define COLOR_GREEN 0x02
#define COLOR_CYAN 0x03
#define COLOR_RED 0x04
#define COLOR_MAGENTA 0x05
#define COLOR_YELLOW 0x06
#define COLOR_WHITE 0x07
#define COLOR_BRIGHT 0x08

#define COLOR_INFO (COLOR_GREEN | COLOR_BRIGHT)
#define COLOR_WARN (COLOR_YELLOW | COLOR_BRIGHT)
#define COLOR_ERROR (COLOR_RED | COLOR_BRIGHT)

// Keyboard ports
#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64

// Shell variables
static char command_buffer[256];
static int command_pos = 0;
static char prompt[] = "[kernel]# ";

// VGA buffer and cursor positions
static uint16_t* vga_buffer = (uint16_t*)VGA_BUFFER;
static int left_x = 0;
static int left_y = 0;
static int log_y = 0;

// VGA functions
void vga_clear() {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga_buffer[i] = (uint16_t)' ' | (uint16_t)(COLOR_WHITE << 8);
    }
    left_x = 0;
    left_y = 0;
    log_y = 0;
}

void vga_putchar(char c) {
    if (c == '\n') {
        left_x = 0;
        left_y++;
        if (left_y >= VGA_HEIGHT) {
            left_y = 0;
        }
        return;
    }
    
    if (c == '\b') {
        if (left_x > 0) {
            left_x--;
            vga_buffer[left_y * VGA_WIDTH + left_x] = (uint16_t)' ' | (uint16_t)(COLOR_WHITE << 8);
        }
        return;
    }
    
    if (c == '\r') {
        left_x = 0;
        return;
    }
    
    if (left_x >= LEFT_PANE_WIDTH) {
        left_x = 0;
        left_y++;
    }
    
    if (left_y >= VGA_HEIGHT) {
        left_y = 0;
    }
    
    vga_buffer[left_y * VGA_WIDTH + left_x] = (uint16_t)c | (uint16_t)(COLOR_WHITE << 8);
    left_x++;
}

void vga_print(const char* str) {
    while (*str) {
        vga_putchar(*str++);
    }
}

// Logging functions
static void log_message(const char* msg, uint8_t color) {
    if (log_y >= VGA_HEIGHT) {
        // Scroll log pane up
        for (int y = 0; y < VGA_HEIGHT - 1; y++) {
            for (int x = LOG_START_X; x < VGA_WIDTH; x++) {
                vga_buffer[y * VGA_WIDTH + x] = vga_buffer[(y + 1) * VGA_WIDTH + x];
            }
        }
        log_y = VGA_HEIGHT - 1;
    }
    
    // Print message in right pane
    int x = LOG_START_X;
    while (*msg && x < VGA_WIDTH) {
        vga_buffer[log_y * VGA_WIDTH + x] = (uint16_t)*msg | (uint16_t)(color << 8);
        msg++;
        x++;
    }
    log_y++;
}

static void clear_log_pane() {
    for (int y = 0; y < VGA_HEIGHT; y++) {
        for (int x = LOG_START_X; x < VGA_WIDTH; x++) {
            vga_buffer[y * VGA_WIDTH + x] = (uint16_t)' ' | (uint16_t)(COLOR_BLACK << 8);
        }
    }
    log_y = 0;
}

// Display modulectl in right pane
static void display_modulectl_right() {
    clear_log_pane();
    
    log_message("...modctl", COLOR_CYAN);
    log_message("...CRUCIAL module status:", COLOR_WHITE);
    // Render dynamic states for known modules
    module_t* bt = module_get("boot");
    module_t* bs = module_get("bootstrap");
    module_t* in = module_get("init");
    module_t* sg = module_get("stager");
    module_t* sh = module_get("shell");
    module_t* pr = module_get("parser");
    module_t* it = module_get("interpreter");
    log_message("  [BOOT]      ", bt && bt->state == MODULE_STATE_RUNNING ? COLOR_GREEN : COLOR_YELLOW);
    log_message("  [BOOTSTRAP] ", bs && bs->state == MODULE_STATE_RUNNING ? COLOR_GREEN : COLOR_YELLOW);
    log_message("  [INIT]      ", in && in->state == MODULE_STATE_RUNNING ? COLOR_GREEN : COLOR_YELLOW);
    log_message("  [STAGER]    ", sg && sg->state == MODULE_STATE_RUNNING ? COLOR_GREEN : COLOR_YELLOW);
    log_message("  [SHELL]     ", sh && sh->state == MODULE_STATE_RUNNING ? COLOR_GREEN : COLOR_YELLOW);
    log_message("  [PARSER]    ", pr && pr->state == MODULE_STATE_RUNNING ? COLOR_GREEN : COLOR_YELLOW);
    log_message("  [INTERPR]   ", it && it->state == MODULE_STATE_RUNNING ? COLOR_GREEN : COLOR_YELLOW);
    log_message("...userOverride status:\n N/A", COLOR_YELLOW);
}

// I/O functions
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

// Keyboard functions
static char get_key() {
    while (1) {
        if (inb(KEYBOARD_STATUS_PORT) & 0x01) {
            uint8_t scancode = inb(KEYBOARD_DATA_PORT);
            
            // Basic scancode to ASCII conversion
            if (scancode >= 0x02 && scancode <= 0x0D) {
                return "1234567890-="[scancode - 0x02];
            } else if (scancode >= 0x10 && scancode <= 0x1B) {
                return "qwertyuiop[]"[scancode - 0x10];
            } else if (scancode >= 0x1E && scancode <= 0x28) {
                return "asdfghjkl;'"[scancode - 0x1E];
            } else if (scancode >= 0x2C && scancode <= 0x35) {
                return "zxcvbnm,./"[scancode - 0x2C];
            } else if (scancode == 0x39) {
                return ' ';
            } else if (scancode == 0x1C) {
                return '\n';
            } else if (scancode == 0x0E) {
                return '\b';
            }
        }
    }
}

// Module loading functions
static void load_core_modules() {
    vga_print("...begin coreModule load\n");
    log_message("...loading type coreModule", COLOR_INFO);

    // Initialize module system
    if (module_system_init() != 0) {
        log_message("...modSys init failed", COLOR_ERROR);
        return;
    }

    // Register crucial modules (protected)
    if (module_register(&boot_module) == 0) { log_message("...boot registered", COLOR_INFO); module_protect("boot"); }
    else { log_message("...boot registration failed", COLOR_ERROR); }
    if (module_register(&bootstrap_module) == 0) { log_message("...bootstrap registered", COLOR_INFO); module_protect("bootstrap"); }
    else { log_message("...bootstrap registration failed", COLOR_ERROR); }
    if (module_register(&init_module) == 0) { log_message("...init registered", COLOR_INFO); module_protect("init"); }
    else { log_message("...init registration failed", COLOR_ERROR); }
    if (module_register(&stager_module) == 0) { log_message("...stager registered", COLOR_INFO); module_protect("stager"); }
    else { log_message("...stager registration failed", COLOR_ERROR); }

    // Register shell split modules first
    if (module_register(&shell_module) == 0) {
        log_message("...shell registered", COLOR_INFO);
    } else {
        log_message("...shell registration failed", COLOR_ERROR);
    }
    if (module_register(&parser_module) == 0) {
        log_message("...parser registered", COLOR_INFO);
    } else {
        log_message("...parser registration failed", COLOR_ERROR);
    }
    if (module_register(&interpreter_module) == 0) {
        log_message("...interpreter registered", COLOR_INFO);
    } else {
        log_message("...interpreter registration failed", COLOR_ERROR);
    }

    // Start order: bootstrap -> init -> parser -> interpreter -> stager -> shell
    if (module_start("bootstrap") == 0) { log_message("...bootstrap started", COLOR_INFO); module_lock("bootstrap"); }
    else { log_message("...bootstrap start failed", COLOR_ERROR); }
    if (module_start("init") == 0) { log_message("...init started", COLOR_INFO); module_lock("init"); }
    else { log_message("...init start failed", COLOR_ERROR); }

    // split2: parser, interpreter before shell
    if (module_start("parser") == 0) {
        log_message("...parser started", COLOR_INFO);
    } else {
        log_message("...parser start failed", COLOR_ERROR);
    }
    if (module_start("interpreter") == 0) {
        log_message("...interpreter started", COLOR_INFO);
    } else {
        log_message("...interpreter start failed", COLOR_ERROR);
    }
    if (module_start("stager") == 0) { log_message("...stager started", COLOR_INFO); module_lock("stager"); }
    else { log_message("...stager start failed", COLOR_ERROR); }
    if (module_start("shell") == 0) {
        log_message("...shell started", COLOR_INFO);
    } else {
        log_message("...shell start failed", COLOR_ERROR);
    }

    vga_print("...coreModule load complete\n");
    log_message("...coreModule load complete", COLOR_INFO);
}

static void show_modulectl() {
    // Show minimal info on left, full details on right
    vga_print("\n...modctl interface\n");
    vga_print("\n");
    vga_print("\n");
    
    display_modulectl_right();
}

// Shell functions
static void handle_keyboard() {
    char key = get_key();
    
    if (key == '\n') {
        vga_putchar('\n');
        execute_command();
        print_prompt();
        command_pos = 0;
        memset(command_buffer, 0, sizeof(command_buffer));
    } else if (key == '\b') {
        if (command_pos > 0) {
            command_pos--;
            vga_putchar('\b');
            vga_putchar(' ');
            vga_putchar('\b');
        }
    } else if (key != 0) {
        if (command_pos < 255) {
            command_buffer[command_pos++] = key;
            vga_putchar(key);
        }
    }
}

static void execute_command() {
    if (command_pos == 0) return;
    
    if (strcmp(command_buffer, "help") == 0) {
        vga_print("TODO: add this shit\n");
    
        log_message("...command executed: help", COLOR_INFO);
    } else if (strcmp(command_buffer, "clear") == 0) {
        vga_clear();
        // Redraw separator line
        for (int y = 0; y < VGA_HEIGHT; y++) {
            vga_buffer[y * VGA_WIDTH + LEFT_PANE_WIDTH] = (uint16_t)'|' | (uint16_t)(COLOR_CYAN << 8);
        }
        show_modulectl();
        print_prompt();
        log_message("[screen cleared]", COLOR_INFO);
    } else if (strcmp(command_buffer, "version") == 0) {
        vga_print("modOS \n");
        vga_print("TODO: add this shit\n");
        
        log_message("...command executed: version", COLOR_INFO);
    } else if (strcmp(command_buffer, "modulectl") == 0) {
        display_modulectl_right();
        log_message("...command executed: modulectl", COLOR_INFO);
    } else if (strcmp(command_buffer, "log") == 0) {
        vga_print("TODO: add this shit\n");
        vga_print("TODO: add this shit\n");
        log_message("...command executed: log", COLOR_INFO);
    } else if (strcmp(command_buffer, "exit") == 0) {
        vga_print("TODO: add this shit\n");
        log_message("...command executed: exit", COLOR_WARN);
        __asm__ volatile ("int $0x3"); // Triple fault to exit
    } else {
        vga_print("...command unknown\n");
        vga_print(command_buffer);
        vga_print("\n");
        
        log_message("...command executed: unknown", COLOR_ERROR);
    }
}

static void print_prompt() {
    vga_print(prompt);
}

// Utility functions
static int strcmp(const char* s1, const char* s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}

static void memset(void* dest, int val, size_t n) {
    unsigned char* ptr = (unsigned char*)dest;
    while (n-- > 0) {
        *ptr++ = (unsigned char)val;
    }
}

void kernel_main(void) {
    // Clear screen
    vga_clear();
    
    // Draw separator line
    for (int y = 0; y < VGA_HEIGHT; y++) {
        vga_buffer[y * VGA_WIDTH + LEFT_PANE_WIDTH] = (uint16_t)'|' | (uint16_t)(COLOR_CYAN << 8);
    }
    
    // Boot sequence
    vga_print("modOS\n");
    vga_print("\n");
    vga_print("...kernel entry point reached\n");
    vga_print("...system initialization...\n\n");
    
    log_message("...modOS kernel start", COLOR_INFO);
    log_message("...kernel entry point reached", COLOR_GREEN);
    log_message("...system initialization...", COLOR_INFO);
    
    // Load core modules
    load_core_modules();
    
    // Show module control interface
    show_modulectl();
    
    // Initialize shell
    memset(command_buffer, 0, sizeof(command_buffer));
    command_pos = 0;
    
    vga_print("...shell ready\n");
    log_message("...shell initialized", COLOR_GREEN);
    print_prompt();
    
    // Main shell loop
    while (1) {
        handle_keyboard();
    }
}
