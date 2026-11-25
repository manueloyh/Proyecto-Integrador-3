#ifndef SHB_KNX_PROTOCOL_H
#define SHB_KNX_PROTOCOL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef enum { SHB_GROUP_READ, SHB_GROUP_RESPONSE, SHB_GROUP_WRITE } ShbKnxOperation;
typedef struct {
    uint16_t source, destination;
    ShbKnxOperation operation;
    /* Decode: 0=Read, 6=inline data, 8=one byte. GA mapping supplies the DPT.
     * Encode: 0=Read, 1/4=typed inline data, 8=one byte. */
    uint8_t size, value;
} ShbKnxGroup;
/* Standard group TP with unnumbered TPCI, including the TP check byte. */
bool shb_knx_decode(const uint8_t *tp, size_t length, ShbKnxGroup *out);
size_t shb_knx_encode(const ShbKnxGroup *group, uint8_t out[10]);
#endif
