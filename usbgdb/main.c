/*
 * PSPLINK
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPLINK root for details.
 *
 * main.c - PSPLINK GDB stub
 *
 * Copyright (c) 2006 James F <tyranid@gmail.com>
 *
 */
#include "../platform/callbacks.h"
#ifdef PSPLINK_PSP_SDK
#include "psplink_sdk.h"
#else
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspkdebug.h>
#include <pspsdk.h>
#include <pspctrl.h>
#include <psppower.h>
#include <pspsyscon.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exception.h>
#include <debug.h>
#include <util.h>
#include <usbhostfs.h>
#include <usbasync.h>
#include "common.h"
#include "gdb-interrupt.h"
#include "PspCrashReport.h"

PSP_MODULE_INFO("PspSdkGdb", PSP_MODULE_KERNEL, 1, 1);

#define GDB_POLL_TIMEOUT 20000
#define GDB_LIVENESS_TIMEOUT 1000000
#define GDB_LIVENESS_POLLS (GDB_LIVENESS_TIMEOUT / GDB_POLL_TIMEOUT)

struct AsyncEndpoint g_endp;
DebugEventHandler g_handler = { .mbox = -1 };
struct GdbContext g_context;
SceUID g_thid = -1;
volatile int g_stopping;

int g_userend; // End address of the user memory

int initialise(SceSize args, void *argp)
{
	int len;
	int fd;
	Elf32_Ehdr hdr;

	memset(&g_context, 0, sizeof(g_context));
	g_context.uid = -1;
	if(argp == NULL)
	{
		return 0;
	}

	len = strlen((char*) argp)+1;
	argp += len;
	args -= len;
	if(args <= 0)
	{
		return 0;
	}
	if(!strcmp(argp, "--crash-report") || !strcmp(argp, "--crash-monitor"))
	{
		g_context.crash_report = 1;
		g_context.crash_monitor = !strcmp(argp, "--crash-monitor");
		len = strlen(argp) + 1;
		argp += len;
		args -= len;
		if(args <= 0)
			return 0;
	}

	g_context.argp = argp;
	g_context.args = args;

	fd = sceIoOpen((char*) argp, PSP_O_RDONLY, 0777);
	if(fd < 0)
	{
		printf("%s does not exist\n", (char*) argp);
		return 0;
	}

	len = sceIoRead(fd, &hdr, sizeof(hdr));

	sceIoClose(fd);
	if(len != sizeof(hdr))
	{
		printf("Could not read in ELF header\n");
		return 0;
	}

	if(hdr.e_magic != ELF_MAGIC)
	{
		printf("Invalid ELF magic\n");
		return 0;
	}

	if(hdr.e_type == ELF_MIPS_TYPE)
	{
		g_context.elf = 1;
	}
	else if(hdr.e_type != ELF_PRX_TYPE)
	{
		printf("Invalid ELF type code\n");
		return 0;
	}

	g_context.uid = sceKernelLoadModule(argp, 0, NULL);

	if(g_context.uid < 0)
	{
		printf("Could not load module %s (0x%08X)\n", (char*) argp, g_context.uid);
		return 0;
	}


	if(!psplinkReferModule(g_context.uid, &g_context.info))
	{
		printf("Could not refer module info\n");
		return 0;
	}

	g_context.ctx.regs.epc = g_context.info.entry_addr;
	g_context.ctx.regs.cause = 9 << 2;

	printf("Loaded %s - UID 0x%08X, Entry 0x%08X\n", (char*)argp, g_context.uid, g_context.info.entry_addr);
        
        int t_pommel;
        
        int t_result = sceSysconGetPommelVersion(&t_pommel);
        
        if ((t_pommel >= 0x123) && (t_result == 0)) // If PSP 2000 or newer allow 64MB to be peeked and poked instead of 32MB
            g_userend = 0x0C000000;
        else
            g_userend = 0x0A000000;

	return 1;
}

/* These should be changed on for different remote methods */
int GdbReadByte(unsigned char *address, unsigned char *dest)
{
	u32 addr;
	int nibble;
	int valid = 0;

	addr = (u32) address;
	nibble = addr >> 28;
	addr &= 0x0FFFFFFF;


	if((addr >= 0x08800000) && (addr < g_userend))
	{
		if((nibble == 0) || (nibble == 4) || (nibble == 8) || (nibble == 10))
		{
			valid = 1;
		}
	}

	if((addr >= 0x08000000) && (addr < 0x08400000))
	{
		if((nibble == 8) || (nibble == 10))
		{
			valid = 1;
		}
	}

	if(valid)
	{
		*dest = *address;
		return 1;
	}

	return 0;
}

int GdbWriteByte(char val, unsigned char *dest)
{
	u32 addr;
	int nibble;
	int valid = 0;

	addr = (u32) dest;
	nibble = addr >> 28;
	addr &= 0x0FFFFFFF;

	if((addr >= 0x08800000) && (addr < g_userend))
	{
		if((nibble == 0) || (nibble == 4) || (nibble == 8) || (nibble == 10))
		{
			valid = 1;
		}
	}

	if((addr >= 0x08000000) && (addr < 0x08400000))
	{
		if((nibble == 8) || (nibble == 10))
		{
			valid = 1;
		}
	}

	if(valid)
	{
		*dest = val;
		return 1;
	}

	return 0;
}

int putDebugChar(unsigned char ch)
{
	return usbAsyncWrite(ASYNC_GDB, &ch, 1);
}

int getDebugCharTimeout(unsigned char *ch, int timeout)
{
    if(g_stopping)
        return -1;
    return usbAsyncReadWithTimeout(ASYNC_GDB, ch, 1, timeout);
}
int getDebugChar(unsigned char *ch)
{
	int ret = 0;

	*ch = 0;

	do
	{
		if(g_stopping)
			return 0;
		ret = getDebugCharTimeout(ch, 100000);
	}
	while(ret < 1);

	return ret;
}

int peekDebugChar(unsigned char *ch)
{
    int intc = pspSdkDisableInterrupts();
    int interrupt = psplinkGdbPollInterrupt(&g_endp);
    pspSdkEnableInterrupts(intc);
    *ch = interrupt ? 3 : 0;
    return interrupt;
}
int writeDebugData(void *data, int len)
{
	return usbAsyncWrite(ASYNC_GDB, data, len);
}

int main_thread(SceSize args, void *argp)
{
	struct PsplinkContext *ctx;
	int ret;
	SceUInt timeout;
	SceUID thids[20];
	int count;
	int intc;
	int finished = 0;
    unsigned int idle_polls = 0;

	printf("PSPLink USB GDBServer (c) 2k7 TyRaNiD\n");
	if(!initialise(args, argp))
	{
		printf("Usage: usbgdb.prx program [args]\n");
		goto unload;
	}

	if(!g_context.crash_monitor && usbAsyncRegister(ASYNC_GDB, &g_endp) < 0)
	{
		printf("Could not register GDB provider\n");
		goto unload;
	}

	usbWaitForConnect();
	memset(&g_handler, 0, sizeof(g_handler));
	g_handler.size = sizeof(g_handler);
	g_handler.membase = g_context.info.text_addr;
	g_handler.memtop = g_context.info.text_addr + g_context.info.text_size;
	g_handler.mbox = sceKernelCreateMbx("GDBMbx", 0, NULL);
	if(g_handler.mbox < 0)
	{
		printf("Could not create message box\n");
		goto unregister;
	}

	if(debugRegisterEventHandler(&g_handler) < 0)
	{
		printf("Could not register event handler\n");
		goto delete_mbox;
	}

	if(g_context.crash_monitor)
	{
		int status;
		g_context.start_status = sceKernelStartModule(g_context.uid,
			g_context.args, g_context.argp, &status, NULL);
		g_context.started = g_context.start_status >= 0;
		if(!g_context.started)
			printf("PSP crash monitor could not start the module (0x%08X)\n",
				g_context.start_status);
	}

	if(g_context.crash_monitor ? g_context.started : GdbHandleException(&g_context.ctx))
	{
		while(!g_stopping)
		{
			timeout = g_context.crash_monitor ? GDB_LIVENESS_TIMEOUT : GDB_POLL_TIMEOUT;
			ret = debugWaitDebugEvent(&g_handler, &ctx, &timeout);
			
			if(ret == 0)
			{
				DEBUG_PRINTF("ctx %p, epc 0x%08X\n", ctx, ctx->regs.epc);
				if(g_context.crash_report)
					saveCpuCrash(ctx);
				if(g_context.crash_monitor)
				{
					ctx->cont = PSP_EXCEPTION_EXIT;
					g_context.terminate = 1;
					ret = 0;
				}
				else
					ret = GdbHandleException(ctx);
				sceKernelWakeupThread(ctx->thid);
				if(ret == 0)
				{
					break;
				}
			}
			else if(ret == SCE_KERNEL_ERROR_WAIT_TIMEOUT)
			{
				unsigned char ch;

				/* Poll interrupts quickly; enumerate all module threads only for
                 * an interrupt or once per second while idle. */
                int interrupt = !g_context.crash_monitor && peekDebugChar(&ch) && ch == 3;
                if(!interrupt && !g_context.crash_monitor && ++idle_polls < GDB_LIVENESS_POLLS)
                    continue;
                idle_polls = 0;
                count = psplinkReferThreadsByModule(SCE_KERNEL_TMID_Thread, g_context.uid, thids, 20);
				if(count == 0)
				{
					finished = 1;
					break;
				}

				if(interrupt)
				{
					DEBUG_PRINTF("Break Issued\n");
					intc = pspSdkDisableInterrupts();
					if(count > 0)
					{
						/* We just break the first thread */
						/* Could in theory break on the thread which we are interested in ? */
						debugBreakThread(thids[0]);
					}
					pspSdkEnableInterrupts(intc);

					/* Should have a fallback if it just wont stop
						GdbHandleException(&g_context.ctx);
					*/
				}
				continue;
			}
			else
			{
				printf("Error waiting for debug event 0x%08X\n", ret);
				break;
			}
		}
	}

	/* Initialization can clear g_context after an early stop request. */
	if(g_stopping)
		g_context.terminate = 1;
	debugUnregisterEventHandler(&g_handler);

	/* Remove the target's traps before freeing or resuming its text. */
	for(int i = 0; i < DEBUG_MAX_BPS; ++i)
	{
		struct Breakpoint *bp = debugFindBPByIndex(i);
		if(bp && bp->addr >= g_handler.membase && bp->addr < g_handler.memtop)
			debugDeleteBP(bp->addr);
	}

	if(g_context.terminate)
	{
		count = psplinkReferThreadsByModule(SCE_KERNEL_TMID_Thread, g_context.uid, thids, 20);
		for(int i = 0; i < count; ++i)
			sceKernelTerminateDeleteThread(thids[i]);
	}
	if(finished || g_context.terminate || !g_context.started)
	{
		if(g_context.started && g_context.start_status >= 0)
		{
			int status = 0;
			int error = sceKernelStopModule(g_context.uid, 0, NULL, &status, NULL);
			if(error < 0 || status != 0)
				printf("PSP GDB: module stop returned 0x%08X (status 0x%08X)\n", error, status);
		}
		int error = sceKernelUnloadModule(g_context.uid);
		if(error < 0)
			printf("PSP GDB: module unload returned 0x%08X\n", error);
		g_context.uid = -1;
	}
	if(finished && !g_context.crash_monitor)
		GdbSendExit(g_context.start_status < 0 ? 1 : 0);

delete_mbox:
	sceKernelDeleteMbx(g_handler.mbox);
	g_handler.mbox = -1;
unregister:
	if(!g_context.crash_monitor)
		usbAsyncUnregister(ASYNC_GDB);
unload:
	if(!g_context.started && g_context.uid >= 0)
		sceKernelUnloadModule(g_context.uid);
	/* Keep the ID until module_stop has observed thread termination. */
	sceKernelExitDeleteThread(0);

	return 0;
}
PSPLINK_DECLARE_CALLBACK(main_thread);


/* Entry point */
int module_start(SceSize args, void *argp)
{
    g_stopping = 0;
    g_thid = sceKernelCreateThread("GDBServer", PSPLINK_FIRMWARE_FUNC(main_thread), 15, 0x4000, 0, NULL);
    if(g_thid < 0)
        return g_thid;
    int result = sceKernelStartThread(g_thid, args, argp);
    if(result < 0)
    {
        sceKernelDeleteThread(g_thid);
        g_thid = -1;
    }
    return result;
}

/* Request cleanup and refuse unloading while the worker still executes.
 * A host can retry once the handler, traps and USB endpoint are released. */
int stop_gdb(void)
{
    SceKernelThreadInfo info;
    SceUID thread = g_thid;

    g_stopping = 1;
    g_context.terminate = 1;
    if(g_handler.mbox >= 0)
        sceKernelCancelReceiveMbx(g_handler.mbox, NULL);
    if(thread < 0)
        return 0;
    /* module_stop holds ModuleMgr's worker. Our GDB worker needs ModuleMgr
     * to unload its target, so this callback must never wait for it here.
     * Refuse this unload and let the host retry after cleanup has finished. */
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    if(sceKernelReferThreadStatus(thread, &info) < 0)
    {
        g_thid = -1;
        return 0;
    }
    return SCE_KERNEL_ERROR_WAIT_TIMEOUT;
}

int module_stop(SceSize args, void *argp)
{
    return stop_gdb();
}

int module_reboot_before(SceSize args, void *argp)
{
    return stop_gdb();
}
