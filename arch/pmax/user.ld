OUTPUT_FORMAT("elf64-tradbigmips")
OUTPUT_ARCH(mips)

ENTRY(_start)

SECTIONS
{
        . = 0x0;

        .text : {
                *(.text .text.*)
        }

        .rodata : {
                . = ALIGN(16);
                *(.srodata .srodata.*)
                . = ALIGN(16);
                *(.rodata .rodata.*)
        }

        .eh_frame : {
                *(.eh_frame)
                *(.eh_frame.*)
        }

        . = ALIGN(0x1000);

        .data : {
                . = ALIGN(16);
                *(.sdata .sdata.*)

                . = ALIGN(16);

                *(.data .data.*)
                _gp = . + 0x7ff0;
        }

        .bss : {
                . = ALIGN(16);
                *(.sbss .sbss.*)
                . = ALIGN(16);
                *(.bss .bss.*)
        }

        PROVIDE(end = .);
}
