/* Native PSP-SDK downloader. Uses firmware networking, HTTP/TLS and passive FTP;
 * no emulated networking runtime or PSPDEV/libcurl binaries are linked. */
#ifdef PSPLINK_WEBGET_HOST_TEST
#include "../tests/webget_mock_platform.h"
#else
#include "psplink_sdk.h"
#include <libhttp.h>
#include <pspnet.h>
#include <pspnet_inet.h>
#include <pspnet_apctl.h>
#include <pspnet_resolver.h>
#include <pspnet/sys/socket.h>
#endif

int sceUtilityLoadNetModule(int module);
int sceUtilityUnloadNetModule(int module);
int sceSslInit(int size);
int sceSslEnd(void);
int sceHttpsInit(int, int, int, int);
int sceHttpsEnd(void);
int sceHttpsLoadDefaultCert(int, int);
int sceNetInetSocket(int domain, int type, int protocol);
int sceNetInetConnect(int socket, const struct SceNetInetSockaddr *address, unsigned int size);
int sceNetInetSend(int socket, const void *data, unsigned int size, int flags);
int sceNetInetRecv(int socket, void *data, unsigned int size, int flags);
int sceNetInetSetsockopt(int socket, int level, int name, const void *value, unsigned int size);

PSP_MODULE_INFO("webget", 0, 1, 1);
static unsigned char download_buffer[16 * 1024];
static int owned_net, owned_inet, owned_resolver, owned_apctl, owned_connection;
static int loaded[8];

static void load_module(int id) { if (sceUtilityLoadNetModule(id) >= 0) loaded[id] = 1; }
static int network_start(int profile)
{
    int state;
    load_module(1); load_module(3);
    if (sceNetApctlGetState(&state) < 0) {
        owned_net = sceNetInit(1024 * 1024, 0x42, 4096, 0x42, 4096) == 0;
        owned_inet = sceNetInetInit() == 0;
        owned_resolver = sceNetResolverInit() == 0;
        owned_apctl = sceNetApctlInit(0x8000, 0x30) == 0;
        if (sceNetApctlGetState(&state) < 0) return -1;
    }
    if (state == 4) return 0;
    if (profile <= 0 || sceNetApctlConnect(profile) < 0) return -1;
    owned_connection = 1;
    for (int retry = 0; retry < 600; ++retry) {
        if (sceNetApctlGetState(&state) < 0) return -1;
        if (state == 4) return 0;
        sceKernelDelayThread(100000);
    }
    return -1;
}
static void network_end(void)
{
    if (owned_connection) sceNetApctlDisconnect();
    if (owned_apctl) sceNetApctlTerm();
    if (owned_resolver) sceNetResolverTerm();
    if (owned_inet) sceNetInetTerm();
    if (owned_net) sceNetTerm();
    for (int id = 7; id >= 1; --id) if (loaded[id]) { sceUtilityUnloadNetModule(id); loaded[id] = 0; }
    owned_net = owned_inet = owned_resolver = owned_apctl = owned_connection = 0;
}
static int write_all(int fd, const void *data, int count)
{
    const unsigned char *at = data;
    while (count > 0) {
        int sent = sceIoWrite(fd, at, count);
        if (sent <= 0) return -1;
        at += sent; count -= sent;
    }
    return 0;
}
static int http_download(const char *url, int fd, u64 *total)
{
    int tmpl = -1, conn = -1, request = -1, status = -1, http = 0, ssl = 0, https = 0;
    int secure = strncmp(url, "https://", 8) == 0;
    load_module(4); load_module(5);
    if (secure) { load_module(7); ssl = sceSslInit(256 * 1024) >= 0; if (!ssl) goto done; }
    load_module(6);
    http = sceHttpInit(256 * 1024) >= 0; if (!http) goto done;
    if (secure) {
        https = sceHttpsInit(0, 0, 0, 0) >= 0;
        if (!https || sceHttpsLoadDefaultCert(0, 0) < 0) goto done;
    }
    tmpl = sceHttpCreateTemplate("PSPLINK-WebGet", SCE_HTTP_VERSION_1_1, 1);
    if (tmpl < 0) goto done;
    if (sceHttpSetConnectTimeOut(tmpl, 30000000) < 0 ||
        sceHttpSetRecvTimeOut(tmpl, 30000000) < 0 || sceHttpEnableRedirect(tmpl) < 0) goto done;
    conn = sceHttpCreateConnectionWithURL(tmpl, url, 0); if (conn < 0) goto done;
    request = sceHttpCreateRequestWithURL(conn, SCE_HTTP_METHOD_GET, url, 0);
    if (request < 0 || sceHttpSendRequest(request, NULL, 0) < 0) goto done;
    int code;
    if (sceHttpGetStatusCode(request, &code) < 0) goto done;
    if (code < 200 || code >= 300) { printf("HTTP status %d\n", code); goto done; }
    u64 expected = 0;
    int has_length = sceHttpGetContentLength(request, &expected) >= 0;
    for (;;) {
        int count = sceHttpReadData(request, download_buffer, sizeof(download_buffer));
        if (count < 0 || (count > 0 && write_all(fd, download_buffer, count) < 0)) goto done;
        if (!count) { status = !has_length || *total == expected ? 0 : -1; break; }
        *total += (unsigned int)count;
    }
done:
    if (request >= 0) sceHttpDeleteRequest(request);
    if (conn >= 0) sceHttpDeleteConnection(conn);
    if (tmpl >= 0) sceHttpDeleteTemplate(tmpl);
    if (https) sceHttpsEnd();
    if (http) sceHttpEnd();
    if (ssl) sceSslEnd();
    return status;
}
static int tcp_connect(struct SceNetInetInAddr address, unsigned int port)
{
    struct SceNetInetSockaddrIn peer = {0};
    peer.sin_len = sizeof(peer); peer.sin_family = SCE_NET_INET_AF_INET;
    peer.sin_addr = address; peer.sin_port = (unsigned short)((port >> 8) | (port << 8));
    int socket = sceNetInetSocket(SCE_NET_INET_AF_INET, SCE_NET_INET_SOCK_STREAM, 0);
    if (socket < 0) return socket;
    int timeout[2] = {30, 0};
    if (sceNetInetSetsockopt(socket, SCE_NET_INET_SOL_SOCKET, 0x1006, timeout, sizeof(timeout)) < 0 ||
        sceNetInetSetsockopt(socket, SCE_NET_INET_SOL_SOCKET, 0x1005, timeout, sizeof(timeout)) < 0 ||
        sceNetInetConnect(socket, (void *)&peer, sizeof(peer)) < 0) {
        sceNetInetClose(socket); return -1;
    }
    return socket;
}
static int ftp_reply(int socket, char *line, int capacity)
{
    int expected = -1;
    for (;;) {
        int length = 0;
        for (;;) {
            char ch;
            if (sceNetInetRecv(socket, &ch, 1, 0) != 1) return -1;
            if (ch == '\n') break;
            if (ch != '\r') { if (length + 1 >= capacity) return -1; line[length++] = ch; }
        }
        line[length] = 0;
        if (length < 4 || line[0] < '1' || line[0] > '5' || line[1] < '0' || line[1] > '9' || line[2] < '0' || line[2] > '9') continue;
        int code = (line[0]-'0')*100 + (line[1]-'0')*10 + line[2]-'0';
        if (expected < 0 && line[3] == '-') expected = code;
        if (line[3] == ' ' && (expected < 0 || expected == code)) return code;
    }
}
static int ftp_command(int socket, char *reply, const char *verb, const char *argument)
{
    char command[1200];
    if (argument && (strchr(argument, '\r') || strchr(argument, '\n'))) return -1;
    int size = snprintf(command, sizeof(command), "%s%s%s\r\n", verb, argument ? " " : "", argument ? argument : "");
    if (size < 0 || size >= (int)sizeof(command)) return -1;
    for (int at = 0; at < size;) {
        int sent = sceNetInetSend(socket, command + at, size - at, 0);
        if (sent <= 0) return -1;
        at += sent;
    }
    return ftp_reply(socket, reply, 1200);
}
static int ftp_download(const char *url, int fd, u64 *total)
{
    char authority[512], reply[1200];
    const char *path = strchr(url + 6, '/');
    if (!path || path == url + 6 || (unsigned int)(path - url - 6) >= sizeof(authority)) return -1;
    memcpy(authority, url + 6, path - url - 6); authority[path - url - 6] = 0;
    char *host = authority, *user = "anonymous", *password = "psplink@";
    char *at = strrchr(authority, '@');
    if (at) { *at = 0; user = authority; host = at + 1; char *colon = strchr(user, ':'); if (colon) { *colon = 0; password = colon + 1; } else password = ""; }
    unsigned long port = 21; char *colon = strrchr(host, ':');
    if (colon) { char *end; *colon++ = 0; port = strtoul(colon, &end, 10); if (!*colon || *end || !port || port > 65535) return -1; }
    struct SceNetInetInAddr address;
    char resolver_buffer[1024]; int resolver = -1;
    if (sceNetResolverCreate(&resolver, resolver_buffer, sizeof(resolver_buffer)) < 0) return -1;
    int resolved = sceNetResolverStartNtoA(resolver, host, &address, 5, 2);
    sceNetResolverDelete(resolver); if (resolved < 0) return -1;
    int control = tcp_connect(address, port), data = -1, status = -1;
    if (control < 0) return -1;
    if (ftp_reply(control, reply, sizeof(reply)) != 220) goto done;
    int code = ftp_command(control, reply, "USER", user);
    if (code == 331) code = ftp_command(control, reply, "PASS", password);
    if (code != 230 || ftp_command(control, reply, "TYPE", "I") != 200 || ftp_command(control, reply, "PASV", NULL) != 227) goto done;
    char *numbers = strchr(reply, '('); if (!numbers) goto done; ++numbers;
    unsigned int parts[6];
    for (int i = 0; i < 6; ++i) {
        char *end; unsigned long part = strtoul(numbers, &end, 10);
        if (end == numbers || part > 255 || (i < 5 ? *end != ',' : *end != ')')) goto done;
        parts[i] = part; numbers = end + 1;
    }
    if (!(parts[4] | parts[5])) goto done;
    data = tcp_connect(address, parts[4]*256 + parts[5]); if (data < 0) goto done;
    code = ftp_command(control, reply, "RETR", path + 1); if (code != 150 && code != 125) goto done;
    for (;;) {
        int count = sceNetInetRecv(data, download_buffer, sizeof(download_buffer), 0);
        if (count < 0 || (count > 0 && write_all(fd, download_buffer, count) < 0)) goto done;
        if (!count) break;
        *total += (unsigned int)count;
    }
    sceNetInetClose(data); data = -1;
    code = ftp_reply(control, reply, sizeof(reply)); if (code == 226 || code == 250) status = 0;
done:
    if (data >= 0) sceNetInetClose(data);
    sceNetInetClose(control);
    return status;
}
int main(int argc, char **argv)
{
    if (argc < 3) { printf("Usage: webget.prx URL output [Wi-Fi profile=1]\n"); return 1; }
    int ftp = strncmp(argv[1], "ftp://", 6) == 0;
    if (!ftp && strncmp(argv[1], "http://", 7) && strncmp(argv[1], "https://", 8)) { printf("Supported: HTTP, HTTPS, FTP\n"); return 1; }
    int profile = argc > 3 ? (int)strtol(argv[3], NULL, 10) : 1;
    if (network_start(profile) < 0) { printf("Wi-Fi initialization/connection failed\n"); network_end(); return 1; }
    if (ftp && !owned_resolver) owned_resolver = sceNetResolverInit() == 0;
    int fd = sceIoOpen(argv[2], SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
    if (fd < 0) { printf("Cannot open %s: %08X\n", argv[2], fd); network_end(); return 1; }
    u64 total = 0, start = sceKernelGetSystemTimeWide();
    int status = ftp ? ftp_download(argv[1], fd, &total) : http_download(argv[1], fd, &total);
    int closed = sceIoClose(fd); if (closed < 0) status = -1;
    if (status < 0) { printf("Download failed; removing partial output\n"); sceIoRemove(argv[2]); }
    else { u64 elapsed = sceKernelGetSystemTimeWide() - start; printf("Download %llu bytes, %llu KiB/s\n", total, elapsed ? total*1000000/elapsed/1024 : 0); }
    network_end();
    return status < 0;
}
