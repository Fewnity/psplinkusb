/* User tools own their main thread, without a PSPDEV/newlib startup library. */
#include "psplink_sdk.h"
#include "../callbacks.h"
extern int main(int argc, char **argv);
static SceUID main_thread_id = -1;

static int psplinkUserMainThread(SceSize size, void *block)
{
    char *argv[64];
    char *at = block, *end = at + size;
    int argc = 0;
    while (at < end && argc < 63) {
        argv[argc++] = at;
        while (at < end && *at) ++at;
        if (at == end) return -1;
        ++at;
    }
    argv[argc] = NULL;
    int status = main(argc, argv);
    main_thread_id = -1;
    sceKernelExitDeleteThread(status);
    return status;
}
PSPLINK_DECLARE_CALLBACK(psplinkUserMainThread);

int module_start(SceSize size, void *block)
{
    if (main_thread_id >= 0) return -1;
    main_thread_id = sceKernelCreateThread("PSPLINKTool",
        PSPLINK_FIRMWARE_FUNC(psplinkUserMainThread), 32, 64 * 1024,
        PSP_THREAD_ATTR_USER, NULL);
    if (main_thread_id < 0) return main_thread_id;
    int status = sceKernelStartThread(main_thread_id, size, block);
    if (status < 0) { sceKernelDeleteThread(main_thread_id); main_thread_id = -1; }
    return status;
}
int module_stop(SceSize size, void *block)
{
    (void)size; (void)block;
    if (main_thread_id >= 0) sceKernelTerminateDeleteThread(main_thread_id);
    main_thread_id = -1;
    return 0;
}
