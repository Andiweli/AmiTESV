/* The device interface of AHI (ahi.device), as far as audio_amiga.c needs it. */
#ifndef DEVICES_AHI_H
#define DEVICES_AHI_H
#include <exec/io.h>
#include <utility/tagitem.h>
struct AHIRequest {
    struct IOStdReq ahir_Std;
    UWORD ahir_Version; /* wanted version, set before OpenDevice */
    UWORD ahir_Pad1;
    ULONG ahir_Private[2];
    ULONG ahir_Type, ahir_Frequency;
    LONG ahir_Volume, ahir_Position; /* 16.16 */
    struct AHIRequest *ahir_Link; /* played after this one */
};
#define AHIST_S16S 3ul

/* its database of audio modes; the base is the open device */
#define AHI_INVALID_ID 0xFFFFFFFFul
#define AHIDB_Name (TAG_USER + 0x8000u + 109u)
#define AHIDB_Bits (TAG_USER + 110u)
#define AHIDB_BufferLen (TAG_USER + 122u) /* room for the name */
#define AHIDB_Realtime (TAG_USER + 125u)
static inline LONG ahi_attrs(void *base, ULONG mode, struct TagItem *tags) { /* AHI_GetAudioAttrsA */
    register void *a6 __asm("a6") = base;
    register ULONG d0 __asm("d0") = mode;
    register void *a2 __asm("a2") = NULL;
    register struct TagItem *a1 __asm("a1") = tags;
    __asm volatile("jsr %%a6@(-108:W)" : "+d"(d0), "+a"(a1) : "a"(a6), "a"(a2) : "d1", "a0", "fp0", "fp1", "cc", "memory");
    return (WORD)d0;
}
static inline ULONG ahi_best(void *base, struct TagItem *tags) { /* AHI_BestAudioIDA */
    register void *a6 __asm("a6") = base;
    register ULONG d0 __asm("d0");
    register struct TagItem *a1 __asm("a1") = tags;
    __asm volatile("jsr %%a6@(-114:W)" : "=d"(d0), "+a"(a1) : "a"(a6) : "d1", "a0", "fp0", "fp1", "cc", "memory");
    return d0;
}
#endif
