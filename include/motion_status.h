#ifndef DESKSENSE_MOTION_STATUS_H
#define DESKSENSE_MOTION_STATUS_H

#include "sensor_snapshot.h"

typedef bool (*MotionStatus_Transmit)(const uint8_t *data, uint16_t length);

/* A NULL snapshot reports an empty queue. The cursor advances only if all
 * lines for the same snapshot were transmitted successfully. */
bool MotionStatus_Report(const MotionSnapshot *snapshot, uint32_t now,
                          unsigned long stack_bytes, MotionEventCursor *cursor,
                          MotionStatus_Transmit transmit);

#endif
