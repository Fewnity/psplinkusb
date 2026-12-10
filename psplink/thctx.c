/*
 * PSPLINK
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPLINK root for details.
 *
 * thctx.c - Thread context library code for psplink.
 *
 * Copyright (c) 2005 James F <tyranid@gmail.com>
 *
 */
#ifdef PSPLINK_PSP_SDK
#include "psplink_sdk.h"
#else
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspsysmem_kernel.h>
#include <psputilsforkernel.h>
#include <pspmoduleexport.h>
#include <psploadcore.h>
#include <pspthreadman_kernel.h>
#include <pspsdk.h>
#endif
#include <stdio.h>
#include <string.h>
#include "util.h"
#include "psplink.h"
#include "libs.h"
#include "memoryUID.h"
#include "exception.h"
#include "../platform/thread_context.h"

int threadFindContext(SceUID uid)
{
	SceKernelThreadKInfo info;
	struct SceThreadContext ctxCopy;
	int found = 0;
	int intc;

	memset(&ctxCopy, 0, sizeof(ctxCopy));
	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);

	intc = pspSdkDisableInterrupts();
	if(sceKernelReferThreadDebugStatus(uid, &info) == 0)
	{
		found = 1;
		if(info.thContext)
		{
			memcpy(&ctxCopy, info.thContext, sizeof(ctxCopy));
		}
	}
	pspSdkEnableInterrupts(intc);

	if(found)
	{
		SHELL_PRINT("kstack 0x%08X kstacksize 0x%08X\n", (unsigned int) info.kstack, info.kstackSize);
		SHELL_PRINT("stack  0x%08X stacksize  0x%08X\n", (unsigned int) info.stack,  info.stackSize);
		SHELL_PRINT("context 0x%08X, vfpu 0x%08X\n", (unsigned int) info.thContext, (unsigned int) info.vfpuContext);
		SHELL_PRINT("Context EPC 0x%08X, Real EPC 0x%08X\n", ctxCopy.EPC, info.retAddr);
		exceptionPrintCPURegs((unsigned int *) &ctxCopy);
		return 0;
	}

	return -1;
}

unsigned int thGetCurrentEPC(SceUID uid)
{
	SceKernelThreadKInfo info;
	unsigned int addr = 0;

	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	if(sceKernelReferThreadDebugStatus(uid, &info) == 0)
	{
		if(info.retAddr)
		{
			addr = (unsigned int) info.retAddr;
		}
		else
		{
			if(info.thContext) {
                if((unsigned int)sceKernelDevkitVersion() >= 0x06060000u)
                    addr = psplinkModernContextPc((const PsplinkModernThreadContext *)info.thContext);
                else
                    addr = info.thContext->EPC;
            }
		}
	}
	
	return addr;
}

/* Get the thread context of a user thread, trys to infer the real address */
int psplinkGetFullThreadContext(SceUID uid, struct PsplinkContext *ctx)
{
	SceKernelThreadKInfo info;
	int intc;
	int ret = 0;

	if(ctx == NULL)
	{
		return 0;
	}

	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);

	intc = pspSdkDisableInterrupts();
	if(sceKernelReferThreadDebugStatus(uid, &info) == 0 && info.thContext)
	{
		memset(ctx, 0, sizeof(struct PsplinkContext));
		ctx->thid = uid;
		if((unsigned int)sceKernelDevkitVersion() >= 0x06060000u)
        {
            const PsplinkModernThreadContext *saved = (const PsplinkModernThreadContext *)info.thContext;
            memcpy(ctx->regs.r, saved->gpr, sizeof(saved->gpr));
            ctx->regs.r[0] = 0;
            memcpy(ctx->regs.fpr, saved->fpr, sizeof(saved->fpr));
            ctx->regs.hi = saved->hi;
            ctx->regs.lo = saved->lo;
            ctx->regs.fsr = saved->fsr;
            ctx->regs.status = saved->status;
            ctx->regs.epc = psplinkModernContextPc(saved);
            ctx->regs.frame_ptr = saved->gpr[29];
        }
        else
        {
            memcpy(&ctx->regs.r[1], info.thContext->gpr, 31 * sizeof(unsigned int));
            memcpy(ctx->regs.fpr, info.thContext->fpr, 32 * sizeof(float));
            ctx->regs.hi = info.thContext->hi;
            ctx->regs.lo = info.thContext->lo;
            ctx->regs.epc = info.thContext->EPC;
            ctx->regs.status = info.thContext->SR;
            ctx->regs.frame_ptr = info.thContext->gpr[28];
        }

        if(info.retAddr && info.scContext)
		{
			ctx->regs.epc = info.scContext->epc;
			ctx->regs.status = info.scContext->status;
			ctx->regs.frame_ptr = info.scContext->sp;
			ctx->regs.r[29] = info.scContext->sp;
			ctx->regs.r[31] = info.scContext->ra;
			ctx->regs.r[27] = info.scContext->k1;
		}

		ret = 1;
	}

	pspSdkEnableInterrupts(intc);

	return ret;
}
