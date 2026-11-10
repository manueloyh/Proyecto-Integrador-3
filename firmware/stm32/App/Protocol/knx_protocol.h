#ifndef SHB_KNX_PROTOCOL_H
#define SHB_KNX_PROTOCOL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef enum { SHB_GROUP_READ, SHB_GROUP_RESPONSE, SHB_GROUP_WRITE } ShbKnxOperation;
typedef struct {
    uint16_t source, destination;
    ShbKnxOperation operation;
    uint8_t size, value;
} ShbKnxGroup;
/* Restricted standard group TP, unnumbered TPCI, DPT 1.x or 5.001 only. */
bool shb_knx_decode(const uint8_t *tp, size_t length, ShbKnxGroup *out);
size_t shb_knx_encode(const ShbKnxGroup *group, bool scaling, uint8_t out[10]);
#endif
