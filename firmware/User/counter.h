#ifndef COUNTER_H
#define COUNTER_H
#include <stdint.h>
#include <stdbool.h>
#include "protocol.h"
#define COUNT_MAGIC 0x434e5432u
#define COUNT_PAGE_COUNT 4u
#define COUNT_PAGE_BASE 0x08004C00u
#define COUNT_PAGE_BYTES 128u
/* First four words of each page: magic, cumulative count, complement, CRC16. */
static inline void count_record_make(uint32_t *w,uint32_t total)
{
    w[0]=COUNT_MAGIC; w[1]=total; w[2]=~total;
    w[3]=crc16((const uint8_t*)w,12);
}
static inline bool count_record_valid(const uint32_t *w)
{
    return w[0]==COUNT_MAGIC && w[2]==~w[1] && w[3]==crc16((const uint8_t*)w,12);
}
/* Valid across uint32 rollover, assuming live records span <2^31 counts. */
static inline bool count_is_newer(uint32_t a,uint32_t b)
{
    uint32_t delta=a-b;
    return delta!=0u && delta<0x80000000u;
}
static inline uint32_t count_next_slot(uint32_t current)
{
    return current<COUNT_PAGE_COUNT?(current+1u)%COUNT_PAGE_COUNT:0u;
}
#endif
