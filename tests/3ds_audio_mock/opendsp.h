#pragma once
#include <3ds.h>
static inline Result opendspInit(void) {mock_opendsp_starts++;return mock_opendsp_result;}
static inline void opendspExit(void) {mock_opendsp_stops++;}
