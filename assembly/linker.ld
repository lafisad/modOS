ENTRY(_start)
OUTPUT_FORMAT(elf32-i386)
OUTPUT_ARCH(i386)

SECTIONS
{
    . = 0x100000;
    
    .multiboot : {
        *(.multiboot)
    }
    
    .text : {
        *(.text)
        *(.text.*)
    }
    
    .rodata : {
        *(.rodata)
        *(.rodata.*)
    }
    
    .data : {
        *(.data)
        *(.data.*)
    }
    
    .bss : {
        *(.bss)
        *(.bss.*)
        *(COMMON)
    }
    
    /* Handle missing sections gracefully */
    .note.gnu.build-id : { *(.note.gnu.build-id) }
    .note.gnu.property : { *(.note.gnu.property) }
    .gnu.hash : { *(.gnu.hash) }
    .hash : { *(.hash) }
    .dynsym : { *(.dynsym) }
    .dynstr : { *(.dynstr) }
    .gnu.version : { *(.gnu.version) }
    .gnu.version_d : { *(.gnu.version_d) }
    .gnu.version_r : { *(.gnu.version_r) }
    .rela.dyn : { *(.rela.dyn) }
    .rela.plt : { *(.rela.plt) }
    .init : { *(.init) }
    .plt : { *(.plt) }
    .fini : { *(.fini) }
    .eh_frame : { *(.eh_frame) }
    .eh_frame_hdr : { *(.eh_frame_hdr) }
    
    /DISCARD/ : {
        *(.comment)
        *(.gnu*)
        *(.note*)
        *(.eh_frame*)
        *(.interp)
        *(.dynamic)
        *(.got)
        *(.got.plt)
        *(.shstrtab)
        *(.strtab)
        *(.symtab)
    }
}
