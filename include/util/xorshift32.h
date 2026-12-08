#ifndef GRRVM_UTIL_XORSHIFT_32_H
#define GRRVM_UTIL_XORSHIFT_32_H

#include <stdint.h>

typedef struct {
    uint32_t a;
} xorshift32_state_t;

static inline uint32_t xorshift32_prng(xorshift32_state_t* state){
    uint32_t x = state->a;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	return state->a = x;
}

#endif
