/* PSPLINK kernel interfaces not yet declared by PSP-SDK.
 * Declarations adapted from open-source PSPSDK revision
 * 3646c980a221f55042d50ea970e01299173a4483, BSD 3-Clause.
 * Copyright (c) 2005 Marcus R. Brown, James Forshaw, John Kelley.
 * Copyright (c) 2005 Jesper Svennevid. Copyright (c) 2006 James F.
 * See PSPSDK-LICENSE. Existing user APIs come from PSP-SDK itself.
 */
#ifndef PSPLINK_NATIVE_SDK_H
#define PSPLINK_NATIVE_SDK_H
#include <kernel.h>
#include <ctrlsvc.h>
#include <displaysvc.h>
#include <usb.h>
#include <umddisc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdint.h>

#define FIO_SO_ISDIR(m) (((m) & FIO_SO_IFMT) == FIO_SO_IFDIR)
#define FIO_S_ISDIR(m) (((m) & FIO_S_IFMT) == FIO_S_IFDIR)
#define PSP_USBBUS_DRIVERNAME "USBBusDriver"
#define PSP_USB_ACTIVATED 0x200
#define PSP_USB_CABLE_CONNECTED 0x020
#define PSP_USB_CONNECTION_ESTABLISHED 0x002
#define sceDisplayGetFrameBufferInternal sceDisplay_driver_5B5AEFAD

typedef uint8_t u8;

typedef uint16_t u16;

typedef uint32_t u32;

typedef uint64_t u64;

typedef int32_t s32;

typedef int64_t s64;

typedef volatile uint8_t vu8;

typedef volatile uint16_t vu16;

typedef volatile uint32_t vu32;

static __inline__ u8 _lb(u32 addr) { return *(vu8 *)addr; };

static __inline__ u16 _lh(u32 addr) { return *(vu16 *)addr; };

static __inline__ u32 _lw(u32 addr) { return *(vu32 *)addr; };

static __inline__ void _sb(u8 val, u32 addr) { *(vu8 *)addr = val; };

static __inline__ void _sh(u16 val, u32 addr) { *(vu16 *)addr = val; };

static __inline__ void _sw(u32 val, u32 addr) { *(vu32 *)addr = val; };

void pspDebugScreenInit(void);

void pspDebugScreenPrintf(const char *fmt, ...) __attribute__((format(printf,1,2)));

typedef int (*PspDebugPrintHandler)(const char *data, int len);

typedef int (*PspDebugInputHandler)(char *data, int len);

int sceDisplay_driver_5B5AEFAD(int pri, void **topaddr, int *bufferwidth, int *pixelformat, int *sync);

enum PspDisplayPixelFormats {
 PSP_DISPLAY_PIXEL_FORMAT_565 = 0,
 PSP_DISPLAY_PIXEL_FORMAT_5551,
 PSP_DISPLAY_PIXEL_FORMAT_4444,
 PSP_DISPLAY_PIXEL_FORMAT_8888
};

int sceKernelRegisterDefaultExceptionHandler(void *func);

int sceKernelReleaseIntrHandler(int intno);

int sceKernelEnableIntr(int intno);

int sceKernelDisableIntr(int intno);

int sceKernelIsIntrContext(void);

extern const char* PspInterruptNames[67];

int sceKernelReleaseSubIntrHandler(int intno, int no);

int sceKernelEnableSubIntr(int intno, int no);

int sceKernelDisableSubIntr(int intno, int no);

typedef struct tag_IntrHandlerOptionParam{
 int size;
 u32 entry;
 u32 common;
 u32 gp;
 u16 intr_code;
 u16 sub_count;
 u16 intr_level;
 u16 enabled;
 u32 calls;
 u32 field_1C;
 u32 total_clock_lo;
 u32 total_clock_hi;
 u32 min_clock_lo;
 u32 min_clock_hi;
 u32 max_clock_lo;
 u32 max_clock_hi;
} PspIntrHandlerOptionParam;

int QueryIntrHandlerInfo(SceUID intr_code, SceUID sub_intr_code, PspIntrHandlerOptionParam *data);

enum IOAccessModes
{
 FIO_S_IFMT = 0xF000,
 FIO_S_IFLNK = 0x4000,
 FIO_S_IFDIR = 0x1000,
 FIO_S_IFREG = 0x2000,
 FIO_S_ISUID = 0x0800,
 FIO_S_ISGID = 0x0400,
 FIO_S_ISVTX = 0x0200,
 FIO_S_IRWXU = 0x01C0,
 FIO_S_IRUSR = 0x0100,
 FIO_S_IWUSR = 0x0080,
 FIO_S_IXUSR = 0x0040,
 FIO_S_IRWXG = 0x0038,
 FIO_S_IRGRP = 0x0020,
 FIO_S_IWGRP = 0x0010,
 FIO_S_IXGRP = 0x0008,
 FIO_S_IRWXO = 0x0007,
 FIO_S_IROTH = 0x0004,
 FIO_S_IWOTH = 0x0002,
 FIO_S_IXOTH = 0x0001,
};

enum IOFileModes
{
 FIO_SO_IFMT = 0x0038,
 FIO_SO_IFLNK = 0x0008,
 FIO_SO_IFDIR = 0x0010,
 FIO_SO_IFREG = 0x0020,
 FIO_SO_IROTH = 0x0004,
 FIO_SO_IWOTH = 0x0002,
 FIO_SO_IXOTH = 0x0001,
};

enum IoAssignPerms
{
 IOASSIGN_RDWR = 0,
 IOASSIGN_RDONLY = 1
};

int sceIoAssign(const char *dev1, const char *dev2, const char *dev3, int mode, void* unk1, long unk2);

int sceIoUnassign(const char *dev);

struct PspIoDrv;

typedef struct PspIoDrvArg
{
 struct PspIoDrv *drv;
 void *arg;
 SceSize user_fd_count;
} PspIoDrvArg;

typedef struct SceIoCwd {
    struct SceIoCwd *next;
    char *path_name;
    PspIoDrvArg *drv;
    void *cwd_private;
    int ref_count;
} SceIoCwd;

typedef struct PspIoDrvFileArg
{
 u32 flags;
 u32 fs_num;
 PspIoDrvArg *drv;
 u32 dev_attr;
 void *arg;
 SceIoCwd *cwd;
 s64 file_pos;
 SceUID thread_id;
 u32 unk;
 SceUID uid;
 SceUID open_thread_id;
 u8 is_user_mode;
 u8 is_power_locked;
 u8 unk2;
 u8 async_priority;
 SceUID async_thread_id;
 SceUID async_sema;
 SceUID async_event_flag;
 SceUID async_callback;
 void * async_callback_argp;
 u32 unused;
 u32 k1;
 s64 async_return;
 s32 async_args[6];
 u32 async_cmd;
 u32 user_level;
 u32 hook[3];
 u32 unk3;
 char *new_path;
 SceSize return_addr;
} PspIoDrvFileArg;

typedef struct PspIoDrvFuncs
{
 int (*IoInit)(PspIoDrvArg* arg);
 int (*IoExit)(PspIoDrvArg* arg);
 int (*IoOpen)(PspIoDrvFileArg *arg, char *file, int flags, SceMode mode);
 int (*IoClose)(PspIoDrvFileArg *arg);
 int (*IoRead)(PspIoDrvFileArg *arg, char *data, int len);
 int (*IoWrite)(PspIoDrvFileArg *arg, const char *data, int len);
 SceOff (*IoLseek)(PspIoDrvFileArg *arg, SceOff ofs, int whence);
 int (*IoIoctl)(PspIoDrvFileArg *arg, unsigned int cmd, void *indata, int inlen, void *outdata, int outlen);
 int (*IoRemove)(PspIoDrvFileArg *arg, const char *name);
 int (*IoMkdir)(PspIoDrvFileArg *arg, const char *name, SceMode mode);
 int (*IoRmdir)(PspIoDrvFileArg *arg, const char *name);
 int (*IoDopen)(PspIoDrvFileArg *arg, const char *dirname);
 int (*IoDclose)(PspIoDrvFileArg *arg);
 int (*IoDread)(PspIoDrvFileArg *arg, SceIoDirent *dir);
 int (*IoGetstat)(PspIoDrvFileArg *arg, const char *file, SceIoStat *stat);
 int (*IoChstat)(PspIoDrvFileArg *arg, const char *file, SceIoStat *stat, int bits);
 int (*IoRename)(PspIoDrvFileArg *arg, const char *oldname, const char *newname);
 int (*IoChdir)(PspIoDrvFileArg *arg, const char *dir);
 int (*IoMount)(PspIoDrvFileArg *arg);
 int (*IoUmount)(PspIoDrvFileArg *arg);
 int (*IoDevctl)(PspIoDrvFileArg *arg, const char *devname, unsigned int cmd, void *indata, int inlen, void *outdata, int outlen);
 int (*IoUnk21)(PspIoDrvFileArg *arg);
} PspIoDrvFuncs;

typedef struct PspIoDrv
{
 const char *name;
 u32 dev_type;
 u32 size;
 const char *name2;
 PspIoDrvFuncs *funcs;
} PspIoDrv;

int sceIoAddDrv(PspIoDrv *drv);

int sceIoDelDrv(const char *drv_name);

int sceIoReopen(const char *file, int flags, SceMode mode, SceUID fd);

int sceIoGetThreadCwd(SceUID uid, char *dir, int len);

typedef void (*PspDebugPutChar)(unsigned short* args, unsigned int ch);

void sceKernelRegisterDebugPutchar(PspDebugPutChar func);

void Kprintf(const char *format, ...) __attribute__((format(printf, 1, 2)));

typedef struct SceKernelLoadExecParam {
 SceSize size;
 SceSize args;
 void * argp;
 const char * key;
} SceKernelLoadExecParam;

int sceKernelLoadExec(const char *file, SceKernelLoadExecParam *param);

int sceKernelSelfStopUnloadModule(int unknown, SceSize argsize, void *argp);

int sceKernelDevkitVersion(void);

typedef struct SceKernelSysClock {
 SceUInt32 low;
 SceUInt32 hi;
} SceKernelSysClock;

enum PspThreadAttributes
{
 PSP_THREAD_ATTR_VFPU = 0x00004000,
 PSP_THREAD_ATTR_USER = 0x80000000,
 PSP_THREAD_ATTR_USBWLAN = 0xa0000000,
 PSP_THREAD_ATTR_VSH = 0xc0000000,
 PSP_THREAD_ATTR_NO_FILLSTACK = 0x00100000,
 PSP_THREAD_ATTR_CLEAR_STACK = 0x00200000,
};

typedef struct SceKernelThreadInfo {
 SceSize size;
 char name[32];
 SceUInt attr;
 int status;
 SceKernelThreadEntry entry;
 void * stack;
 int stackSize;
 void * gpReg;
 int initPriority;
 int currentPriority;
 int waitType;
 SceUID waitId;
 int wakeupCount;
 int exitStatus;
 SceKernelSysClock runClocks;
 SceUInt intrPreemptCount;
 SceUInt threadPreemptCount;
 SceUInt releaseCount;
} SceKernelThreadInfo;

enum PspThreadStatus
{
 PSP_THREAD_RUNNING = 1,
 PSP_THREAD_READY = 2,
 PSP_THREAD_WAITING = 4,
 PSP_THREAD_SUSPEND = 8,
 PSP_THREAD_STOPPED = 16,
 PSP_THREAD_KILLED = 32,
};

int sceKernelGetThreadStackFreeSize(SceUID thid);

int sceKernelReferThreadStatus(SceUID thid, SceKernelThreadInfo *info);

typedef struct SceKernelSemaInfo {
 SceSize size;
 char name[32];
 SceUInt attr;
 int initCount;
 int currentCount;
 int maxCount;
 int numWaitThreads;
} SceKernelSemaInfo;

int sceKernelReferSemaStatus(SceUID semaid, SceKernelSemaInfo *info);

enum PspEventFlagWaitTypes
{
 PSP_EVENT_WAITAND = 0,
 PSP_EVENT_WAITOR = 1,
 PSP_EVENT_WAITCLEAR = 0x20
};

typedef struct SceKernelMbxOptParam {
 SceSize size;
} SceKernelMbxOptParam;

typedef struct SceKernelMbxInfo {
 SceSize size;
 char name[32];
 SceUInt attr;
 int numWaitThreads;
 int numMessages;
 void *firstMessage;
} SceKernelMbxInfo;

typedef struct SceKernelMsgPacket {
 struct SceKernelMsgPacket *next;
 SceUChar msgPriority;
 SceUChar dummy[3];
} SceKernelMsgPacket;

SceUID sceKernelCreateMbx(const char *name, SceUInt attr, SceKernelMbxOptParam *option);

int sceKernelDeleteMbx(SceUID mbxid);

int sceKernelSendMbx(SceUID mbxid, void *message);

int sceKernelReceiveMbx(SceUID mbxid, void **pmessage, SceUInt *timeout);

int sceKernelCancelReceiveMbx(SceUID mbxid, int *pnum);

int sceKernelReferMbxStatus(SceUID mbxid, SceKernelMbxInfo *info);

typedef struct SceKernelCallbackInfo {
 SceSize size;
 char name[32];
 SceUID threadId;
 SceKernelCallbackFunction callback;
 void * common;
 int notifyCount;
 int notifyArg;
} SceKernelCallbackInfo;

int sceKernelReferCallbackStatus(SceUID cb, SceKernelCallbackInfo *status);

typedef enum SceKernelIdListType
{
 SCE_KERNEL_TMID_Thread = 1,
 SCE_KERNEL_TMID_Semaphore = 2,
 SCE_KERNEL_TMID_EventFlag = 3,
 SCE_KERNEL_TMID_Mbox = 4,
 SCE_KERNEL_TMID_Vpl = 5,
 SCE_KERNEL_TMID_Fpl = 6,
 SCE_KERNEL_TMID_Mpipe = 7,
 SCE_KERNEL_TMID_Callback = 8,
 SCE_KERNEL_TMID_ThreadEventHandler = 9,
 SCE_KERNEL_TMID_Alarm = 10,
 SCE_KERNEL_TMID_VTimer = 11,
 SCE_KERNEL_TMID_SleepThread = 64,
 SCE_KERNEL_TMID_DelayThread = 65,
 SCE_KERNEL_TMID_SuspendThread = 66,
 SCE_KERNEL_TMID_DormantThread = 67,
} SceKernelIdListType;

int sceKernelGetThreadmanIdList(SceKernelIdListType type, SceUID *readbuf, int readbufsize, int *idcount);

typedef struct SceKernelSystemStatus {
 SceSize size;
 SceUInt status;
 SceKernelSysClock idleClocks;
 SceUInt comesOutOfIdleCount;
 SceUInt threadSwitchCount;
 SceUInt vfpuSwitchCount;
} SceKernelSystemStatus;

int sceKernelReferSystemStatus(SceKernelSystemStatus *status);

int sceKernelDeleteMsgPipe(SceUID uid);

typedef struct SceKernelMppInfo {
 SceSize size;
 char name[32];
 SceUInt attr;
 int bufSize;
 int freeSize;
 int numSendWaitThreads;
 int numReceiveWaitThreads;
} SceKernelMppInfo;

int sceKernelReferMsgPipeStatus(SceUID uid, SceKernelMppInfo *info);

int sceKernelDeleteVpl(SceUID uid);

typedef struct SceKernelVplInfo {
 SceSize size;
 char name[32];
 SceUInt attr;
 int poolSize;
 int freeSize;
 int numWaitThreads;
} SceKernelVplInfo;

int sceKernelReferVplStatus(SceUID uid, SceKernelVplInfo *info);

int sceKernelDeleteVTimer(SceUID uid);

typedef SceUInt (*SceKernelVTimerHandler)(SceUID uid, SceKernelSysClock *schedule, SceKernelSysClock *current, void *common);

typedef struct SceKernelVTimerInfo {
 SceSize size;
 char name[32];
 int active;
 SceKernelSysClock base;
 SceKernelSysClock current;
 SceKernelSysClock schedule;
 SceKernelVTimerHandler handler;
 void * common;
} SceKernelVTimerInfo;

int sceKernelReferVTimerStatus(SceUID uid, SceKernelVTimerInfo *info);

typedef int (*SceKernelThreadEventHandler)(int mask, SceUID thid, void *common);

typedef struct SceKernelThreadEventHandlerInfo {
 SceSize size;
 char name[32];
 SceUID threadId;
 int mask;
 SceKernelThreadEventHandler handler;
 void * common;
} SceKernelThreadEventHandlerInfo;

enum ThreadEventIds
{
 THREADEVENT_ALL = 0xFFFFFFFF,
 THREADEVENT_KERN = 0xFFFFFFF8,
 THREADEVENT_USER = 0xFFFFFFF0,
 THREADEVENT_CURRENT = 0
};

enum ThreadEvents
{
 THREAD_CREATE = 1,
 THREAD_START = 2,
 THREAD_EXIT = 4,
 THREAD_DELETE = 8,
};

SceUID sceKernelRegisterThreadEventHandler(const char *name, SceUID threadID, int mask, SceKernelThreadEventHandler handler, void *common);

int sceKernelReleaseThreadEventHandler(SceUID uid);

int sceKernelReferThreadEventHandlerStatus(SceUID uid, SceKernelThreadEventHandlerInfo *info);

enum PspKernelErrorCodes
{
 SCE_KERNEL_ERROR_ERROR = 0x80020001,
 SCE_KERNEL_ERROR_NOTIMP = 0x80020002,
 SCE_KERNEL_ERROR_ILLEGAL_EXPCODE = 0x80020032,
 SCE_KERNEL_ERROR_EXPHANDLER_NOUSE = 0x80020033,
 SCE_KERNEL_ERROR_EXPHANDLER_USED = 0x80020034,
 SCE_KERNEL_ERROR_SYCALLTABLE_NOUSED = 0x80020035,
 SCE_KERNEL_ERROR_SYCALLTABLE_USED = 0x80020036,
 SCE_KERNEL_ERROR_ILLEGAL_SYSCALLTABLE = 0x80020037,
 SCE_KERNEL_ERROR_ILLEGAL_PRIMARY_SYSCALL_NUMBER = 0x80020038,
 SCE_KERNEL_ERROR_PRIMARY_SYSCALL_NUMBER_INUSE = 0x80020039,
 SCE_KERNEL_ERROR_ILLEGAL_INTRCODE = 0x80020065,
 SCE_KERNEL_ERROR_CPUDI = 0x80020066,
 SCE_KERNEL_ERROR_FOUND_HANDLER = 0x80020067,
 SCE_KERNEL_ERROR_NOTFOUND_HANDLER = 0x80020068,
 SCE_KERNEL_ERROR_ILLEGAL_INTRLEVEL = 0x80020069,
 SCE_KERNEL_ERROR_ILLEGAL_ADDRESS = 0x8002006a,
 SCE_KERNEL_ERROR_ILLEGAL_INTRPARAM = 0x8002006b,
 SCE_KERNEL_ERROR_ILLEGAL_STACK_ADDRESS = 0x8002006c,
 SCE_KERNEL_ERROR_ALREADY_STACK_SET = 0x8002006d,
 SCE_KERNEL_ERROR_NO_TIMER = 0x80020096,
 SCE_KERNEL_ERROR_ILLEGAL_TIMERID = 0x80020097,
 SCE_KERNEL_ERROR_ILLEGAL_SOURCE = 0x80020098,
 SCE_KERNEL_ERROR_ILLEGAL_PRESCALE = 0x80020099,
 SCE_KERNEL_ERROR_TIMER_BUSY = 0x8002009a,
 SCE_KERNEL_ERROR_TIMER_NOT_SETUP = 0x8002009b,
 SCE_KERNEL_ERROR_TIMER_NOT_INUSE = 0x8002009c,
 SCE_KERNEL_ERROR_UNIT_USED = 0x800200a0,
 SCE_KERNEL_ERROR_UNIT_NOUSE = 0x800200a1,
 SCE_KERNEL_ERROR_NO_ROMDIR = 0x800200a2,
 SCE_KERNEL_ERROR_IDTYPE_EXIST = 0x800200c8,
 SCE_KERNEL_ERROR_IDTYPE_NOT_EXIST = 0x800200c9,
 SCE_KERNEL_ERROR_IDTYPE_NOT_EMPTY = 0x800200ca,
 SCE_KERNEL_ERROR_UNKNOWN_UID = 0x800200cb,
 SCE_KERNEL_ERROR_UNMATCH_UID_TYPE = 0x800200cc,
 SCE_KERNEL_ERROR_ID_NOT_EXIST = 0x800200cd,
 SCE_KERNEL_ERROR_NOT_FOUND_UIDFUNC = 0x800200ce,
 SCE_KERNEL_ERROR_UID_ALREADY_HOLDER = 0x800200cf,
 SCE_KERNEL_ERROR_UID_NOT_HOLDER = 0x800200d0,
 SCE_KERNEL_ERROR_ILLEGAL_PERM = 0x800200d1,
 SCE_KERNEL_ERROR_ILLEGAL_ADDR = 0x800200d3,
 SCE_KERNEL_ERROR_OUT_OF_RANGE = 0x800200d4,
 SCE_KERNEL_ERROR_MEM_RANGE_OVERLAP = 0x800200d5,
 SCE_KERNEL_ERROR_ILLEGAL_PARTITION = 0x800200d6,
 SCE_KERNEL_ERROR_PARTITION_INUSE = 0x800200d7,
 SCE_KERNEL_ERROR_ILLEGAL_MEMBLOCKTYPE = 0x800200d8,
 SCE_KERNEL_ERROR_MEMBLOCK_ALLOC_FAILED = 0x800200d9,
 SCE_KERNEL_ERROR_MEMBLOCK_RESIZE_LOCKED = 0x800200da,
 SCE_KERNEL_ERROR_MEMBLOCK_RESIZE_FAILED = 0x800200db,
 SCE_KERNEL_ERROR_HEAPBLOCK_ALLOC_FAILED = 0x800200dc,
 SCE_KERNEL_ERROR_HEAP_ALLOC_FAILED = 0x800200dd,
 SCE_KERNEL_ERROR_ILLEGAL_CHUNK_ID = 0x800200de,
 SCE_KERNEL_ERROR_NOCHUNK = 0x800200df,
 SCE_KERNEL_ERROR_NO_FREECHUNK = 0x800200e0,
 SCE_KERNEL_ERROR_LINKERR = 0x8002012c,
 SCE_KERNEL_ERROR_UNKNOWN_MODULE = 0x8002012e,
 SCE_KERNEL_ERROR_MEMINUSE = 0x80020131,
 SCE_KERNEL_ERROR_PARTITION_MISMATCH = 0x80020132,
 SCE_KERNEL_ERROR_ALREADY_STARTED = 0x80020133,
 SCE_KERNEL_ERROR_NOT_STARTED = 0x80020134,
 SCE_KERNEL_ERROR_ALREADY_STOPPED = 0x80020135,
 SCE_KERNEL_ERROR_CAN_NOT_STOP = 0x80020136,
 SCE_KERNEL_ERROR_NOT_STOPPED = 0x80020137,
 SCE_KERNEL_ERROR_NOT_REMOVABLE = 0x80020138,
 SCE_KERNEL_ERROR_EXCLUSIVE_LOAD = 0x80020139,
 SCE_KERNEL_ERROR_LIBRARY_NOT_YET_LINKED = 0x8002013a,
 SCE_KERNEL_ERROR_LIBRARY_FOUND = 0x8002013b,
 SCE_KERNEL_ERROR_LIBRARY_NOTFOUND = 0x8002013c,
 SCE_KERNEL_ERROR_ILLEGAL_LIBRARY = 0x8002013d,
 SCE_KERNEL_ERROR_LIBRARY_INUSE = 0x8002013e,
 SCE_KERNEL_ERROR_ALREADY_STOPPING = 0x8002013f,
 SCE_KERNEL_ERROR_ILLEGAL_OFFSET = 0x80020140,
 SCE_KERNEL_ERROR_ILLEGAL_POSITION = 0x80020141,
 SCE_KERNEL_ERROR_ILLEGAL_ACCESS = 0x80020142,
 SCE_KERNEL_ERROR_ILLEGAL_FLAG = 0x80020144,
 SCE_KERNEL_ERROR_CANNOT_GET_MODULELIST = 0x80020145,
 SCE_KERNEL_ERROR_PROHIBIT_LOADMODULE_DEVICE = 0x80020146,
 SCE_KERNEL_ERROR_PROHIBIT_LOADEXEC_DEVICE = 0x80020147,
 SCE_KERNEL_ERROR_UNSUPPORTED_PRX_TYPE = 0x80020148,
 SCE_KERNEL_ERROR_ILLEGAL_PERM_CALL = 0x80020149,
 SCE_KERNEL_ERROR_CANNOT_GET_MODULE_INFORMATION = 0x8002014a,
 SCE_KERNEL_ERROR_ILLEGAL_LOADEXEC_BUFFER = 0x8002014b,
 SCE_KERNEL_ERROR_ILLEGAL_LOADEXEC_FILENAME = 0x8002014c,
 SCE_KERNEL_ERROR_NO_EXIT_CALLBACK = 0x8002014d,
 SCE_KERNEL_ERROR_ILLEGAL_ATTR = 0x80020191,
 SCE_KERNEL_ERROR_ILLEGAL_ENTRY = 0x80020192,
 SCE_KERNEL_ERROR_ILLEGAL_PRIORITY = 0x80020193,
 SCE_KERNEL_ERROR_ILLEGAL_STACK_SIZE = 0x80020194,
 SCE_KERNEL_ERROR_ILLEGAL_MODE = 0x80020195,
 SCE_KERNEL_ERROR_ILLEGAL_MASK = 0x80020196,
 SCE_KERNEL_ERROR_ILLEGAL_THID = 0x80020197,
 SCE_KERNEL_ERROR_UNKNOWN_THID = 0x80020198,
 SCE_KERNEL_ERROR_UNKNOWN_SEMID = 0x80020199,
 SCE_KERNEL_ERROR_UNKNOWN_EVFID = 0x8002019a,
 SCE_KERNEL_ERROR_UNKNOWN_MBXID = 0x8002019b,
 SCE_KERNEL_ERROR_UNKNOWN_VPLID = 0x8002019c,
 SCE_KERNEL_ERROR_UNKNOWN_FPLID = 0x8002019d,
 SCE_KERNEL_ERROR_UNKNOWN_MPPID = 0x8002019e,
 SCE_KERNEL_ERROR_UNKNOWN_ALMID = 0x8002019f,
 SCE_KERNEL_ERROR_DORMANT = 0x800201a2,
 SCE_KERNEL_ERROR_SUSPEND = 0x800201a3,
 SCE_KERNEL_ERROR_NOT_DORMANT = 0x800201a4,
 SCE_KERNEL_ERROR_NOT_SUSPEND = 0x800201a5,
 SCE_KERNEL_ERROR_CAN_NOT_WAIT = 0x800201a7,
 SCE_KERNEL_ERROR_RELEASE_WAIT = 0x800201aa,
 SCE_KERNEL_ERROR_NOTIFY_CALLBACK = 0x800201ab,
 SCE_KERNEL_ERROR_THREAD_TERMINATED = 0x800201ac,
 SCE_KERNEL_ERROR_EVF_MULTI = 0x800201b0,
 SCE_KERNEL_ERROR_EVF_ILPAT = 0x800201b1,
 SCE_KERNEL_ERROR_MBOX_NOMSG = 0x800201b2,
 SCE_KERNEL_ERROR_MPP_FULL = 0x800201b3,
 SCE_KERNEL_ERROR_MPP_EMPTY = 0x800201b4,
 SCE_KERNEL_ERROR_WAIT_DELETE = 0x800201b5,
 SCE_KERNEL_ERROR_ILLEGAL_MEMBLOCK = 0x800201b6,
 SCE_KERNEL_ERROR_ILLEGAL_MEMSIZE = 0x800201b7,
 SCE_KERNEL_ERROR_ILLEGAL_SPADADDR = 0x800201b8,
 SCE_KERNEL_ERROR_SPAD_INUSE = 0x800201b9,
 SCE_KERNEL_ERROR_SPAD_NOT_INUSE = 0x800201ba,
 SCE_KERNEL_ERROR_ILLEGAL_TYPE = 0x800201bb,
 SCE_KERNEL_ERROR_ILLEGAL_SIZE = 0x800201bc,
 SCE_KERNEL_ERROR_ILLEGAL_COUNT = 0x800201bd,
 SCE_KERNEL_ERROR_UNKNOWN_VTID = 0x800201be,
 SCE_KERNEL_ERROR_ILLEGAL_VTID = 0x800201bf,
 SCE_KERNEL_ERROR_ILLEGAL_KTLSID = 0x800201c0,
 SCE_KERNEL_ERROR_KTLS_FULL = 0x800201c1,
 SCE_KERNEL_ERROR_KTLS_BUSY = 0x800201c2,
 SCE_KERNEL_ERROR_PM_INVALID_PRIORITY = 0x80020258,
 SCE_KERNEL_ERROR_PM_INVALID_DEVNAME = 0x80020259,
 SCE_KERNEL_ERROR_PM_UNKNOWN_DEVNAME = 0x8002025a,
 SCE_KERNEL_ERROR_PM_PMINFO_REGISTERED = 0x8002025b,
 SCE_KERNEL_ERROR_PM_PMINFO_UNREGISTERED = 0x8002025c,
 SCE_KERNEL_ERROR_PM_INVALID_MAJOR_STATE = 0x8002025d,
 SCE_KERNEL_ERROR_PM_INVALID_REQUEST = 0x8002025e,
 SCE_KERNEL_ERROR_PM_UNKNOWN_REQUEST = 0x8002025f,
 SCE_KERNEL_ERROR_PM_INVALID_UNIT = 0x80020260,
 SCE_KERNEL_ERROR_PM_CANNOT_CANCEL = 0x80020261,
 SCE_KERNEL_ERROR_PM_INVALID_PMINFO = 0x80020262,
 SCE_KERNEL_ERROR_PM_INVALID_ARGUMENT = 0x80020263,
 SCE_KERNEL_ERROR_PM_ALREADY_TARGET_PWRSTATE = 0x80020264,
 SCE_KERNEL_ERROR_PM_CHANGE_PWRSTATE_FAILED = 0x80020265,
 SCE_KERNEL_ERROR_PM_CANNOT_CHANGE_DEVPWR_STATE = 0x80020266,
 SCE_KERNEL_ERROR_PM_NO_SUPPORT_DEVPWR_STATE = 0x80020267,
 SCE_KERNEL_ERROR_DMAC_REQUEST_FAILED = 0x800202bc,
 SCE_KERNEL_ERROR_DMAC_REQUEST_DENIED = 0x800202bd,
 SCE_KERNEL_ERROR_DMAC_OP_QUEUED = 0x800202be,
 SCE_KERNEL_ERROR_DMAC_OP_NOT_QUEUED = 0x800202bf,
 SCE_KERNEL_ERROR_DMAC_OP_RUNNING = 0x800202c0,
 SCE_KERNEL_ERROR_DMAC_OP_NOT_ASSIGNED = 0x800202c1,
 SCE_KERNEL_ERROR_DMAC_OP_TIMEOUT = 0x800202c2,
 SCE_KERNEL_ERROR_DMAC_OP_FREED = 0x800202c3,
 SCE_KERNEL_ERROR_DMAC_OP_USED = 0x800202c4,
 SCE_KERNEL_ERROR_DMAC_OP_EMPTY = 0x800202c5,
 SCE_KERNEL_ERROR_DMAC_OP_ABORTED = 0x800202c6,
 SCE_KERNEL_ERROR_DMAC_OP_ERROR = 0x800202c7,
 SCE_KERNEL_ERROR_DMAC_CHANNEL_RESERVED = 0x800202c8,
 SCE_KERNEL_ERROR_DMAC_CHANNEL_EXCLUDED = 0x800202c9,
 SCE_KERNEL_ERROR_DMAC_PRIVILEGE_ADDRESS = 0x800202ca,
 SCE_KERNEL_ERROR_DMAC_NO_ENOUGHSPACE = 0x800202cb,
 SCE_KERNEL_ERROR_DMAC_CHANNEL_NOT_ASSIGNED = 0x800202cc,
 SCE_KERNEL_ERROR_DMAC_CHILD_OPERATION = 0x800202cd,
 SCE_KERNEL_ERROR_DMAC_TOO_MUCH_SIZE = 0x800202ce,
 SCE_KERNEL_ERROR_DMAC_INVALID_ARGUMENT = 0x800202cf,
 SCE_KERNEL_ERROR_MFILE = 0x80020320,
 SCE_KERNEL_ERROR_NODEV = 0x80020321,
 SCE_KERNEL_ERROR_XDEV = 0x80020322,
 SCE_KERNEL_ERROR_INVAL = 0x80020324,
 SCE_KERNEL_ERROR_UNSUP = 0x80020325,
 SCE_KERNEL_ERROR_ALIAS_USED = 0x80020326,
 SCE_KERNEL_ERROR_CANNOT_MOUNT = 0x80020327,
 SCE_KERNEL_ERROR_DRIVER_DELETED = 0x80020328,
 SCE_KERNEL_ERROR_ASYNC_BUSY = 0x80020329,
 SCE_KERNEL_ERROR_NOASYNC = 0x8002032a,
 SCE_KERNEL_ERROR_REGDEV = 0x8002032b,
 SCE_KERNEL_ERROR_NOCWD = 0x8002032c,
 SCE_KERNEL_ERROR_NAMETOOLONG = 0x8002032d,
 SCE_KERNEL_ERROR_NXIO = 0x800203e8,
 SCE_KERNEL_ERROR_IO = 0x800203e9,
 SCE_KERNEL_ERROR_NOMEM = 0x800203ea,
 SCE_KERNEL_ERROR_STDIO_NOT_OPENED = 0x800203eb,
 SCE_KERNEL_ERROR_CACHE_ALIGNMENT = 0x8002044c,
 SCE_KERNEL_ERROR_ERRORMAX = 0x8002044d,
};

SceUID sceKernelStdin(void);

typedef s32 (*SceKernelRebootBeforeForKernel)(void *arg1, s32 arg2, s32 arg3, s32 arg4);

typedef s32 (*SceKernelRebootPhaseForKernel)(s32 arg1, void *arg2, s32 arg3, s32 arg4);

typedef struct SceModule {
 struct SceModule *next;
 u16 attribute;
 u8 version[2];
 char modname[27];
 char terminal;
 u16 mod_state;
 char padding[2];
 SceUID sec_id;
 SceUID modid;
 SceUID user_mod_thid;
 SceUID mem_id;
 u32 mpid_text;
 u32 mpid_data;
 void * ent_top;
 SceSize ent_size;
 void * stub_top;
 SceSize stub_size;
 SceKernelThreadEntry module_start;
 SceKernelThreadEntry module_stop;
 SceKernelThreadEntry module_bootstart;
 SceKernelRebootBeforeForKernel module_reboot_before;
 SceKernelRebootPhaseForKernel module_reboot_phase;
 u32 entry_addr;
 u32 gp_value;
 u32 text_addr;
 u32 text_size;
 u32 data_size;
 u32 bss_size;
 u8 nsegment;
 u8 padding2[3];
 u32 segmentaddr[4];
 SceSize segmentsize[4];
 u32 segmentalign[4];
 s32 module_start_thread_priority;
 SceSize module_start_thread_stacksize;
 SceUInt module_start_thread_attr;
 s32 module_stop_thread_priority;
 SceSize module_stop_thread_stacksize;
 SceUInt module_stop_thread_attr;
 s32 module_reboot_before_thread_priority;
 SceSize module_reboot_before_thread_stacksize;
 SceUInt module_reboot_before_thread_attr;
 u32 count_reg_val;
 u32 segment_checksum;
 u32 text_segment_checksum;
 u32 compute_text_segment_checksum;
} SceModule;

typedef struct SceLibraryEntryTable {
 const char * libname;
 unsigned char version[2];
 unsigned short attribute;
 unsigned char len;
 unsigned char vstubcount;
 unsigned short stubcount;
 void * entrytable;
} SceLibraryEntryTable;

SceModule * sceKernelFindModuleByName(const char *modname);

SceModule * sceKernelFindModuleByAddress(unsigned int addr);

SceModule * sceKernelFindModuleByUID(SceUID modid);

int sceKernelStdoutReopen(const char *file, int flags, SceMode mode);

int sceKernelStderrReopen(const char *file, int flags, SceMode mode);

int fdprintf(int fd, const char *format, ...);

typedef struct SceKernelLoadExecVSHParam {
    SceSize size;
    SceSize args;
    void * argp;
    const char * key;
    u32 vshmain_args_size;
    void *vshmain_args;
    char *configfile;
    u32 unk4;
    u32 unk5;
} SceKernelLoadExecVSHParam;

int sceKernelExitVSHVSH(struct SceKernelLoadExecVSHParam *param);

int sceKernelLoadExecVSHMs2(const char *file, struct SceKernelLoadExecVSHParam *param);

int scePowerIsPowerOnline(void);

int scePowerIsBatteryExist(void);

int scePowerIsBatteryCharging(void);

int scePowerIsLowBattery(void);

int scePowerGetBatteryLifePercent(void);

int scePowerGetBatteryLifeTime(void);

int scePowerGetBatteryTemp(void);

int scePowerGetBatteryVolt(void);

int scePowerGetCpuClockFrequency(void);

int scePowerGetBusClockFrequency(void);

int scePowerSetClockFrequency(int pllfreq, int cpufreq, int busfreq);

int scePowerTick(int type);

int scePowerRequestStandby(void);

int pspSdkQueryModuleInfoV1(SceUID uid, SceKernelModuleInfo *modinfo);

int pspSdkGetModuleIdList(SceUID *readbuf, int readbufsize, int *idcount);

int pspSdkReferThreadStatusByName(const char *name, SceUID *pUID, SceKernelThreadInfo *pInfo);

int pspSdkReferSemaStatusByName(const char *name, SceUID *pUID, SceKernelSemaInfo *pInfo);

int pspSdkReferEventFlagStatusByName(const char *name, SceUID *pUID, SceKernelEventFlagInfo *pInfo);

int pspSdkReferMboxStatusByName(const char *name, SceUID *pUID, SceKernelMbxInfo *pInfo);

int pspSdkReferVplStatusByName(const char *name, SceUID *pUID, SceKernelVplInfo *pInfo);

int pspSdkReferFplStatusByName(const char *name, SceUID *pUID, SceKernelFplInfo *pInfo);

int pspSdkReferMppStatusByName(const char *name, SceUID *pUID, SceKernelMppInfo *pInfo);

int pspSdkReferCallbackStatusByName(const char *name, SceUID *pUID, SceKernelCallbackInfo *pInfo);

int pspSdkReferVTimerStatusByName(const char *name, SceUID *pUID, SceKernelVTimerInfo *pInfo);

int pspSdkReferThreadEventHandlerStatusByName(const char *name, SceUID *pUID, SceKernelThreadEventHandlerInfo *pInfo);

unsigned int pspSdkDisableInterrupts(void);

void pspSdkEnableInterrupts(unsigned int istate);

void pspSdkDisableFPUExceptions(void);

typedef void (*prnt_callback)(void *ctx, int ch);

void prnt(prnt_callback cb, void *ctx, const char *fmt, va_list args);

int sceSysconGetPommelVersion(int* version);

typedef struct _PspSysmemPartitionInfo
{
 SceSize size;
 unsigned int startaddr;
 unsigned int memsize;
 unsigned int attr;
} PspSysmemPartitionInfo;

struct _uidControlBlock {
    struct _uidControlBlock *parent;
    struct _uidControlBlock *nextChild;
    struct _uidControlBlock *type;
    u32 UID;
    char *name;
    unsigned char unk;
    unsigned char size;
    short attribute;
    struct _uidControlBlock *nextEntry;
} __attribute__((packed));

typedef struct _uidControlBlock SceUidControlBlock;

typedef struct _uidControlBlock uidControlBlock;

int sceKernelQueryMemoryPartitionInfo(int pid, PspSysmemPartitionInfo *info);

SceSize sceKernelPartitionTotalFreeMemSize(int pid);

SceSize sceKernelPartitionMaxFreeMemSize(int pid);

void sceKernelSysMemDump(void);

void sceKernelSysMemDumpBlock(void);

void sceKernelSysMemDumpTail(void);

SceUidControlBlock* sceKernelGetUidmanCB(void);

int sceKernelSuspendAllUserThreads(void);

unsigned int sceKernelGetSyscallRA(void);

struct SceThreadContext {
 unsigned int type;
 unsigned int gpr[31];
 unsigned int fpr[32];
 unsigned int fc31;
 unsigned int hi;
 unsigned int lo;
 unsigned int SR;
 unsigned int EPC;
 unsigned int field_114;
 unsigned int field_118;
};

struct SceSCContext
{
 unsigned int status;
 unsigned int epc;
 unsigned int sp;
 unsigned int ra;
 unsigned int k1;
 unsigned int unk[3];
};

typedef struct SceKernelThreadKInfo {
 SceSize size;
 char name[32];
 SceUInt attr;
 int status;
 SceKernelThreadEntry entry;
 void * stack;
 int stackSize;
 void * kstack;
 void * kstackSize;
 void * gpReg;
 SceSize args;
 void * argp;
 int initPriority;
 int currentPriority;
 int waitType;
 SceUID waitId;
 int wakeupCount;
 SceKernelSysClock runClocks;
#if defined(_PSP_FW_VERSION) && _PSP_FW_VERSION >= 200
 /* Firmware 2.00+ inserts this word before the saved context fields. */
 SceUInt unk3;
#endif
 SceUInt intrPreemptCount;
 SceUInt threadPreemptCount;
 SceUInt releaseCount;
 struct SceThreadContext *thContext;
 float * vfpuContext;
 void * retAddr;
 SceUInt unknown1;
 struct SceSCContext *scContext;
} SceKernelThreadKInfo;

int sceKernelReferThreadDebugStatus(SceUID uid, SceKernelThreadKInfo *info);

struct UsbInterface
{
 int expect_interface;
 int unk8;
 int num_interface;
};

struct UsbEndpoint
{
 int endpnum;
 int unk2;
 int unk3;
};

struct StringDescriptor
{
 unsigned char bLength;
 unsigned char bDescriptorType;
 short bString[32];
} __attribute__((packed));

struct DeviceDescriptor
{
 unsigned char bLength;
 unsigned char bDescriptorType;
 unsigned short bcdUSB;
 unsigned char bDeviceClass;
 unsigned char bDeviceSubClass;
 unsigned char bDeviceProtocol;
 unsigned char bMaxPacketSize;
 unsigned short idVendor;
 unsigned short idProduct;
 unsigned short bcdDevice;
 unsigned char iManufacturer;
 unsigned char iProduct;
 unsigned char iSerialNumber;
 unsigned char bNumConfigurations;
} __attribute__((packed));

struct ConfigDescriptor
{
 unsigned char bLength;
 unsigned char bDescriptorType;
 unsigned short wTotalLength;
 unsigned char bNumInterfaces;
 unsigned char bConfigurationValue;
 unsigned char iConfiguration;
 unsigned char bmAttributes;
 unsigned char bMaxPower;
} __attribute__((packed));

struct InterfaceDescriptor
{
 unsigned char bLength;
 unsigned char bDescriptorType;
 unsigned char bInterfaceNumber;
 unsigned char bAlternateSetting;
 unsigned char bNumEndpoints;
 unsigned char bInterfaceClass;
 unsigned char bInterfaceSubClass;
 unsigned char bInterfaceProtocol;
 unsigned char iInterface;
} __attribute__((packed));

struct EndpointDescriptor
{
 unsigned char bLength;
 unsigned char bDescriptorType;
 unsigned char bEndpointAddress;
 unsigned char bmAttributes;
 unsigned short wMaxPacketSize;
 unsigned char bInterval;
} __attribute__((packed));

struct UsbData
{
 unsigned char devdesc[20];
 struct Config
 {
  void *pconfdesc;
  void *pinterfaces;
  void *pinterdesc;
  void *pendp;
 } config;
 struct ConfDesc
 {
  unsigned char desc[12];
  void *pinterfaces;
 } confdesc;
 unsigned char pad1[8];
 struct Interfaces
 {
  void *pinterdesc[2];
  unsigned int intcount;
 } interfaces;
 struct InterDesc
 {
  unsigned char desc[12];
  void *pendp;
  unsigned char pad[32];
 } interdesc;
 struct Endp
 {
  unsigned char desc[16];
 } endp[4];
} __attribute__((packed));

struct DeviceRequest
{
 unsigned char bmRequestType;
 unsigned char bRequest;
 unsigned short wValue;
 unsigned short wIndex;
 unsigned short wLength;
} __attribute__((packed));

struct UsbDriver
{
 const char *name;
 int endpoints;
 struct UsbEndpoint *endp;
 struct UsbInterface *intp;
 void *devp_hi;
 void *confp_hi;
 void *devp;
 void *confp;
 struct StringDescriptor *str;
 int (*recvctl)(int arg1, int arg2, struct DeviceRequest *req);
 int (*func28)(int arg1, int arg2, int arg3);
 int (*attach)(int speed, void *arg2, void *arg3);
 int (*detach)(int arg1, int arg2, int arg3);
 int unk34;
 int (*start_func)(int size, void *args);
 int (*stop_func)(int size, void *args);
 struct UsbDriver *link;
};

struct UsbdDeviceReq
{
 struct UsbEndpoint *endp;
 void *data;
 int size;
 int unkc;
 void *func;
 int recvsize;
 int retcode;
 int unk1c;
 void *arg;
 void *link;
};

int sceUsbbdRegister(struct UsbDriver *drv);

int sceUsbbdUnregister(struct UsbDriver *drv);

int sceUsbbdReqSend(struct UsbdDeviceReq *req);

int sceUsbbdReqRecv(struct UsbdDeviceReq *req);

void sceKernelDcacheInvalidateAll(void);
static inline unsigned int psplinkSdkReadSyscallTable(void)
{
    register unsigned int result __asm__("$2");
    __asm__ volatile(".word 0x40426000" : "=r"(result)); /* cfc0 v0, $12 */
    return result;
}
static inline void psplinkSdkSetDebugHandler(void *handler)
{
    register void *argument __asm__("$4") = handler;
    __asm__ volatile(".word 0x40c45000" : : "r"(argument)); /* ctc0 a0, $10 */
}

/* Kernel interfaces needed by the optional tools. */
typedef void (*SceKernelButtonCallbackFunction)(u32 current, u32 previous, void *arg);
u32 sceCtrlSetButtonIntercept(u32 buttons, u32 mode);
u32 sceCtrlGetButtonIntercept(u32 buttons);
int sceCtrlSetSpecialButtonCallback(u32 slot, u32 mask, SceKernelButtonCallbackFunction callback, void *arg);
int sceDisplay_driver_63E22A26(int priority, void *address, int stride, int format, int sync);
#define sceCtrlSetButtonMasks sceCtrlSetButtonIntercept
#define sceCtrlGetButtonMask sceCtrlGetButtonIntercept
#define sceCtrlRegisterButtonCallback sceCtrlSetSpecialButtonCallback
#define sceDisplaySetFrameBufferInternal sceDisplay_driver_63E22A26
#define PSP_CTRL_SELECT SCE_CTRL_SELECT
#define PSP_CTRL_START SCE_CTRL_START
#define PSP_CTRL_UP SCE_CTRL_UP
#define PSP_CTRL_RIGHT SCE_CTRL_RIGHT
#define PSP_CTRL_DOWN SCE_CTRL_DOWN
#define PSP_CTRL_LEFT SCE_CTRL_LEFT
#define PSP_CTRL_LTRIGGER SCE_CTRL_L
#define PSP_CTRL_RTRIGGER SCE_CTRL_R
#define PSP_CTRL_TRIANGLE SCE_CTRL_TRIANGLE
#define PSP_CTRL_CIRCLE SCE_CTRL_CIRCLE
#define PSP_CTRL_CROSS SCE_CTRL_CROSS
#define PSP_CTRL_SQUARE SCE_CTRL_SQUARE
void pspDebugScreenInitEx(void *base, int format, int setup);
void pspDebugScreenSetXY(int x, int y);
void pspDebugScreenSetTextColor(u32 color);
int pspDebugScreenPuts(const char *text);
int pspDebugScreenPrintData(const char *text, int length);

#endif
