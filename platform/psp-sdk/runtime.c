/* Native runtime glue: formatting stays in the SDK's Clang ABI. */
#include "psplink_sdk.h"

int __psp_errno;

int fdprintf(int fd, const char *format, ...)
{
    va_list args, measure;
    va_start(args, format);
    va_copy(measure, args);
    int count = vsnprintf(NULL, 0, format, measure);
    va_end(measure);
    if (count < 0 || count == __INT_MAX__) { va_end(args); return -1; }
    char buffer[count + 1];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    int sent = 0;
    while (sent < count) {
        int result = sceIoWrite(fd, buffer + sent, count - sent);
        if (result <= 0) return result < 0 ? result : sent;
        sent += result;
    }
    return sent;
}

/* Firmware prnt consumes a PSPDEV va_list. Format locally before invoking
 * PSPLINK's character callback so no compiler va_list crosses a firmware ABI. */
void prnt(prnt_callback callback, void *context, const char *format, va_list args)
{
    va_list measure;
    va_copy(measure, args);
    int count = vsnprintf(NULL, 0, format, measure);
    va_end(measure);
    if (count < 0 || count == __INT_MAX__) return;
    char buffer[count + 1];
    vsnprintf(buffer, sizeof(buffer), format, args);
    callback(context, 0x200);
    for (int i = 0; i < count; ++i) callback(context, (unsigned char)buffer[i]);
    callback(context, 0x201);
}
