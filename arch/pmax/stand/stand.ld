OUTPUT_FORMAT("elf64-tradbigmips")
OUTPUT_ARCH(mips)

ENTRY(_stand_start)

SECTIONS
{
        . = 0xffffffff80020000;

        .text : {
                *(.text.start)
                *(.text .text.*)
                . = ALIGN(16);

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
                _end = .;
        }

        /DISCARD/ : {
                *(.note.* .eh_frame* .reginfo .MIPS.abiflags)
        }
}
