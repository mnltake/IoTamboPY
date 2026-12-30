#ifndef PROTOCOL_H
#define PROTOCOL_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <float.h>
#include "app_config.h"
typedef struct __attribute__((packed))
{
    uint8_t  targetAdressH;
    uint8_t  targetAdressL;
    uint8_t  targetChannel;
    uint16_t sensorID;
    uint16_t water_level;
    uint16_t bootCount;
    float    battery_mV;
    uint16_t no_water_hours;
} msgStruct;
#define FRAME_SIZE 15u
_Static_assert(sizeof(float)==4 && FLT_RADIX==2 && FLT_MANT_DIG==24 && FLT_MAX_EXP==128,"IEEE754 binary32 required");
_Static_assert(sizeof(msgStruct)==FRAME_SIZE,"packed frame is 15 bytes");
_Static_assert(offsetof(msgStruct,bootCount)==7 && offsetof(msgStruct,battery_mV)==9 && offsetof(msgStruct,no_water_hours)==13,"unexpected wire layout");
enum float_state { FLOAT_CLOSED, FLOAT_OPEN, FLOAT_FAULT };
static inline enum float_state float_state_from_adc(uint16_t x)
{
    if (x <= 700u) return FLOAT_CLOSED;
#if FLOAT_EOL_ENABLED
    if (x >= 1250u && x <= 2800u) return FLOAT_OPEN;
#else
    /* With the board's 10k pull-up and no EOL resistor, open contact = VSW.
       An open cable is electrically indistinguishable from an open contact. */
    if (x >= 3200u && x <= 4095u) return FLOAT_OPEN;
#endif
    return FLOAT_FAULT;
}
static inline uint16_t water_level_from_adc(uint16_t h, uint16_t l)
{
    enum float_state H = float_state_from_adc(h), L = float_state_from_adc(l);
    if (H == FLOAT_FAULT || L == FLOAT_FAULT) return 0;
    if (H == FLOAT_OPEN && L == FLOAT_CLOSED) return 0;
    if (H == FLOAT_OPEN && L == FLOAT_OPEN) return 100;
    return L == FLOAT_OPEN ? 50 : 0;
}
static inline void put16(uint8_t *p, uint16_t x)
{
    p[0]=(uint8_t)x; p[1]=(uint8_t)(x>>8);
}
static inline void make_frame(uint8_t *p, uint16_t id, uint16_t water, uint16_t boot_count, float mv)
{
    uint32_t bits;
    memcpy(&bits,&mv,sizeof(bits));
    p[0]=0; p[1]=0; p[2]=LORA_CHANNEL;
    put16(p+3,id);
    put16(p+5,water);
    put16(p+7,boot_count);
    for(unsigned i=0;i<4;i++)p[9+i]=(uint8_t)(bits>>(8u*i));
    put16(p+13,0); /* no_water_hours remains zero */
}
static inline uint16_t crc16(const uint8_t *p, size_t n)
{
    uint16_t c=0xffff;
    while(n--) {
        c ^= (uint16_t)*p++ << 8;
        for(unsigned i=0;i<8;i++) c=(c&0x8000u)?(uint16_t)((c<<1)^0x1021u):(uint16_t)(c<<1);
    }
    return c;
}
#endif
