ENTRY(bootCampaign)
SECTIONS {
	. = 0x000ff800;
	.text : { *(.text.boot) *(.text*) *(.rodata*) }
	/DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) }
}
