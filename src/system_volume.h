#ifndef SYSTEM_VOLUME_H
#define SYSTEM_VOLUME_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint64_t total;
    uint64_t free;
    unsigned percent;
} system_volume_usage_t;

static inline bool system_volume_usage(uint64_t blocks, uint64_t free, uint32_t size,
                                      system_volume_usage_t* usage)
{
    if (size == 0 || blocks == 0 || free > blocks || blocks > UINT64_MAX / size)
        return false;

    usage->total = blocks * size;
    usage->free = free * size;
    usage->percent = (unsigned)((double)(blocks - free) * 100.0 / (double)blocks);
    return true;
}

#endif
