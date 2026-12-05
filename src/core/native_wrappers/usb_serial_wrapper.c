#include "native_wrappers/usb_serial_wrapper.h"
#include "grrvm/hal/vm_hal_print.h"
#include "grrvm/prim_val.h"
#include "grrvm/vm_native.h"
#include <string.h>

void __wrap__usb_serial(VM_Thread* thread){
    prim_val value;

    if(!pop_stack(thread, &value)){
        vm_error("NATIVE ERROR", "Pop stack failed");
        set_thread_inactive(thread);
        return;
    }

    switch (get_prim_type(value)) {
        case TYPE_U8:
        case TYPE_U16:
        case TYPE_U32:
        case TYPE_I8:
        case TYPE_I16:
        case TYPE_I32:
        case TYPE_HEAP_BLOCK: {
            vm_hal_print("%d\n", value.data);
            break;
        }
        case TYPE_FLOAT: {
            float f;
            memcpy(&f, &value.float_data, sizeof(float));
            vm_hal_print("%f\n", f);
            break;
        }
        case TYPE_REFERENCE: {
            vm_hal_print("0x%X\n", value.data);
            break;
        }
        case TYPE_NULL: {
            vm_hal_print("NULL\n");
            break;
        }
    }
}

void register_usb_serial_wrapper(void){
    native_register("usb_out", __wrap__usb_serial);
}
