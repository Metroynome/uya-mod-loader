.set noreorder
.section .text.boot,"ax",@progbits
.globl bootCampaign
bootCampaign:
	b prepare
	move $t0, $zero
.globl bootMulti
bootMulti:
	li $t0, 1
prepare:
	addiu $sp, $sp, -112
	sq $ra, 0($sp)
	sq $a0, 16($sp)
	sq $a1, 32($sp)
	sq $a2, 48($sp)
	sq $a3, 64($sp)
	sq $gp, 80($sp)
	sw $t0, 96($sp)
	jal prepareLoader
	move $a0, $t0
	lq $ra, 0($sp)
	lq $a0, 16($sp)
	lq $a1, 32($sp)
	lq $a2, 48($sp)
	lq $a3, 64($sp)
	lq $gp, 80($sp)
	lw $t0, 96($sp)
	addiu $sp, $sp, 112
	addiu $sp, $sp, -32
	sd $s0, 0($sp)
	bnez $t0, multi
	nop
	j 0x0012c910
	nop
multi:
	j 0x00139e10
	nop
