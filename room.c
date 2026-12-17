// Private-room IPX adapter. Only the launcher speaks to the internet.
// No guest-supplied address or port is passed to the operating system.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define closesocket close
#endif
#include "win32hle.h"
#include "room.h"

enum {HANDLE_ROOM=0x1500, IPX_PORT=5000, MAX_PAYLOAD=1470, PREFIX=18};
static int enabled, trace;
static SOCKET fd=INVALID_SOCKET;
static unsigned handles, bound, notify, port, lastError, hwnd, message, reading, pending, status;
static unsigned char token[16], incoming[PREFIX+MAX_PAYLOAD+1];
int roomEnabled(void){return enabled;}
unsigned roomStatus(void){return __atomic_load_n(&status,__ATOMIC_RELAXED);}
#define ERROR_RETURN(e,n) do{if(trace)fprintf(stderr,"[room] %s error %u\n",__func__,(unsigned)(e));lastError=(e); RET(0xffffffffu,n);}while(0)

static int transmit(unsigned kind,unsigned to,const void *payload,unsigned n){
    unsigned char buf[PREFIX+MAX_PAYLOAD];
    if(fd==INVALID_SOCKET || n>MAX_PAYLOAD)return 0;
    memcpy(buf,token,16);buf[16]=kind;buf[17]=to;
    if(n)memcpy(buf+PREFIX,payload,n);
    return send(fd,(const char*)buf,PREFIX+n,0)==(int)(PREFIX+n);
}
void roomCheck(uint32_t tick,uint64_t digest){
    unsigned char data[12];
    memcpy(data,&tick,4);memcpy(data+4,&digest,8);
    transmit(2,0,data,sizeof data);
}
static void receive(void){
    if(fd==INVALID_SOCKET || pending)return;
    for(int count=0;count<16;count++){
        int n=recv(fd,(char*)incoming,sizeof incoming,0);
        if(n<0)return;
        if(n<PREFIX || n>PREFIX+MAX_PAYLOAD || memcmp(incoming,token,16))continue;
        if(incoming[16]==4 && n==23){
            unsigned ping=incoming[20]*256u+incoming[21];
            unsigned value=1u<<31 | (unsigned)incoming[22]<<28 | ping<<12 |
                incoming[19]<<8 | incoming[18]<<4 | incoming[17];
            __atomic_store_n(&status,value,__ATOMIC_RELAXED);
        }else if(incoming[16]==1 && incoming[17]>=1 && incoming[17]<=8 && n>PREFIX){
            pending=n-PREFIX;
            return;
        }
    }
}
static void startSocket(void){
    if(!port || handles==255 || A32(0)!=6 || A32(1)!=2 || A32(2)!=1000)ERROR_RETURN(10047,3);
    unsigned slot=0;
    while(handles&(1u<<slot))slot++;
    if(fd!=INVALID_SOCKET){
        handles|=1u<<slot;
        RET(HANDLE_ROOM+slot,3);
    }
#ifdef _WIN32
    static int initialized;
    if(!initialized){
        WSADATA data;
        if(WSAStartup(MAKEWORD(2,2),&data))ERROR_RETURN(10050,3);
        initialized=1;
    }
#endif
    fd=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    if(fd==INVALID_SOCKET)ERROR_RETURN(10050,3);
    struct sockaddr_in a={0};
    a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);a.sin_port=htons(port);
#ifdef _WIN32
    u_long on=1;
    int failed=ioctlsocket(fd,FIONBIO,&on);
#else
    int failed=fcntl(fd,F_SETFL,O_NONBLOCK);
#endif
    if(failed || connect(fd,(struct sockaddr*)&a,sizeof a)){
        closesocket(fd);fd=INVALID_SOCKET;ERROR_RETURN(10050,3);
    }
    handles=1;
    RET(HANDLE_ROOM,3);
}
static void bindSocket(void){
    const unsigned char *a=APTR(1);
    if(!a || A32(2)<14)ERROR_RETURN(10022,3);
    if((a[12]*256+a[13])==IPX_PORT){
        if(!transmit(0,0,NULL,0))ERROR_RETURN(10022,3);
        bound=A32(0);
    }
    RET(0,3);
}
static void closeSocket(void){
    if(A32(0)-HANDLE_ROOM<8)handles&=~(1u<<(A32(0)-HANDLE_ROOM));
    if(A32(0)==notify)reading=0;
    if(fd!=INVALID_SOCKET && !handles){
        transmit(3,0,NULL,0);
        closesocket(fd);fd=INVALID_SOCKET;pending=reading=0;
        __atomic_store_n(&status,0,__ATOMIC_RELAXED);
    }
    RET(0,1);
}
static void sendPacket(void){
    const unsigned char *a=APTR(4);
    if(!a || A32(5)<14 || a[12]*256+a[13]!=IPX_PORT || A32(2)>MAX_PAYLOAD)ERROR_RETURN(10022,6);
    unsigned slot=0;
    if(a[6]==10 && a[7]==13 && !a[8] && a[9]>=1 && a[9]<=8)slot=a[9];
    else if(memcmp(a+6,"\xff\xff\xff\xff",4))ERROR_RETURN(10065,6);
    if(!transmit(1,slot,APTR(1),A32(2)))ERROR_RETURN(10035,6);
    if(trace)fprintf(stderr,"[room] send slot %u %u bytes\n",slot,A32(2));
    RET(A32(2),6);
}
static void address(unsigned char *a,unsigned slot){
    memset(a,0,14);a[0]=6;
    if(slot){a[6]=10;a[7]=13;a[9]=slot;}else a[11]=1;
    a[12]=IPX_PORT>>8;a[13]=IPX_PORT&255;
}
static void recvPacket(void){
    receive();
    if(!pending || A32(0)!=bound){lastError=10035;RET(0xffffffffu,6);}
    unsigned n=pending;
    if(!(A32(3)&2))pending=0;
    if(n>A32(2) || !A32(1))ERROR_RETURN(10040,6);
    memcpy(APTR(1),incoming+PREFIX,n);
    if(A32(4))address(APTR(4),incoming[17]);
    if(A32(5))MEM32(A32(5))=14;
    if(trace)fprintf(stderr,"[room] received slot %u %u bytes\n",incoming[17],n);
    RET(n,6);
}
static void socketName(void){
    if(!A32(1))ERROR_RETURN(10022,3);
    address(APTR(1),0);
    if(A32(2))MEM32(A32(2))=14;
    RET(0,3);
}
static void setOpt(void){
    RET(0,5);}
static void getOpt(void){
    unsigned p=A32(3);
    if(!p)ERROR_RETURN(10022,5);
    if(A32(1)==1000 && A32(2)==0x4007){
        memset(hle_ptr(p),0,24);
        MEM8(p+13)=MEM8(p+15)=1;
        MEM32(p+16)=MAX_PAYLOAD;MEM32(p+20)=1000000;
    }else if(A32(1)==1000 && A32(2)==0x400d)MEM32(p)=1;
    else ERROR_RETURN(10042,5);
    RET(0,5);
}
static void enumIPX(void){
    static uint32_t name;
    unsigned p=A32(1),len=A32(2);
    if(!len || MEM32(len)<32 || !p){
        if(len)MEM32(len)=32;
        ERROR_RETURN(10055,3);
    }
    if(!name)name=hle_guest_strdup("IPX");
    uint32_t info[]={0x609,6,16,14,2,1000,576,name};
    memcpy(hle_ptr(p),info,sizeof info);
    RET(1,3);
}
static void ioControl(void){
    if(A32(1)==0x4004667f && A32(2)){receive();MEM32(A32(2))=pending;}
    else if(A32(1)!=0x8004667e)ERROR_RETURN(10022,3);
    RET(0,3);
}
static void selectAsync(void){
    if(A32(3)&1 || A32(0)==notify){notify=A32(0);hwnd=A32(1);message=A32(2);reading=A32(3)&1;}RET(0,4);
}
static void getError(void){RET(lastError,0);}
static void setError(void){lastError=A32(0);RETV(1);}
void __real_hle_ws_poll(void);
void __wrap_hle_ws_poll(void){
    if(!enabled){__real_hle_ws_poll();return;}
    receive();
    if(reading && pending)hle_post_message(hwnd,message,notify,1);
}

// Preserve the installed runtime's entire ordinary socket table unless
// this process was launched as part of a private session.
#define MAP(ord,name,fn) {"wsock32.dll#" #ord,fn},{#name,fn}
static const win32hle_shim adapter[]={
    MAP(1111,EnumProtocolsA,enumIPX),MAP(23,socket,startSocket),
    MAP(2,bind,bindSocket),MAP(3,closesocket,closeSocket),
    MAP(6,getsockname,socketName),MAP(7,getsockopt,getOpt),
    MAP(12,ioctlsocket,ioControl),MAP(17,recvfrom,recvPacket),
    MAP(20,sendto,sendPacket),MAP(21,setsockopt,setOpt),
    MAP(101,WSAAsyncSelect,selectAsync),MAP(111,WSAGetLastError,getError),
    MAP(112,WSASetLastError,setError),{NULL,NULL}
};
int __real_win32hle_register(const win32hle_shim *);
int __wrap_win32hle_register(const win32hle_shim *table){
    const char *setting;
    if(table!=win32hle_wsock32 || !(setting=getenv("AURORA_ROOM")))return __real_win32hle_register(table);
    enabled=1;trace=getenv("HLE_NETTRACE")!=NULL;
    char *hex;
    unsigned long p=strtoul(setting,&hex,10);
    if(p>0 && p<=65535 && *hex==':' && strlen(hex+1)==32){
        port=p;
        for(int i=0;i<16;i++){
            unsigned v;
            if(sscanf(hex+1+i*2,"%2x",&v)!=1){port=0;break;}
            token[i]=v;
        }
    }
    if(!port)fprintf(stderr,"[room] invalid local connection settings\n");
    static win32hle_shim entries[128];
    size_t i=0;
    for(;table[i].name;i++){
        if(i+1>=sizeof entries/sizeof entries[0])abort();
        entries[i]=table[i];
        for(int j=0;adapter[j].name;j++)if(!strcmp(adapter[j].name,entries[i].name)){
            entries[i].fn=adapter[j].fn;break;
        }
    }
    return __real_win32hle_register(entries);
}
