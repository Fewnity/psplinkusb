/* Firmware callbacks use EABI; native Clang functions use o32. */
#ifndef PSPLINK_PLATFORM_CALLBACKS_H
#define PSPLINK_PLATFORM_CALLBACKS_H
#ifdef PSPLINK_PSP_SDK
#define PSPLINK_FIRMWARE_FUNC(name) psplinkFirmware_##name
#define PSPLINK_DECLARE_CALLBACK(name) \
    extern __typeof__(name) psplinkFirmware_##name; \
    static __typeof__(name) *const psplinkKeep_##name __attribute__((used)) = name; \
    __asm__( \
        ".pushsection .text.psplinkFirmware_" #name ",\"ax\",@progbits\n" \
        ".set push\n.set noreorder\n" \
        ".globl psplinkFirmware_" #name "\n" \
        "psplinkFirmware_" #name ":\n" \
        "addiu $sp, $sp, -48\n" \
        "sw $ra, 44($sp)\n" \
        "sw $t0, 16($sp)\nsw $t1, 20($sp)\n" \
        "sw $t2, 24($sp)\nsw $t3, 28($sp)\n" \
        "jal " #name "\nnop\n" \
        "lw $ra, 44($sp)\njr $ra\naddiu $sp, $sp, 48\n" \
        ".set pop\n.popsection\n")
#else
#define PSPLINK_FIRMWARE_FUNC(name) name
#define PSPLINK_DECLARE_CALLBACK(name)
#endif
#endif
