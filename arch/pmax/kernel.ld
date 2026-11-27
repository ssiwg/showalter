OUTPUT_FORMAT("elf64-tradbigmips")
OUTPUT_ARCH(mips)

ENTRY(_entry)


SECTIONS
{
        . = 0xffffffff80100000;


        .text : {
                *(.text.entry)
                *(.text .text.*)
                . = ALIGN(16);
                etext = .;
        }

        .rodata : {
                *(.rodata .rodata.*)
                . = ALIGN(16);
        }

        .data : {
                *(.data .data.*)
                . = ALIGN(16);
                _gp = . + 0x7ff0;
        }

        .bss (NOLOAD) : {
                __bss_start = .;

                *(.bss .bss.* COMMON)
                . = ALIGN(16);
                end = .;
                _end = .;
        }

        /DISCARD/ : {
                *(.note.* .eh_frame* .reginfo .MIPS.abiflags)
        }
}
