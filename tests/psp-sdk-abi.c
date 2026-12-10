#include <stddef.h>
#include "psplink_sdk.h"

_Static_assert(sizeof(void *) == 4, "PSP pointers");
_Static_assert(sizeof(psp_module_info) == 52, "Loader descriptor");
_Static_assert(offsetof(psp_module_info, gp_value) == 32, "Module GP field");
_Static_assert(sizeof(SceKernelModuleInfo) == 96, "Module query result");
_Static_assert(offsetof(SceKernelModuleInfo, modname) == 68, "Module name offset");
_Static_assert(sizeof(struct DeviceDescriptor) == 18, "USB packed device descriptor");
_Static_assert(sizeof(struct EndpointDescriptor) == 7, "USB packed endpoint descriptor");
_Static_assert(sizeof(struct UsbdDeviceReq) == 40, "USB request");
_Static_assert(offsetof(struct UsbdDeviceReq, func) == 16, "Completion callback");
_Static_assert(offsetof(struct UsbdDeviceReq, arg) == 32, "Request user data");
_Static_assert(sizeof(PspIoDrv) == 20, "I/O driver descriptor");
_Static_assert(sizeof(PspIoDrvFuncs) == 88, "I/O driver callbacks");
_Static_assert(_Alignof(SceUidControlBlock) == 1, "Packed UID control block");
_Static_assert(sizeof(struct ConfigDescriptor) == 9, "USB configuration descriptor");
_Static_assert(sizeof(struct InterfaceDescriptor) == 9, "USB interface descriptor");
_Static_assert(sizeof(struct DeviceRequest) == 8, "USB control request");

/* ThreadManForKernel_2D69D086: the 2.00+ word is absent from the
 * public SceKernelThreadInfo, but required in the kernel debug form. */
#if defined(_PSP_FW_VERSION) && _PSP_FW_VERSION >= 200
_Static_assert(sizeof(SceKernelThreadKInfo) == 140, "Kernel thread debug result (2.00+)");
_Static_assert(offsetof(SceKernelThreadKInfo, unk3) == 104, "Firmware 2.00+ thread field");
_Static_assert(offsetof(SceKernelThreadKInfo, thContext) == 120, "Saved thread context");
_Static_assert(offsetof(SceKernelThreadKInfo, retAddr) == 128, "Syscall return PC");
_Static_assert(offsetof(SceKernelThreadKInfo, scContext) == 136, "Saved syscall context");
#else
_Static_assert(sizeof(SceKernelThreadKInfo) == 136, "Kernel thread debug result (1.50)");
_Static_assert(offsetof(SceKernelThreadKInfo, thContext) == 116, "Saved thread context (1.50)");
_Static_assert(offsetof(SceKernelThreadKInfo, retAddr) == 124, "Syscall return PC (1.50)");
_Static_assert(offsetof(SceKernelThreadKInfo, scContext) == 132, "Saved syscall context (1.50)");
#endif