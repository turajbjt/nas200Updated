

MEMORY
{
    rom : ORIGIN = 0x00000, LENGTH = 0x500
}

SECTIONS
{
	.text : { *(.text) *(.data) *(.bss) } > rom
}
