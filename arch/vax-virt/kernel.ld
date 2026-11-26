OUTPUT_ARCH( "vax" )
ENTRY( _entry )

SECTIONS
{
	/*
	 * In SIMH VAX, physical memory starts at 0x00000000 and VAX S0
	 * system virtual space maps VA = 0x80000000 + PA once MAPEN is set.
	 */
	. = 0x80000000;

	.text : AT(0x00000000) {
		arch/vax-virt/locore.o(.text)
		*(.text .text.*)
		. = ALIGN(0x200);
		_trampoline = .;
		arch/vax-virt/trampoline.o(.text)
		*(trampsec)
		. = ALIGN(0x200);
		ASSERT(. - _trampoline <= 0x200, "error: trampoline larger than one 512B page");
		PROVIDE(etext = .);
	}

	.rodata : {
		. = ALIGN(16);
		*(.srodata .srodata.*)
		. = ALIGN(16);
		*(.rodata .rodata.*)
	}

	.data : {
		. = ALIGN(16);
		*(.sdata .sdata.*)
		. = ALIGN(16);
		*(.data .data.*)
	}

	.bss : {
		. = ALIGN(16);
		*(.sbss .sbss.*)
		. = ALIGN(16);
		*(.bss .bss.*)
	}

	PROVIDE(end = .);
}
