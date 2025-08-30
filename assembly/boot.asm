; modOS Boot Assembly
; 32-bit bootloader for QEMU with multiboot support

global _start
extern kernel_main

; Multiboot header
section .multiboot
align 4
multiboot_header:
    dd 0x1BADB002              ; Magic number
    dd 0x00000000              ; Flags (no special features)
    dd -(0x1BADB002 + 0x00000000)  ; Checksum

section .text
bits 32

_start:
    ; Set up stack
    mov esp, stack_top
    
    ; Clear BSS
    mov edi, bss_start
    mov ecx, bss_end
    sub ecx, edi
    xor eax, eax
    rep stosb
    
    ; Print a message to show we're booting
    mov edi, 0xb8000
    mov esi, boot_msg
    call print_string
    
    ; Wait a bit to make sure VGA is stable
    mov ecx, 1000000
.wait_loop:
    loop .wait_loop
    
    ; Call kernel main (staying in 32-bit mode)
    call kernel_main
    
    ; Halt if we return
    hlt

print_string:
    ; Print string to VGA buffer
    mov ah, 0x0f ; white on black
.loop:
    lodsb
    test al, al
    jz .done
    mov [edi], ax
    add edi, 2
    jmp .loop
.done:
    ret

section .rodata
boot_msg: db "modOS: STARTED BOOT PROCESS", 0

section .bss
align 4096
stack_bottom:
    resb 4096
stack_top:

bss_start:
    resb 4096
bss_end:
