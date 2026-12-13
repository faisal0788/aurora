/* Local play only. Return errors for unimplemented networking calls while
 * preserving the argument counts of the WinSock imports. */
#include <stdint.h>
#include <string.h>
#include "win32hle.h"
void hle_ws_poll(void) {}
static void startup(void) {
    uint8_t *data = (uint8_t *)APTR(1);
    if (data) { memset(data, 0, 400); data[0] = data[1] = 1; data[2] = data[3] = 2; }
    RET(0, 2);
}
static void cleanup(void) { RET(0, 0); }
static void error(void) { RET(10050, 0); }
static void nohost(void) { RET(0, 1); }
static void none(void) { RET(0, 3); }
static void swap16(void) { RET(__builtin_bswap16(A32(0)), 1); }
static void swap32(void) { RET(__builtin_bswap32(A32(0)), 1); }
#define FAILURE(n) static void fail##n(void) { RET(0xffffffffu, n); }
FAILURE(1) FAILURE(2) FAILURE(3) FAILURE(4) FAILURE(5) FAILURE(6)
#define API(num, name, fn) { "wsock32.dll#" #num, fn }, { #name, fn }
const win32hle_shim win32hle_wsock32[] = {
    API(1111,EnumProtocolsA,none), API(2,bind,fail3), API(3,closesocket,fail1),
    API(4,connect,fail3), API(6,getsockname,fail3), API(7,getsockopt,fail5),
    API(8,htonl,swap32), API(9,htons,swap16), API(10,inet_addr,fail1),
    API(11,inet_ntoa,nohost), API(12,ioctlsocket,fail3), API(13,listen,fail2),
    API(14,ntohl,swap32), API(15,ntohs,swap16), API(16,recv,fail4),
    API(17,recvfrom,fail6), API(19,send,fail4), API(20,sendto,fail6),
    API(21,setsockopt,fail5), API(23,socket,fail3), API(52,gethostbyname,nohost),
    API(57,gethostname,fail2), API(101,WSAAsyncSelect,fail4),
    API(108,WSACancelAsyncRequest,fail1), API(111,WSAGetLastError,error),
    API(112,WSASetLastError,nohost), API(115,WSAStartup,startup), API(116,WSACleanup,cleanup),
    { 0, 0 }
};
