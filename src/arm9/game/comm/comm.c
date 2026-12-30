// flags: -O4,p
#include "include/comm_queue.h"
#include "include/comm_state.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/cache.h"
#include "include/repeat_timer.h"
#include "include/comm_port.h"
#include "include/drawing_packet.h"
#include "include/melody.h"
#include "include/comm_link.h"
#include "include/nitro/os/interrupt.h"
#include "include/game_common.h"
#include "include/msl_string.h"
#include "include/clock.h"
#include "include/chat_scene.h"
#include "include/TextLayoutEngine.h"
#include "include/owner_info.h"

/* Clears the room flag, optionally leaves the room, then wipes the peer table. */
#pragma push
#pragma dont_inline on
void Comm_ResetPeers(BOOL leave)
{
    G_023a0f0c = FALSE;
    if (leave) {
        Comm_LeaveRoom();
    }
    MIi_CpuClearFast(0, G_023a0f70, sizeof(G_023a0f70));
    DC_StoreRange(G_023a0f70, sizeof(G_023a0f70));
    CommQueue_Init();
}
#pragma pop

#pragma push
#pragma opt_lifetimes off
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

typedef struct { u8 address[COMM_PEER_COUNT][MAC_ADDRESS_LENGTH]; } PeerMacTable;
extern PeerMacTable G_023a0f10;
extern void CommQueue_SyncReadable(void);
extern void CommQueue_SyncWritten(void);
extern CommSlot *CommQueue_Pop(void);
extern void Comm_RegisterPeer(const u8 *macAddress, const CommProfile *profile, BOOL joined);
extern CommPeer *Comm_FindPeer(const u8 *macAddress);
extern BOOL ChatComm_SendProfile(BOOL leaving);
extern void ChatLog_AddDrawing(u8 *image, int size, int kind, u16 *nickname);
extern void SubTextSlot_UpdateMembers(void);

static inline BOOL IsSameMac(const u8 *a, const u8 *b)
{
    return memcmp(a, b, MAC_ADDRESS_LENGTH) == 0 ? TRUE : FALSE;
}

static inline void ReadPeerMacTable(void)
{
    u32 saved = OS_DisableInterrupts();
    MI_CpuCopy8(CommLink_GetPeerMacTable(), &G_023a0f10, sizeof(G_023a0f10));
    OS_RestoreInterrupts(saved);
}

static inline void ReceiveDrawing(const DrawingPacket *packet, int size)
{
    CommPeer *peer;
    int i;

    if (!IsSameMac(packet->macAddress, Comm_GetMacAddress())) {
        peer = Comm_FindPeer(packet->macAddress);
        if (peer != NULL) {
            ChatSound_PlayMelody(&packet->melody);
            ChatLog_AddDrawing((u8 *)packet->image, size, peer->profile.unk_48, peer->profile.name);
        } else {
            ReadPeerMacTable();
            for (i = 0; i < COMM_PEER_COUNT; i++) {
                if (IsSameMac(packet->macAddress, G_023a0f10.address[i])) {
                    Comm_ResetPeers(FALSE);
                }
            }
        }
    }
}

static inline BOOL IsPeerPresent(const u8 *macAddress)
{
    BOOL present = FALSE;
    int i;

    for (i = 0; i < COMM_PEER_COUNT; i++) {
        if (IsSameMac(macAddress, G_023a0f10.address[i])) {
            present = TRUE;
        }
    }
    return present;
}

static inline void PeerLeft(CommPeer *peer)
{
    u16 text[128];
    u16 name[32];

    wcsncpy(name, peer->profile.name, 10);
    name[10] = 0;
    TextLayout_DrawGlyph(text, *App_GetRoom(), name);
    if (!IsSameMac(Comm_GetMacAddress(), peer->macAddress)) {
        ChatLog_AddMessage(text, 0x11);
    }
    MIi_CpuClearFast(0, peer, sizeof(CommPeer));
    peer->active = 0;
    SubTextSlot_UpdateMembers();
}

void ChatComm_Update(void)
{
    CommSlot *slot;
    DrawingPacket *packet;
    int i;
    int count;
    int size;
    int state;
    int j;

    CommQueue_SyncReadable();
    count = G_023bd5c0.written;
    for (i = 0; i < count; i++) {
        slot = CommQueue_Pop();
        if (slot == NULL) {
            break;
        }
        size = slot->length;
        if (size != 0) {
            packet = (DrawingPacket *)slot->data;
            if (packet->kind == DRAWING_PACKET_KIND) {
                switch (packet->version) {
                case 0:
                    Comm_RegisterPeer(packet->macAddress, (CommProfile *)&packet->melody, TRUE);
                    MIi_CpuClearFast(0, slot, COMM_SLOT_DATA_SIZE);
                    break;
                case 1:
                    Comm_RegisterPeer(packet->macAddress, (CommProfile *)&packet->melody, FALSE);
                    MIi_CpuClearFast(0, slot, COMM_SLOT_DATA_SIZE);
                    break;
                case 2:
                    ReceiveDrawing(packet, slot->length - 0x24);
                    MIi_CpuClearFast(0, slot, COMM_SLOT_DATA_SIZE);
                    break;
                }
            }
            slot->length = 0;
        }
    }
    CommQueue_SyncWritten();
    switch (G_023a0f0c) {
    case 0:
        if (Comm_GetState() == 6 || Comm_GetState() == 7) {
            G_023a0f0c = 1;
        }
        break;
    case 1:
    case 2:
        if (Comm_GetState() != 6 && Comm_GetState() != 7) {
            G_023a0f0c = 0;
        }
        break;
    }
    if (G_023a0f0c == 1) {
        if (ChatComm_SendProfile(TRUE)) {
            G_023a0f0c = 2;
        }
    }
    state = Comm_GetState();
    if (state != 8 && state != 9 && state != 10) {
        ReadPeerMacTable();
        for (i = 0; i < COMM_PEER_COUNT; i++) {
            if (G_023a0f70[i].active == COMM_PEER_KNOWN) {
                if (!IsPeerPresent(G_023a0f70[i].macAddress)) {
                    PeerLeft(&G_023a0f70[i]);
                }
            }
        }
    }
    for (j = 0; j < COMM_PEER_COUNT; j++) {
        if (G_023a0f70[j].active == COMM_PEER_JOINED) {
            if (ChatComm_SendProfile(FALSE)) {
                G_023a0f70[j].active = COMM_PEER_KNOWN;
            }
        }
    }
    Comm_GetState();
}
#pragma pop

/* 0 no failure, 1 the link failed (states 12, 13), 2 ended for good (14). */
int Comm_GetFailureKind(void)
{
    switch (Comm_GetState()) {
    case COMM_STATE_FAILED:
    case 13:
        return 1;
    case COMM_STATE_ENDED:
        return 2;
    default:
        return 0;
    }
}

#define PAD_BUTTON_L    0x0200
#define PAD_KEY_UP      0x0040
#define PAD_KEY_LEFT    0x0020
#define PAD_KEY_DOWN    0x0080
#define PAD_KEY_RIGHT   0x0010

void Comm_SendDrawing(const u8 *image, int size)
{
    DrawingPacket *packet;

    if (CommPort_CanSend()) {
        packet = (DrawingPacket *)G_023a1500;
        MIi_CpuClearFast(0, packet, COMM_PACKET_BUFFER_SIZE);
        MI_CpuCopy8(Comm_GetMacAddress(), packet->macAddress, sizeof(packet->macAddress));
        packet->kind = DRAWING_PACKET_KIND;
        packet->version = DRAWING_PACKET_VERSION;
        MI_CpuCopy8(&G_0233ae70, &packet->melody, sizeof(Melody));
        if (Input_GetHeld(PAD_BUTTON_L)) {
            if (Input_GetHeld(PAD_KEY_UP)) {
                MI_CpuCopy8(&G_0233ae8c, &packet->melody, sizeof(Melody));
            } else if (Input_GetHeld(PAD_KEY_LEFT)) {
                MI_CpuCopy8(&G_0233aea6, &packet->melody, sizeof(Melody));
            } else if (Input_GetHeld(PAD_KEY_DOWN)) {
                MI_CpuCopy8(&G_0233aec0, &packet->melody, sizeof(Melody));
            } else if (Input_GetHeld(PAD_KEY_RIGHT)) {
                MI_CpuCopy8(&G_0233aeda, &packet->melody, sizeof(Melody));
            }
        }
        MI_CpuCopy8(image, packet->image, size);
        DC_StoreRange(packet, COMM_PACKET_BUFFER_SIZE);
        if (!CommPort_Send(packet, size + 0x24)) {     /* a refused send is simply dropped */
            return;
        }
    }
}

#pragma push
#pragma optimize_for_size on

BOOL Comm_CanSend(void)
{
    if (Comm_GetState() == 6 || Comm_GetState() == 7) {
        return CommPort_CanSend();
    }
    if (Comm_GetState() == 3 || Comm_GetState() == 4 || Comm_GetState() == 5 ||
        Comm_GetState() == 8 || Comm_GetState() == 2) {
        return TRUE;
    }
    return FALSE;
}
#pragma pop

int Comm_LinkLevelToBars(int v) {
    switch (v) {
        case 0: return 0;
        case 1: return 1;
        case 2: return 2;
        case 3: return 3;
        case 4: return 3;
        case 5: return 0;
        default: return 0;
    }
}

CommPeer *Comm_GetPeer(int index)
{
    return &G_023a0f70[index];
}

#pragma push
#pragma optimize_for_size on

#define MAC_ADDRESS_LENGTH 6

typedef struct {
    u8 macAddress[MAC_ADDRESS_LENGTH];
    u8 data[0x4e];
    s32 kind;               /* 0x54 */
} CommPacket;

/* Returns the payload of a kind-2 packet unless it came from this console. */
u8 *Comm_GetPeerPayload(CommPacket *packet)
{
    if (packet->kind == 2 && !IsSameMac(Comm_GetMacAddress(), packet->macAddress)) {
        return packet->data;
    }
    return NULL;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

void Greeting_Show(void)
{
    u32 *format = App_GetRoom();
    u16 text[0x80];
    RTCDate today;

    TextLayout_DrawText(text, *format, Owner_LoadNickname());
    ChatLog_AddMessage(text, 0x10);
    Clock_GetDate(&today);
    if (today.month == OWNER_BIRTHDAY->month && today.day == OWNER_BIRTHDAY->day) {
        TextLayout_SetFont(text, Owner_LoadNickname());
        ChatLog_AddMessage(text, 0x12);
    }
}
#pragma pop

#pragma push
#pragma optimize_for_size on

#define PACKET_PROFILE 3

/* What a console sends about its owner when it enters or leaves a room. */
typedef struct {
    u8 type;
    u8 joining;
    u8 macAddress[6];
    u16 nickname[10];       /* 0x08 */
    u16 comment[0x1a];      /* 0x1c */
    u16 color;              /* 0x50 */
    u8 birthMonth;          /* 0x52 */
    u8 birthDay;            /* 0x53 */
} ProfilePacket;

BOOL ChatComm_SendProfile(BOOL leaving)
{
    ProfilePacket *packet;

    if (CommPort_CanSend()) {
        packet = (ProfilePacket *)G_023a1500;
        MIi_CpuClearFast(0, packet, COMM_PACKET_BUFFER_SIZE);
        MI_CpuCopy8(Comm_GetMacAddress(), packet->macAddress, sizeof(packet->macAddress));
        packet->type = PACKET_PROFILE;
        if (leaving) {
            packet->joining = FALSE;
        } else {
            packet->joining = TRUE;
        }
        wcsncpy(packet->nickname, Owner_LoadNickname(), 10);
        wcsncpy(packet->comment, Owner_LoadComment(), 0x1a);
        packet->color = Owner_GetFavoriteColor();
        packet->birthMonth = OWNER_BIRTHDAY->month;
        packet->birthDay = OWNER_BIRTHDAY->day;
        DC_StoreRange(packet, COMM_PACKET_BUFFER_SIZE);
        if (CommPort_Send(packet, sizeof(ProfilePacket))) {
            return TRUE;
        }
    }
    return FALSE;
}
#pragma pop

void ChatComm_OnReceive(u16 aid, const void *data, u32 length)
{
    CommSlot *slot = CommQueue_Push();

    MIi_CpuClearFast(0, slot, sizeof(slot->data));
    MIi_CpuCopyFast(data, slot, length);
    slot->length = length;
}

#pragma push
#pragma optimize_for_size on

#define MESSAGE_KIND_JOIN       0x10
#define MESSAGE_KIND_BIRTHDAY   0x12

typedef struct {
    u16 half[3];
} MacWords;

CommPeer *Comm_FindPeer(const u8 *macAddress);
void SubTextSlot_UpdateMembers(void);

static inline BOOL IsOwnMac(const u8 *macAddress)
{
    return memcmp(Comm_GetMacAddress(), macAddress, MAC_ADDRESS_LENGTH) == 0 ? TRUE : FALSE;
}

static inline CommPeer *FindFreePeer(void)
{
    int i;

    for (i = 0; i < COMM_PEER_COUNT; i++) {
        if (G_023a0f70[i].active == 0) {
            return &G_023a0f70[i];
        }
    }
    return NULL;
}

void Comm_RegisterPeer(const u8 *macAddress, const CommProfile *profile, BOOL joined)
{
    CommPeer *peer = Comm_FindPeer(macAddress);
    u16 text[0x82];
    u16 name[10];
    RTCDate today;

    if (peer == NULL) {
        wcsncpy(name, profile->name, 10);
        text[0] = 0;
        TextLayout_DrawText(&text[1], *App_GetRoom(), name);
        if (joined && !IsOwnMac(macAddress)) {
            ChatLog_AddMessage(&text[1], MESSAGE_KIND_JOIN);
            Clock_GetDate(&today);
            if (profile->birthMonth == today.month && profile->birthDay == today.day) {
                TextLayout_SetFont(&text[1], name);
                ChatLog_AddMessage(&text[1], MESSAGE_KIND_BIRTHDAY);
            }
        }
        peer = FindFreePeer();
    }
    if (peer != NULL) {
        *(MacWords *)peer->macAddress = *(const MacWords *)macAddress;
        peer->profile = *profile;
        peer->active = joined ? COMM_PEER_JOINED : COMM_PEER_KNOWN;
        if (peer->active == COMM_PEER_KNOWN) {
            SubTextSlot_UpdateMembers();
        }
    }
}
#pragma pop

#pragma push
#pragma optimize_for_size on

CommPeer *Comm_FindPeer(const u8 *macAddress)
{
    int i;
    CommPeer *peer;

    for (i = 0; i < COMM_PEER_COUNT; i++) {
        peer = &G_023a0f70[i];
        if (peer->active && IsSameMac(macAddress, peer->macAddress)) {
            return peer;
        }
    }
    return NULL;
}
#pragma pop
