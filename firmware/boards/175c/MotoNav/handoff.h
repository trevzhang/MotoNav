#pragma once
#include <stdint.h>

#define GPS_COOKIE UINT32_C(0x47505331)
typedef struct {
    uint32_t request;
    uint32_t inverse;
} gps_handoff_t;
