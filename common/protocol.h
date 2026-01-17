
// common/protocol.h
#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---- wire format constants ----
enum {
    UD_MAGIC        = 0xA55A5AA5u,
    UD_PAYLOAD_SIZE = 4096u,      // BLOCK
    UD_HEADER_SIZE  = 8u,         // MAGIC(4) + SEQ(4)
    UD_CRC_SIZE     = 4u,
    UD_FRAME_SIZE   = UD_HEADER_SIZE + UD_PAYLOAD_SIZE + UD_CRC_SIZE
};

// ---- endian helpers (little-endian wire) ----
static inline uint32_t ud_le32_load(const uint8_t b[4]) {
    return (uint32_t)b[0]
        | ((uint32_t)b[1] << 8)
        | ((uint32_t)b[2] << 16)
        | ((uint32_t)b[3] << 24);
}
static inline void ud_le32_store(uint8_t b[4], uint32_t v) {
    b[0] = (uint8_t)(v & 0xFF);
    b[1] = (uint8_t)((v >> 8) & 0xFF);
    b[2] = (uint8_t)((v >> 16) & 0xFF);
    b[3] = (uint8_t)((v >> 24) & 0xFF);
}

// CRC32(IEEE, poly 0xEDB88320) を使う、など “取り決め” をコメントで明記
// CRC input: header8 (MAGIC little-endian + SEQ little-endian) + payload

#ifdef __cplusplus
}
#endif
