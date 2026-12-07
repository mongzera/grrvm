#include "grrvm/protocol/ghp_v1.h"

#include "grrvm/program_transfer.h"

#include <string.h>

size_t ghp_v1_encoded_size(const ghp_v1_message* msg) {
    if (msg == NULL) return 0;
    /* magic(2) + version/origin/code/reserved(4) + payload_size(4) +
     * payload + crc(4) */
    size_t total = 2u + 4u + 4u + (size_t)msg->payload_size + 4u;
    if (total < (size_t)msg->payload_size) return 0; /* overflow */
    return total;
}

size_t ghp_v1_encode(const ghp_v1_message* msg, uint8_t* out, size_t capacity) {
    if (msg == NULL || out == NULL) return 0;
    if (msg->payload_size > 0 && msg->payload == NULL) return 0;

    size_t total = ghp_v1_encoded_size(msg);
    if (total == 0 || total > capacity) return 0;

    size_t p = 0;
    out[p++] = GHP_V1_MAGIC0;
    out[p++] = GHP_V1_MAGIC1;
    out[p++] = msg->version ? msg->version : GHP_V1_VERSION;
    out[p++] = msg->origin;
    out[p++] = msg->code;
    out[p++] = msg->reserved;

    /* payload_size little-endian */
    uint32_t sz = msg->payload_size;
    out[p++] = (uint8_t)(sz & 0xFFu);
    out[p++] = (uint8_t)((sz >> 8) & 0xFFu);
    out[p++] = (uint8_t)((sz >> 16) & 0xFFu);
    out[p++] = (uint8_t)((sz >> 24) & 0xFFu);

    if (msg->payload_size > 0) {
        memcpy(out + p, msg->payload, msg->payload_size);
        p += msg->payload_size;
    }

    /* CRC over version..payload (i.e. everything after the magic). */
    uint32_t crc = grr_crc32(out + 2, total - 2 - 4);
    out[p++] = (uint8_t)(crc & 0xFFu);
    out[p++] = (uint8_t)((crc >> 8) & 0xFFu);
    out[p++] = (uint8_t)((crc >> 16) & 0xFFu);
    out[p++] = (uint8_t)((crc >> 24) & 0xFFu);

    return p;
}

int ghp_v1_decode(const uint8_t* data, size_t length, ghp_v1_message* msg) {
    if (data == NULL || msg == NULL) return -1;
    /* Minimum: magic(2)+version/origin/code/reserved(4)+size(4)+crc(4) */
    if (length < 2u + 4u + 4u + 4u) return -1;
    if (data[0] != GHP_V1_MAGIC0 || data[1] != GHP_V1_MAGIC1) return -1;

    memset(msg, 0, sizeof(*msg));
    msg->version = data[2];
    msg->origin  = data[3];
    msg->code    = data[4];
    msg->reserved = data[5];

    uint32_t sz = (uint32_t)data[6]
                | ((uint32_t)data[7] << 8)
                | ((uint32_t)data[8] << 16)
                | ((uint32_t)data[9] << 24);
    msg->payload_size = sz;

    size_t header = 2u + 4u + 4u; /* magic + v/o/c/r + size */
    if (header + (size_t)sz + 4u > length) return -1;

    msg->payload = (sz > 0) ? (data + header) : NULL;

    /* Verify CRC. */
    uint32_t got = (uint32_t)data[header + sz]
                 | ((uint32_t)data[header + sz + 1] << 8)
                 | ((uint32_t)data[header + sz + 2] << 16)
                 | ((uint32_t)data[header + sz + 3] << 24);
    uint32_t calc = grr_crc32(data + 2, 4u + 4u + (size_t)sz);
    if (got != calc) return -1;

    if (msg->version == 0) msg->version = GHP_V1_VERSION;
    return 0;
}