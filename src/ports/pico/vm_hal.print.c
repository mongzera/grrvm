#include "../../../include/grrvm/hal/vm_hal_print.h"
#include <stdarg.h>
#include <stdio.h>

int vm_hal_print(const char* format, ...){
    va_list args;

    // Initialize args to retrieve arguments after 'format'
    va_start(args, format);

    vprintf(format, args); // Forward the list to vprintf

    // Clean up the list
    va_end(args);
}
