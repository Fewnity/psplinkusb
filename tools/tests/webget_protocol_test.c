/* Host firmware simulation: exercises the actual native downloader with short
 * writes, fragmented FTP replies, error cleanup and borrowed network state. */
#define PSPLINK_WEBGET_HOST_TEST 1
#define main webget_main
#include "../webget/webget_native.h"
#undef main

static const unsigned char payload[] = {0, 1, 0xff, 'a', 'b', 'c'};
static unsigned char output[128];
static int output_size, removed, closed, io_failure, http_code, http_deleted;
static int body_offset, control_offset, control_size, sent_size, sockets, data_port, control_port;
static int mock_state, terminated, resolver_active, tls_failure, requests;
static u64 content_length;
static char controls[1600], sent[1600];
static const char *replies = "220-Welcome\r\n220 Ready\r\n331 Password\r\n230 Logged in\r\n200 Binary\r\n227 Passive (127,0,0,1,7,138)\r\n150 Sending\r\n226 Complete\r\n";
static int failures;
#define CHECK(test) do { if (!(test)) { printf("FAIL line %d: %s\n", __LINE__, #test); ++failures; } } while (0)
static void reset(void)
{
    output_size = removed = closed = http_deleted = body_offset = control_offset = sent_size = sockets = 0;
    data_port = control_port = terminated = tls_failure = requests = 0;
    io_failure = 0; http_code = 200; content_length = sizeof(payload);
    mock_state = 4; resolver_active = 1;
    memset(output, 0, sizeof(output)); memset(sent, 0, sizeof(sent));
    memcpy(controls, replies, strlen(replies)+1); control_size = (int)strlen(controls);
}
static int run(const char *url)
{
    char *args[] = {"webget.prx", (char *)url, "out.bin", NULL};
    return webget_main(3, args);
}
int sceUtilityLoadNetModule(int id) { (void)id; return -1; /* already loaded */ }
int sceUtilityUnloadNetModule(int id) { (void)id; return 0; }
int sceNetApctlGetState(int *state) { *state = mock_state; return mock_state < 0 ? -1 : 0; }
int sceNetInit(unsigned a,int b,unsigned c,int d,unsigned e) { (void)a;(void)b;(void)c;(void)d;(void)e; return 0; }
int sceNetInetInit(void) { return 0; }
int sceNetResolverInit(void) { if (resolver_active) return -1; resolver_active = 1; return 0; }
int sceNetApctlInit(unsigned a,int b) { (void)a;(void)b;mock_state=0;return 0; }
int sceNetApctlConnect(int profile) { (void)profile;mock_state=4;return 0; }
int sceNetApctlDisconnect(void) { mock_state=0;return 0; }
int sceNetApctlTerm(void) { ++terminated;return 0; }
int sceNetResolverTerm(void) { resolver_active=0;return 0; }
int sceNetInetTerm(void) { return 0; }
int sceNetTerm(void) { return 0; }
int sceKernelDelayThread(unsigned a) { (void)a;return 0; }
u64 sceKernelGetSystemTimeWide(void) { static u64 tick; return tick += 1000000; }
int sceIoOpen(const char *a,int b,unsigned c) { (void)a;(void)b;(void)c;return 3; }
int sceIoWrite(int fd,const void *data,unsigned size)
{
    (void)fd;
    if(io_failure && output_size >= 2)return -1;
    if(size>2)size=2;
    if(output_size+(int)size>(int)sizeof(output))return -1;
    memcpy(output+output_size,data,size);output_size+=size;return size;
}
int sceIoClose(int fd) { (void)fd;++closed;return 0; }
int sceIoRemove(const char *path) { (void)path;++removed;return 0; }
int sceSslInit(int size) { (void)size;return 0; }
int sceSslEnd(void) { return 0; }
int sceHttpsInit(int a,int b,int c,int d) { (void)a;(void)b;(void)c;(void)d;return 0; }
int sceHttpsEnd(void) { return 0; }
int sceHttpsLoadDefaultCert(int a,int b) { (void)a;(void)b;return tls_failure ? -1:0; }
int sceHttpInit(unsigned size) { (void)size;return 0; }
int sceHttpEnd(void) { return 0; }
int sceHttpCreateTemplate(const char *a,int b,int c) { (void)a;(void)b;(void)c;return 10; }
int sceHttpSetConnectTimeOut(int a,unsigned b) { (void)a;(void)b;return 0; }
int sceHttpSetRecvTimeOut(int a,unsigned b) { (void)a;(void)b;return 0; }
int sceHttpEnableRedirect(int id) { (void)id;return 0; }
int sceHttpCreateConnectionWithURL(int a,const char *b,int c) { (void)a;(void)b;(void)c;return 11; }
int sceHttpCreateRequestWithURL(int a,int b,const char *c,u64 size) { (void)a;(void)b;(void)c;CHECK(size==0);++requests;return 12; }
int sceHttpSendRequest(int a,const void *b,unsigned c) { (void)a;(void)b;(void)c;return 0; }
int sceHttpGetStatusCode(int a,int *code) { (void)a;*code=http_code;return 0; }
int sceHttpGetContentLength(int a,u64 *length) { (void)a;*length=content_length;return 0; }
static int body(void *data,unsigned size)
{
    unsigned remaining = sizeof(payload)-body_offset;
    if(size>remaining)size=remaining;if(size>3)size=3;
    memcpy(data,payload+body_offset,size);body_offset+=size;return size;
}
int sceHttpReadData(int id,void *data,unsigned size) { (void)id;return body(data,size); }
int sceHttpDeleteRequest(int a) { (void)a;++http_deleted;return 0; }
int sceHttpDeleteConnection(int a) { (void)a;++http_deleted;return 0; }
int sceHttpDeleteTemplate(int a) { (void)a;++http_deleted;return 0; }
int sceNetResolverCreate(int *id,void *buffer,unsigned size) { (void)buffer;(void)size;*id=1;return 0; }
int sceNetResolverStartNtoA(int a,const char *b,struct SceNetInetInAddr *address,unsigned d,int e)
{ (void)a;(void)b;(void)d;(void)e;address->s_addr=0x0100007f;return 0; }
int sceNetResolverDelete(int id) { (void)id;return 0; }
int sceNetInetSocket(int a,int b,int c) { (void)a;(void)b;(void)c;return ++sockets; }
int sceNetInetConnect(int id,const struct SceNetInetSockaddr *pointer,unsigned size)
{
    CHECK(size==16);const struct SceNetInetSockaddrIn *p=(const void*)pointer;
    int port=(p->sin_port>>8)|(p->sin_port<<8 & 0xffff);
    if(id==1)control_port=port;else data_port=port;return 0;
}
int sceNetInetSetsockopt(int a,int b,int c,const void *d,unsigned e)
{ (void)a;(void)b;(void)c;(void)d;CHECK(e==8);return 0; }
int sceNetInetSend(int id,const void *data,unsigned size,int flags)
{
    (void)id;(void)flags;if(size>3)size=3;
    if(sent_size+(int)size>=(int)sizeof(sent))return -1;
    memcpy(sent+sent_size,data,size);sent_size+=size;return size;
}
int sceNetInetRecv(int id,void *data,unsigned size,int flags)
{
    (void)flags;if(id==2)return body(data,size);
    if(control_offset==control_size)return -1;
    *(char*)data=controls[control_offset++];return 1;
}
int sceNetInetClose(int id) { (void)id;return 0; }
int main(void)
{
    reset();CHECK(run("http://example/file")==0);CHECK(output_size==sizeof(payload));
    CHECK(!memcmp(output,payload,sizeof(payload)));CHECK(!removed && closed==1 && http_deleted==3 && !terminated);
    reset();http_code=404;CHECK(run("http://example/missing")==1);CHECK(removed==1 && !output_size && http_deleted==3);
    reset();content_length=sizeof(payload)+1;CHECK(run("http://example/truncated")==1);CHECK(removed==1);
    reset();io_failure=1;CHECK(run("http://example/file")==1);CHECK(removed==1 && closed==1 && http_deleted==3);
    reset();tls_failure=1;CHECK(run("https://example/file")==1);CHECK(!requests && removed==1);
    reset();CHECK(run("https://example/file")==0);CHECK(output_size==sizeof(payload));
    reset();CHECK(run("ftp://user:pw@example:2121/pub/file")==0);
    CHECK(control_port==2121 && data_port==1930);CHECK(!memcmp(output,payload,sizeof(payload)));
    CHECK(!strcmp(sent,"USER user\r\nPASS pw\r\nTYPE I\r\nPASV\r\nRETR pub/file\r\n"));
    reset();const char invalid[]="220 Ready\r\n230 User\r\n200 Binary\r\n227 Bad (127,0,0,1,999,1)\r\n";
    memcpy(controls,invalid,sizeof(invalid));control_size=strlen(controls);
    CHECK(run("ftp://example/file")==1);CHECK(sockets==1 && removed==1);
    reset();CHECK(run("ftp://example:99999/file")==1);CHECK(!sockets && removed==1);
    reset();CHECK(run("ftp://example/hello\r\nDELE other")==1);CHECK(!strstr(sent,"DELE") && removed==1);
    reset();mock_state=-1;resolver_active=0;CHECK(run("http://example/file")==0);CHECK(terminated==1 && !resolver_active);
    reset();CHECK(run("http://example/file")==0);CHECK(!terminated); /* repeat after owned cleanup */
    printf("WebGet protocol/cleanup scenarios: 12, failures=%d\n",failures);
    return failures ? 1:0;
}
