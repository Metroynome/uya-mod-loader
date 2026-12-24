.section .rodata.usb,"a",@progbits
.balign 64
.globl usbDriver
.globl usbDriverEnd
usbDriver:
	.incbin "src/usbhdfsd.lz"
usbDriverEnd:
