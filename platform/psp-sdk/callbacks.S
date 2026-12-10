/* Firmware EABI callbacks -> native Clang o32. Preserve return v0/v1. */
.set noreorder
.text

.globl psplinkHostIoctlFirmware
psplinkHostIoctlFirmware:
addiu $sp, $sp, -32
sw $ra, 28($sp)
sw $t0, 16($sp)
sw $t1, 20($sp)
jal psplinkHostIoctl
nop
lw $ra, 28($sp)
jr $ra
addiu $sp, $sp, 32

.globl psplinkHostDevctlFirmware
psplinkHostDevctlFirmware:
addiu $sp, $sp, -32
sw $ra, 28($sp)
sw $t0, 16($sp)
sw $t1, 20($sp)
sw $t2, 24($sp)
jal psplinkHostDevctl
nop
lw $ra, 28($sp)
jr $ra
addiu $sp, $sp, 32

.globl psplinkHostLseekFirmware
psplinkHostLseekFirmware:
addiu $sp, $sp, -32
sw $ra, 28($sp)
sw $t0, 16($sp)
jal psplinkHostLseek
nop
lw $ra, 28($sp)
jr $ra
addiu $sp, $sp, 32
