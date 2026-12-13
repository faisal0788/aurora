/* The local 32-bit decoder uses native file handles. The SDL host keeps
 * its own file table, so translate the handle at the open boundary. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#include <stdint.h>
#include <stdio.h>
#include "win32hle.h"
static HMODULE decoder;
static FARPROC decoder_fn(const char *name) {
    if (!decoder) {
        char file[MAX_PATH];
        if (GetFullPathNameA("binkw32.dll",sizeof file,file,NULL))
            decoder=LoadLibraryExA(file,NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    }
    FARPROC fn=decoder ? GetProcAddress(decoder,name) : NULL;
    if (!fn) {
        fprintf(stderr,"[movies] Missing game decoder function %s\n",name);
        exit(1);
    }
    return fn;
}
typedef uint32_t U;
typedef U (WINAPI *Func1)(U);
typedef U (WINAPI *Func2)(U,U);
typedef U (WINAPI *Func3)(U,U,U);
typedef U (WINAPI *Func7)(U,U,U,U,U,U,U);
static void open_movie(void) {
    U source=A32(0), flags=A32(1);
    char path[1024];
    if (flags & 0x00800000u) {
        int fd=hle_file_fd(source);
        if (fd<0) RET(0,2);
        source=(U)_get_osfhandle(fd);
    } else {
        hle_host_path(ASTR(0),path,sizeof path);
        source=(U)path;
    }
    U movie=((Func2)decoder_fn("_BinkOpen@8"))(source,flags);
    if (!movie) {
        fprintf(stderr,"[movies] Cannot open movie with flags %08x\n",flags);
        /* The menu reads width and height even if an intro is missing. */
        U *blank=hle_alloc(128);
        blank[0]=632; blank[1]=570; blank[2]=blank[3]=1;
        blank[5]=15; blank[6]=1; blank[9]=0x41554d56;
        RETP(blank,2);
    }
    static int first=1;
    if(first && !getenv("AURORA_LOGO")) ((U*)movie)[2]=1;
    first=0;
    RET(movie,2);
}
static int blank(void) { return !A32(0) || ((U *)APTR(0))[9]==0x41554d56; }
static void close_movie(void) {
    if (blank()) { if (A32(0)) hle_free(APTR(0)); }
    else ((void (WINAPI*)(U))decoder_fn("_BinkClose@4"))(A32(0));
    RETV(1);
}
static void next_frame(void) {
    if (!blank()) ((void (WINAPI*)(U))decoder_fn("_BinkNextFrame@4"))(A32(0));
    RETV(1);
}
static void copy_frame(void) {
    if (blank()) RET(0,7);
    RET(((Func7)decoder_fn("_BinkCopyToBuffer@28"))(A32(0),A32(1),A32(2),A32(3),A32(4),A32(5),A32(6)),7);
}
static void do_frame(void) { RET(blank()?0:((Func1)decoder_fn("_BinkDoFrame@4"))(A32(0)),1); }
static void wait_frame(void) { RET(blank()?0:((Func1)decoder_fn("_BinkWait@4"))(A32(0)),1); }
static void pause_frame(void) { RET(blank()?0:((Func2)decoder_fn("_BinkPause@8"))(A32(0),A32(1)),2); }
static void set_volume(void) { if(!blank()) ((Func2)decoder_fn("_BinkSetVolume@8"))(A32(0),A32(1)); RETV(2); }
static void seek_frame(void) { if(!blank()) ((Func3)decoder_fn("_BinkGoto@12"))(A32(0),A32(1),A32(2)); RETV(3); }
static void sound_system(void) {
    RET(((Func2)decoder_fn("_BinkSetSoundSystem@8"))((U)decoder_fn("_BinkOpenDirectSound@4"),0),2);
}
static void direct_sound(void) { RET(0,1); }
static void get_error(void) { RET(((U (WINAPI*)(void))decoder_fn("_BinkGetError@0"))(),0); }
static void surface(void) {
    uint8_t *px; int w,h,pitch,bpp;
    if(!hle_dd_surface_pixels(A32(0), &px,&w,&h,&pitch,&bpp)) RET(0xffffffffu,1);
    RET(bpp==16?10u:bpp==32?3u:bpp==24?1u:0u,1);
}
const win32hle_shim win32hle_bink[]={
    {"_BinkOpen@8",open_movie},{"_BinkClose@4",close_movie},{"_BinkDoFrame@4",do_frame},
    {"_BinkNextFrame@4",next_frame},{"_BinkWait@4",wait_frame},{"_BinkCopyToBuffer@28",copy_frame},
    {"_BinkGoto@12",seek_frame},{"_BinkPause@8",pause_frame},{"_BinkSetVolume@8",set_volume},
    {"_BinkGetError@0",get_error},{"_BinkSetSoundSystem@8",sound_system},
    {"_BinkOpenDirectSound@4",direct_sound},{"_BinkDDSurfaceType@4",surface},{0,0}
};
