/*
 * PSPLINK
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPLINK root for details.
 *
 * main.c - Main code for PSPLINK user module.
 *
 * Copyright (c) 2005 James F <tyranid@gmail.com>
 *
 */
#ifdef PSPLINK_PSP_SDK
#include "psplink_sdk.h"
#else
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspsdk.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "psplink_user.h"

void _apiHook0(void);
void apiHookRegisterUserDispatch(unsigned int *);

PSP_MODULE_INFO("PSPLINK_USER", 0, 1, 1);
#ifndef PSPLINK_PSP_SDK
PSP_MAIN_THREAD_PARAMS(0x20, 64, PSP_THREAD_ATTR_USER);
#endif
#ifndef PSPLINK_PSP_SDK
PSP_MAIN_THREAD_NAME("PsplinkUser");
#endif

int module_start(SceSize args, void *argp)
{
	apiHookRegisterUserDispatch((unsigned int *) _apiHook0);

	return 0;
}

int module_stop(SceSize args, void *argp)
{
	return 0;
}
