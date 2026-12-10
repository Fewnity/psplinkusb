/* PSPLINK - BSD license, see LICENSE in the project root. */
#ifndef PSPLINK_THREAD_CONTEXT_H
#define PSPLINK_THREAD_CONTEXT_H
#include <stdint.h>
#include <stddef.h>

/* Firmware 6.60/6.61 save/restore layout, confirmed against uOFW's
 * InterruptManager start.S. It differs from PSPSDK's firmware-1.50 form. */
typedef struct PsplinkModernThreadContext {
    uint32_t reserved[9];
    uint16_t type;
    uint16_t flags;
    uint32_t fsr, hi, lo, status, epc, cop0_23;
    uint32_t gpr[32];
    uint32_t fpr[32];
} PsplinkModernThreadContext;

static inline uint32_t psplinkModernContextPc(const PsplinkModernThreadContext *ctx)
{
    /* A type-1 context returns through RA; a full interrupt context uses EPC. */
    return ctx->type == 1 ? ctx->gpr[31] : ctx->epc;
}

_Static_assert(offsetof(PsplinkModernThreadContext, type) == 36, "Context type");
_Static_assert(offsetof(PsplinkModernThreadContext, fsr) == 40, "FCSR");
_Static_assert(offsetof(PsplinkModernThreadContext, status) == 52, "Status");
_Static_assert(offsetof(PsplinkModernThreadContext, epc) == 56, "EPC");
_Static_assert(offsetof(PsplinkModernThreadContext, gpr) == 64, "GPRs");
_Static_assert(offsetof(PsplinkModernThreadContext, fpr) == 192, "FPRs");
_Static_assert(sizeof(PsplinkModernThreadContext) == 320, "Full saved context");
#endif
