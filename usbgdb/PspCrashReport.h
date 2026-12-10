/* Included by the PSPLINK server, which runs in its own thread with the fault
 * context saved by PSPLINK. Read only the loaded program's text and the
 * stopped thread's stack. */
#ifndef PSP_SDK_CRASH_REPORT_H
#define PSP_SDK_CRASH_REPORT_H

struct CrashFrameLayout
{
	unsigned int size;
	unsigned int previousFp;
	unsigned int savedRa;
};

static int crashTextHasWord(unsigned int address)
{
	unsigned int base = (unsigned int)g_context.info.text_addr;
	return !(address & 3) && address >= base &&
		address - base < (g_context.info.text_size & ~3u);
}

/* Find a nearby Clang o32 frame setup. Require both saved registers and the
 * frame-pointer move so a stray stack adjustment cannot be used to unwind. */
static int crashFindFrame(unsigned int pc, struct CrashFrameLayout *frame)
{
	unsigned int at = pc;
	unsigned int scanned;
	for(scanned = 0; scanned < 128 && crashTextHasWord(at); ++scanned, at -= 4)
	{
		unsigned int word = *(const unsigned int *)at;
		if(word == 0x03e00008) /* jr ra */
			break;
		if((word >> 16) != 0x27bd || !(word & 0x8000))
			continue;
		frame->size = (unsigned int)(-(int)(short)word);
		frame->previousFp = frame->size;
		frame->savedRa = frame->size;
		int estab = 0;
		unsigned int pos;
		for(pos = at + 4; pos < pc && pos - at <= 48; pos += 4)
		{
			word = *(const unsigned int *)pos;
			if((word >> 16) == 0xafbe)
				frame->previousFp = word & 0xffff;
			if((word >> 16) == 0xafbf)
				frame->savedRa = word & 0xffff;
			if(word == 0x03a0f025 || word == 0x03a0f021)
				estab = 1;
		}
		return estab && frame->size >= 8 &&
			frame->previousFp <= frame->size - 4 && !(frame->previousFp & 3) &&
			(frame->savedRa == frame->size ||
			 (frame->savedRa <= frame->size - 4 && !(frame->savedRa & 3)));
	}
	return 0;
}

static int crashWrite(int fd, const char *line)
{
	unsigned int size = strlen(line);
	while(size)
	{
		int written = sceIoWrite(fd, line, size);
		if(written <= 0)
			return 0;
		line += written;
		size -= written;
	}
	return 1;
}

static void saveCpuCrash(const struct PsplinkContext *ctx)
{
	unsigned int trap = (ctx->regs.cause >> 2) & 31;
	if(ctx->regs.type != PSPLINK_EXTYPE_NORMAL || trap == 9)
		return;

	const char *path = "ms0:/PSP-SDK-crash.log";
	int fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0644);
	if(fd < 0)
	{
		printf("PSP crash: cannot open %s (0x%08X)\n", path, (unsigned int)fd);
		return;
	}

	char line[256];
	unsigned int base = (unsigned int)g_context.info.text_addr;
	unsigned int pc = ctx->regs.epc + ((ctx->regs.cause >> 31) ? 4 : 0);
	unsigned int fp = ctx->regs.r[30];
	unsigned int ra = ctx->regs.r[31];
	sprintf(line,
		"PSP CPU exception %u\nthread=0x%08X text=0x%08X\n"
		"epc=0x%08X cause=0x%08X badvaddr=0x%08X sp=0x%08X fp=0x%08X ra=0x%08X\n",
		trap, (unsigned int)ctx->thid, base,
		ctx->regs.epc, ctx->regs.cause, ctx->regs.badvaddr, ctx->regs.r[29], fp, ra);
	int ok = crashWrite(fd, line) && crashWrite(fd, "program=") &&
		crashWrite(fd, (const char *)g_context.argp) && crashWrite(fd, "\n");

	SceKernelThreadInfo thread;
	memset(&thread, 0, sizeof(thread));
	thread.size = sizeof(thread);
	int status = sceKernelReferThreadStatus(ctx->thid, &thread);
	unsigned int bottom = (unsigned int)thread.stack;
	unsigned int top = bottom + thread.stackSize;
	extern int g_userend;
	int validStack = status >= 0 && bottom >= 0x08800000u && top > bottom &&
		top <= (unsigned int)g_userend;

	unsigned int i;
	for(i = 0; ok && i < 32; ++i)
	{
		sprintf(line, "  #%u 0x%08X\n", i, pc);
		ok = crashWrite(fd, line);

		struct CrashFrameLayout frame;
		if(validStack && !(fp & 3) && fp >= bottom && fp <= top &&
			crashFindFrame(pc, &frame) && frame.size <= top - fp)
		{
			if(frame.savedRa < frame.size)
				ra = *(const unsigned int *)(fp + frame.savedRa);
			else if(i != 0)
				break;
			unsigned int parent = *(const unsigned int *)(fp + frame.previousFp);
			if(parent < fp + frame.size || parent > top)
				break;
			fp = parent;
		}
		else if(i != 0)
			break; /* A leaf can supply its live RA only for the first frame. */

		if(ra < 8 || !crashTextHasWord(ra - 8) || ra - 8 == pc)
			break;
		pc = ra - 8;
	}
	int closed = sceIoClose(fd);
	if(ok && closed >= 0)
		printf("PSP crash report saved to %s\n", path);
	else
		printf("PSP crash: report write failed for %s\n", path);
}

#endif
