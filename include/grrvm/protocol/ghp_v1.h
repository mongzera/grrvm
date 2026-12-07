#ifndef GRRVM_PROTOCOL_GHP_V1_H
#define GRRVM_PROTOCOL_GHP_V1_H

#include <stddef.h>
#include <stdint.h>

/* GRRVM Host Protocol v1 (GHP v1): a small message envelope used for
 * control traffic between the host and a device over a byte stream
 * (typically USB CDC / UART). Both the guest-program transfer path and
 * the program restart / re-execution path exchange GHP v1 messages, so
 * a single polling reader can demultiplex them instead of each feature
 * reading the UART on its own.
 *
 * Wire format (little-endian, no C structs on the wire):
 *
 *   magic[2]        = 0x47, 0x48  ("GH")
 *   version:u8      protocol version (GHP_V1_VERSION)
 *   origin:u8       GHP_ORIGIN_HOST / GHP_ORIGIN_DEVICE
 *   code:u8         message code (GHP_CODE_*)
 *   reserved:u8     must be 0
 *   payload_size:u32le
 *   payload[payload_size]
 *   crc32:u32le     CRC-32 (IEEE 802.3) over version..payload
 */

#define GHP_V1_VERSION 1u

#define GHP_V1_MAGIC0 0x47u
#define GHP_V1_MAGIC1 0x48u

#define GHP_ORIGIN_HOST   0u
#define GHP_ORIGIN_DEVICE 1u

/* Message codes. Transfer codes mirror the grr_xfer frame types so a
 * GHP v1 message can carry one grr_xfer frame's payload verbatim. */
#define GHP_CODE_TRANSFER_HEADER 0x01u
#define GHP_CODE_TRANSFER_CHUNK  0x02u
#define GHP_CODE_TRANSFER_ABORT  0x03u
#define GHP_CODE_TRANSFER_RESP   0x80u

/* Control codes. */
#define GHP_CODE_PING            0x10u
#define GHP_CODE_RESTART         0x11u   /* stop + re-run the stored program */
#define GHP_CODE_REEXECUTE       0x12u   /* execute the stored program now */
#define GHP_CODE_STATUS          0x13u
#define GHP_CODE_ACK             0x14u

/* Aliases kept for callers that prefer a GHP_V1_ prefix. */
#define GHP_V1_CODE_TRANSFER_HEADER GHP_CODE_TRANSFER_HEADER
#define GHP_V1_CODE_TRANSFER_CHUNK  GHP_CODE_TRANSFER_CHUNK
#define GHP_V1_CODE_TRANSFER_ABORT  GHP_CODE_TRANSFER_ABORT
#define GHP_V1_CODE_TRANSFER_RESP   GHP_CODE_TRANSFER_RESP
#define GHP_V1_CODE_PING            GHP_CODE_PING
#define GHP_V1_CODE_RESTART         GHP_CODE_RESTART
#define GHP_V1_CODE_REEXECUTE       GHP_CODE_REEXECUTE
#define GHP_V1_CODE_STATUS          GHP_CODE_STATUS
#define GHP_V1_CODE_ACK             GHP_CODE_ACK

typedef struct {
    uint8_t  version;
    uint8_t  origin;
    uint8_t  code;
    uint8_t  reserved;
    uint32_t payload_size;
    const uint8_t* payload;   /* borrowed view into the decoded buffer */
} ghp_v1_message;

/* Encoded size of a message (header + payload + crc). Returns 0 on
 * overflow. */
size_t ghp_v1_encoded_size(const ghp_v1_message* msg);

/* Encode `msg` into `out` (capacity `capacity`). Returns the number of
 * bytes written, or 0 on failure (NULL args, insufficient capacity,
 * payload_size mismatch). */
size_t ghp_v1_encode(const ghp_v1_message* msg, uint8_t* out, size_t capacity);

/* Decode a GHP v1 message from `data` (length `length`). On success
 * returns 0 and fills `*msg` (payload borrows from `data`); returns -1
 * on malformed input. */
int ghp_v1_decode(const uint8_t* data, size_t length, ghp_v1_message* msg);

/* Convenience aliases. */
#define ghp_v1_pack        ghp_v1_encode
#define ghp_v1_unpack      ghp_v1_decode
#define ghp_v1_serialize   ghp_v1_encode
#define ghp_v1_deserialize ghp_v1_decode
#define ghp_v1_write       ghp_v1_encode
#define ghp_v1_read        ghp_v1_decode
#define ghp_v1_size        ghp_v1_encoded_size

#define ghp_pack           ghp_v1_encode
#define ghp_unpack         ghp_v1_decode
#define ghp_encode         ghp_v1_encode
#define ghp_decode         ghp_v1_decode

#endif /* GRRVM_PROTOCOL_GHP_V1_H */