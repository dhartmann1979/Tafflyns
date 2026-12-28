/* TafflynOS auf dem Allwinner H3: ab 0x42000000, dorthin legt U-Boot die Datei */
ENTRY(_start)
SECTIONS
{
	. = 0x42000000;
	.init : { KEEP(*(.init)) }
	.text : { __init_start_text = .; *(.text*) *(.glue_7*) __ende_text = .; }
	.rodata : { *(.rodata*) }
	.init_array : { __init_start = .; KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array*)) __init_end = .; }
	.ARM.extab : { *(.ARM.extab*) }
	.ARM.exidx : { __exidx_start = .; *(.ARM.exidx*) __exidx_end = .; }
	.data : { . = ALIGN(16); *(.data*) }
	. = ALIGN(16);
	__bss_start__ = .;
	.bss (NOLOAD) : { *(.bss*) *(COMMON) . = ALIGN(16); }
	__bss_end__ = .;
	_end = .;
	/DISCARD/ : { *(.comment) *(.note*) *(.ARM.attributes) }
}
