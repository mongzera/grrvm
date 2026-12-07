/* GHP v1 protocol (encode/decode) tests. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grrvm/protocol/ghp_v1.h"

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, msg) do { \
    if (cond) { printf("  [PASS] %s\\n", msg); g_pass++; } \
    else      { printf("  [FAIL] %s  (line %d)\\n", msg, __LINE__); g_fail++; } \
} while (0)

static void test_round_trip(void) {
    printf("test_round_trip\\n");

    uint8_t payload[] = { 0x10, 0x20, 0x30, 0x40 };
    ghp_v1_message msg;
    memset(&msg, 0, sizeof(msg));
    msg.version = GHP_V1_VERSION;
    msg.origin = GHP_ORIGIN_HOST;
    msg.code = GHP_CODE_PING;
    msg.payload_size = sizeof(payload);
    msg.payload = payload;

    uint8_t buf[128];
    size_t n = ghp_v1_encode(&msg, buf, sizeof(buf));
    CHECK(n > 0, "encode succeeds");
    CHECK(n == ghp_v1_encoded_size(&msg), "encoded size matches");

    ghp_v1_message dec;
    memset(&dec, 0, sizeof(dec));
    CHECK(ghp_v1_decode(buf, n, &dec) == 0, "decode succeeds");
    CHECK(dec.version == msg.version, "version round-trips");
    CHECK(dec.origin == msg.origin, "origin round-trips");
    CHECK(dec.code == msg.code, "code round-trips");
    CHECK(dec.payload_size == msg.payload_size, "payload size round-trips");
    CHECK(memcmp(dec.payload, payload, sizeof(payload)) == 0, "payload round-trips");
}

static void test_empty_payload(void) {
    printf("test_empty_payload\\n");

    ghp_v1_message msg;
    memset(&msg, 0, sizeof(msg));
    msg.version = GHP_V1_VERSION;
    msg.origin = GHP_ORIGIN_DEVICE;
    msg.code = GHP_CODE_RESTART;
    msg.payload_size = 0;
    msg.payload = NULL;

    uint8_t buf[64];
    size_t n = ghp_v1_encode(&msg, buf, sizeof(buf));
    CHECK(n > 0, "encode empty succeeds");

    ghp_v1_message dec;
    CHECK(ghp_v1_decode(buf, n, &dec) == 0, "decode empty succeeds");
    CHECK(dec.code == GHP_CODE_RESTART, "restart code preserved");
    CHECK(dec.payload_size == 0, "empty payload size");
}

static void test_bad_magic(void) {
    printf("test_bad_magic\\n");

    uint8_t payload[] = { 1, 2, 3 };
    ghp_v1_message msg;
    memset(&msg, 0, sizeof(msg));
    msg.version = GHP_V1_VERSION;
    msg.origin = GHP_ORIGIN_HOST;
    msg.code = GHP_CODE_STATUS;
    msg.payload_size = sizeof(payload);
    msg.payload = payload;

    uint8_t buf[128];
    size_t n = ghp_v1_encode(&msg, buf, sizeof(buf));
    buf[0] ^= 0xFF;
    ghp_v1_message dec;
    CHECK(ghp_v1_decode(buf, n, &dec) != 0, "bad magic rejected");
}

static void test_bad_crc(void) {
    printf("test_bad_crc\\n");

    uint8_t payload[] = { 7, 8, 9 };
    ghp_v1_message msg;
    memset(&msg, 0, sizeof(msg));
    msg.version = GHP_V1_VERSION;
    msg.origin = GHP_ORIGIN_HOST;
    msg.code = GHP_CODE_ACK;
    msg.payload_size = sizeof(payload);
    msg.payload = payload;

    uint8_t buf[128];
    size_t n = ghp_v1_encode(&msg, buf, sizeof(buf));
    buf[n - 1] ^= 0x01;
    ghp_v1_message dec;
    CHECK(ghp_v1_decode(buf, n, &dec) != 0, "bad crc rejected");
}

static void test_truncated(void) {
    printf("test_truncated\\n");

    uint8_t payload[] = { 1, 2, 3, 4, 5 };
    ghp_v1_message msg;
    memset(&msg, 0, sizeof(msg));
    msg.version = GHP_V1_VERSION;
    msg.origin = GHP_ORIGIN_HOST;
    msg.code = GHP_CODE_TRANSFER_HEADER;
    msg.payload_size = sizeof(payload);
    msg.payload = payload;

    uint8_t buf[128];
    size_t n = ghp_v1_encode(&msg, buf, sizeof(buf));
    ghp_v1_message dec;
    CHECK(ghp_v1_decode(buf, n - 1, &dec) != 0, "truncated rejected");
}

static void test_insufficient_capacity(void) {
    printf("test_insufficient_capacity\\n");

    uint8_t payload[] = { 1, 2, 3 };
    ghp_v1_message msg;
    memset(&msg, 0, sizeof(msg));
    msg.version = GHP_V1_VERSION;
    msg.origin = GHP_ORIGIN_HOST;
    msg.code = GHP_CODE_PING;
    msg.payload_size = sizeof(payload);
    msg.payload = payload;

    uint8_t buf[4];
    CHECK(ghp_v1_encode(&msg, buf, sizeof(buf)) == 0, "insufficient capacity returns 0");
}

int test_ghp_v1(void) {
    test_round_trip();
    test_empty_payload();
    test_bad_magic();
    test_bad_crc();
    test_truncated();
    test_insufficient_capacity();

    printf("\\n%d passed, %d failed\\n", g_pass, g_fail);
    return g_fail;
}