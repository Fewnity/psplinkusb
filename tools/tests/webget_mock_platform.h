#ifndef WEBGET_MOCK_PLATFORM_H
#define WEBGET_MOCK_PLATFORM_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint64_t u64;
#define PSP_MODULE_INFO(a,b,c,d)
#define SCE_O_WRONLY 2
#define SCE_O_CREAT 0x200
#define SCE_O_TRUNC 0x400
#define SCE_HTTP_VERSION_1_1 1
#define SCE_HTTP_METHOD_GET 0
#define SCE_NET_INET_AF_INET 2
#define SCE_NET_INET_SOCK_STREAM 1
#define SCE_NET_INET_SOL_SOCKET 0xffff
struct SceNetInetInAddr { uint32_t s_addr; };
struct SceNetInetSockaddr { unsigned char length, family; char data[14]; };
struct SceNetInetSockaddrIn {
    unsigned char sin_len, sin_family;
    unsigned short sin_port;
    struct SceNetInetInAddr sin_addr;
    char zero[8];
};
int sceNetApctlGetState(int *state);
int sceNetInit(unsigned size, int a, unsigned b, int c, unsigned d);
int sceNetInetInit(void);
int sceNetResolverInit(void);
int sceNetApctlInit(unsigned size, int priority);
int sceNetApctlConnect(int profile);
int sceNetApctlDisconnect(void);
int sceNetApctlTerm(void);
int sceNetResolverTerm(void);
int sceNetInetTerm(void);
int sceNetTerm(void);
int sceKernelDelayThread(unsigned usec);
u64 sceKernelGetSystemTimeWide(void);
int sceIoOpen(const char *, int, unsigned);
int sceIoWrite(int, const void *, unsigned);
int sceIoClose(int);
int sceIoRemove(const char *);
int sceHttpInit(unsigned);
int sceHttpEnd(void);
int sceHttpCreateTemplate(const char *, int, int);
int sceHttpSetConnectTimeOut(int, unsigned);
int sceHttpSetRecvTimeOut(int, unsigned);
int sceHttpEnableRedirect(int);
int sceHttpCreateConnectionWithURL(int, const char *, int);
int sceHttpCreateRequestWithURL(int, int, const char *, u64);
int sceHttpSendRequest(int, const void *, unsigned);
int sceHttpGetStatusCode(int, int *);
int sceHttpGetContentLength(int, u64 *);
int sceHttpReadData(int, void *, unsigned);
int sceHttpDeleteRequest(int);
int sceHttpDeleteConnection(int);
int sceHttpDeleteTemplate(int);
int sceNetInetClose(int);
int sceNetResolverCreate(int *, void *, unsigned);
int sceNetResolverStartNtoA(int, const char *, struct SceNetInetInAddr *, unsigned, int);
int sceNetResolverDelete(int);
#endif
