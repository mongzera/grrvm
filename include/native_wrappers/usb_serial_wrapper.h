#ifndef GRRVM_USB_SERIAL_WRAPPER_H
#define GRRVM_USB_SERIAL_WRAPPER_H

#include "grrvm/vm_thread.h"

void __wrap__usb_serial(VM_Thread* thread);

void register_usb_serial_wrapper(void);


#endif
