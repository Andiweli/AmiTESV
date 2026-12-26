/* The device interface of AHI (ahi.device), as far as audio_amiga.c needs it. */
#ifndef DEVICES_AHI_H
#define DEVICES_AHI_H
#include <exec/io.h>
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
#endif
