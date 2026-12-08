#ifndef GRRVM_NATIVE_WRAPPERS_MATH_WRAPPER_H
#define GRRVM_NATIVE_WRAPPERS_MATH_WRAPPER_H

#include "grrvm/vm_thread.h"



// Expose the wrapper functions
void wrap_math_abs(VM_Thread* thread);
void wrap_math_max(VM_Thread* thread);
void wrap_math_rng_range(VM_Thread* thread);
void wrap_math_rand_seed(VM_Thread* thread);
void wrap_math_xorshift_prng_seed(VM_Thread* thread);
void wrap_math_xorshift_prng(VM_Thread* thread);

// Optional: A bulk registration function for this specific module
void register_math_wrappers(void);

#endif /* GRRVM_NATIVE_WRAPPERS_MATH_WRAPPER_H */
