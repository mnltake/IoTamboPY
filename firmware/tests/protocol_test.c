#include "protocol.h"
#include "counter.h"
#include <assert.h>
#include <string.h>
int main(void)
{
    uint8_t f[FRAME_SIZE];
    make_frame(f,123,50,1,2800.0f);
    const uint8_t expected[]={0,0,0,0x7b,0,0x32,0,1,0,0,0,0x2f,0x45,0,0};
    assert(sizeof(expected)==FRAME_SIZE && memcmp(f,expected,FRAME_SIZE)==0);
    make_frame(f,123,100,65535u,2500.5f);
    assert(f[7]==0xff && f[8]==0xff && f[13]==0 && f[14]==0);
    assert(f[9]==0x00 && f[10]==0x48 && f[11]==0x1c && f[12]==0x45);
    assert(float_state_from_adc(0)==FLOAT_CLOSED);
    assert(float_state_from_adc(700)==FLOAT_CLOSED);
    assert(float_state_from_adc(701)==FLOAT_FAULT);
    assert(float_state_from_adc(4096)==FLOAT_FAULT);
    assert(water_level_from_adc(0,0)==0);
#if FLOAT_EOL_ENABLED
    assert(float_state_from_adc(1250)==FLOAT_OPEN);
    assert(float_state_from_adc(2800)==FLOAT_OPEN);
    assert(float_state_from_adc(2801)==FLOAT_FAULT);
    assert(water_level_from_adc(0,2048)==50);
    assert(water_level_from_adc(2048,2048)==100);
    assert(water_level_from_adc(2048,0)==0);
    assert(water_level_from_adc(4095,2048)==0);
    assert(water_level_from_adc(0,4095)==0);
    assert(water_level_from_adc(1000,2048)==0);
#else
    assert(float_state_from_adc(2048)==FLOAT_FAULT);
    assert(float_state_from_adc(3199)==FLOAT_FAULT);
    assert(float_state_from_adc(3200)==FLOAT_OPEN);
    assert(float_state_from_adc(4095)==FLOAT_OPEN);
    assert(water_level_from_adc(0,4095)==50);
    assert(water_level_from_adc(4095,4095)==100);
    assert(water_level_from_adc(4095,0)==0); /* physically inconsistent */
    assert(water_level_from_adc(2000,4095)==0);
    assert(water_level_from_adc(0,2000)==0);
#endif
    assert(crc16((const uint8_t*)"123456789",9)==0x29b1);
    uint32_t w[4];
    count_record_make(w,65536u);
    assert(count_record_valid(w) && (uint16_t)w[1]==0);
    w[1]^=1u;assert(!count_record_valid(w));
    count_record_make(w,0xffffffffu);assert(count_record_valid(w));
    assert(count_is_newer(0,0xffffffffu));
    assert(!count_is_newer(0xffffffffu,0));
    assert(!count_is_newer(1,1));
    assert(count_next_slot(COUNT_PAGE_COUNT)==0);
    assert(count_next_slot(0)==1 && count_next_slot(1)==2 && count_next_slot(2)==3 && count_next_slot(3)==0);
    return 0;
}
