/* Wrap the sync function at its entry, leaving Horizon's return hook alone.
 * Run the original body first so module drawing keeps the old return timing.
 * Each trampoline replays the two entry instructions replaced by J / NOP.
 */
.set noreorder
.section .entry,"ax",@progbits
.globl campaignEntry
campaignEntry:
	addiu $sp, $sp, -64
	sq $ra, 0($sp)
	sq $gp, 48($sp)
	jal campaignOriginal
	nop
	sq $v0, 16($sp)
	sq $v1, 32($sp)
	jal loaderTick
	li $a0, 1
	b restore
	nop
.globl multiplayerEntry
multiplayerEntry:
	addiu $sp, $sp, -64
	sq $ra, 0($sp)
	sq $gp, 48($sp)
	jal multiplayerOriginal
	nop
	sq $v0, 16($sp)
	sq $v1, 32($sp)
	jal loaderTick
	li $a0, 2
restore:
	lq $gp, 48($sp)
	lq $v1, 32($sp)
	lq $v0, 16($sp)
	lq $ra, 0($sp)
	jr $ra
	addiu $sp, $sp, 64

campaignOriginal:
	addiu $sp, $sp, -32
	sd $s0, 0($sp)
	j 0x0012c910
	nop
multiplayerOriginal:
	addiu $sp, $sp, -32
	sd $s0, 0($sp)
	j 0x00139e10
	nop

/* BIOS syscall 0x7f; PCSX2 returns its exposed EE RAM size here. */
.globl platformMemorySize
platformMemorySize:
	addiu $v1, $zero, 0x7f
	syscall
	jr $ra
	nop

#ifdef UYA_PS2
/* The retail disc unpacker returns the real entry point in v0. */
.globl discEntry
discEntry:
#ifdef UYA_DISC_BOOT
	addiu $sp, $sp, -32
	sd $v0, 16($sp)
	jal discAttach
	nop
	ld $v0, 16($sp)
	jr $v0
	addiu $sp, $sp, 32

/* Runs once from spent unpacker memory. No calls into low RAM until
 * its image has been checked and restored. */
.globl discRestore
.globl discRestoreEnd
discRestore:
	li $t1, 0x00807ff0
	lw $t0, 0($t1)
	li $t2, 0x27bdffe0
	sw $t2, 0($t0)
	li $t2, 0xffb00000
	sw $t2, 4($t0)
	lw $t3, 4($t1)
	li $t2, 0x000c8000
	sltu $t4, $t2, $t3
	beqz $t4, 4f
	li $t4, 0x000ff800
	sltu $t4, $t4, $t3
	bnez $t4, 4f
	andi $t4, $t3, 15
	bnez $t4, 4f
	li $t4, 0x00810000
	lw $t5, 4($t4)
	li $t6, 0x444c5955
	bne $t5, $t6, 4f
	nop
1:
	lw $t5, 0($t2)
	beqz $t5, 2f
	lw $t6, 0($t4)
	bne $t5, $t6, 4f
	nop
2:
	addiu $t2, $t2, 4
	bne $t2, $t3, 1b
	addiu $t4, $t4, 4
	li $t2, 0x000c8000
	li $t4, 0x00810000
3:
	lq $t5, 0($t4)
	addiu $t4, $t4, 16
	sq $t5, 0($t2)
	addiu $t2, $t2, 16
	bne $t2, $t3, 3b
	nop
	lw $t5, 8($t1)
	sw $t5, 0($t0)
	sw $zero, 4($t0)
4:
	addiu $sp, $sp, -32
	sd $a0, 0($sp)
	sd $t0, 16($sp)
	move $a0, $zero
	li $v1, 0x64
	syscall
	li $a0, 2
	li $v1, 0x64
	syscall
	ld $t0, 16($sp)
	ld $a0, 0($sp)
	jr $t0
	addiu $sp, $sp, 32
discRestoreEnd:
#else
	lui $t0, 0x0013
	lw $t1, -0x36f0($t0)
	li $t2, 0xffbf0010
	bne $t1, $t2, resumeDisc
	lw $t1, -0x36ec($t0)
	li $t2, 0x0c04b01e
	bne $t1, $t2, resumeDisc
	nop
	li $t1, 0x0803200c
	sw $t1, -0x36f8($t0)
	sw $zero, -0x36f4($t0)
	move $s0, $v0
	move $a0, $zero
	li $v1, 0x64
	syscall
	li $a0, 2
	li $v1, 0x64
	syscall
	move $v0, $s0
resumeDisc:
	jr $v0
	nop
#endif
#endif
