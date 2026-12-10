/* Poll without consuming controller input, including while USB is disconnected. */
#include "../platform/callbacks.h"
#ifdef PSPLINK_PSP_SDK
#include "psplink_sdk.h"
#else
#include <pspkernel.h>
#include <pspctrl.h>
#endif
#include "buttons.h"

void psplinkExitShell(void);

static int exit_buttons_thread(SceSize size, void *block)
{
    (void)size;
    (void)block;
    PsplinkExitButtons gesture = {0};
    for (;;) {
        SceCtrlData pad;
        unsigned int buttons = 0;
        if (sceCtrlPeekBufferPositive(&pad, 1) > 0) buttons = pad.Buttons;
        if (psplinkExitButtonsUpdate(&gesture, buttons, sceKernelGetSystemTimeLow())) {
            /* ExitVSH bypasses the ExitGame hook that normally restarts PSPLINK.
             * If the firmware returns, release/repress permits another attempt. */
            psplinkExitShell();
        }
        sceKernelDelayThread(50000);
    }
}
PSPLINK_DECLARE_CALLBACK(exit_buttons_thread);

int psplinkStartExitButtons(void)
{
    SceUID thread = sceKernelCreateThread("PSPLINKExitButtons",
        PSPLINK_FIRMWARE_FUNC(exit_buttons_thread), 16, 4096, 0, NULL);
    if (thread < 0) return thread;
    int status = sceKernelStartThread(thread, 0, NULL);
    if (status < 0) sceKernelDeleteThread(thread);
    return status;
}
