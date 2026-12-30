#ifndef DRAWING_PACKET_H
#define DRAWING_PACKET_H

#include "include/melody.h"

#define DRAWING_PACKET_KIND     3
#define DRAWING_PACKET_VERSION  2

/* A finished drawing as it is sent to the room. */
typedef struct {
    u8 kind;
    u8 version;
    u8 macAddress[6];
    Melody melody;                      /* 0x08: played when the drawing arrives */
    u8 pad_22[2];
    u8 image[1];                        /* 0x24 */
} DrawingPacket;

#endif
