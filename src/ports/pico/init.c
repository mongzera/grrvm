#include "grrvm/hal/init.h"
#include "grrvm/hal/load_vm.h"
#include "grrvm/debug/run_tests.h"
#include "grrvm/hal/vm_hal_math.h"
#include "grrvm/program_transfer.h"
#include "grrvm/telemetry/gc_telemetry.h"
#include "grrvm/vm.h"
#include "grrvm/vm_native.h"
#include "program_restart.h"
#include "program_store.h"
#include "program_transfer.h"

#include "pico/stdlib.h"
#include "pico/stdio_usb.h"

/*
 * Pico startup flow - guest programs are loaded from persistent flash
 * storage and can be replaced at runtime over USB serial; no generated
 * guest-program header (main_grr.h) is involved.
 *
 *   1. platform services + storage init (validates the reserved region)
 *   2. if a valid persisted image exists and no upload is already
 *      pending, load it through the shared loader and execute it
 *   3. otherwise enter the recoverable upload/idle state
 *   4. a running program can be interrupted by a valid upload header
 *      (vm_host_poll -> pico_transfer_poll)
 *   5. after a verified upload the new program runs; an interrupted or
 *      failed upload leaves no valid image, so the device simply stays
 *      in (or returns to) the upload state
 */

static void run_guest(VM* vm) {
    vm_start(vm);
    vm_terminate(vm);
}

/* Strong override of the weak hook in src/core/memory/gc_telemetry.c.
 *
 * USB CDC has no flow control: if the host has not opened the port yet,
 * the telemetry dump is written into the void and the run is lost. This
 * runs after the guest program has finished, so waiting costs nothing in
 * the measurement. Bounded to ~5 s so a headless board still terminates. */
void telemetry_pre_flush_hook(void) {
    for (int i = 0; i < 50 && !stdio_usb_connected(); i++) {
        sleep_ms(100);
    }
}

int init(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    stdio_init_all();
    stdio_set_translate_crlf(&stdio_usb, false);
    hal_rng_init(0);

    #ifdef GRRVM_BUILD_TESTS
        if (run_all_tests() != 0) {
            printf("[GRRVM] FATAL: system checks failed; halting before "
                   "the runtime starts.\n");
            for (;;) {
                sleep_ms(1000);
            }
        }
        printf("[GRRVM] System checks passed.\n");
    #endif

    // Give the host time to enumerate CDC and open the serial port.
    sleep_ms(2000);

    native_registry_init();
    pico_transfer_init();

    printf("--- GrrVM Starting ---\n");

    if (program_store_init() != 0) {
        printf("[GRRVM] FATAL: the reserved guest-program region overlaps "
               "the firmware image or flash bounds!\n");
        printf("[GRRVM] Rebuild with a smaller GRRVM_PICO_PROGRAM_REGION_SIZE "
               "or check the linker map.\n");
        for (;;) {
            sleep_ms(1000);
        }
    }

    if (program_store_has_valid_image()) {
        printf("[GRRVM] Stored guest program: %u bytes (verified).\n",
               (unsigned)program_store_image_size());
    } else {
        printf("[GRRVM] No valid guest program in storage.\n");
    }

    for (;;) {
        // Catch input that arrived before we started listening; a valid
        // upload header takes priority over running the stored program.
        pico_transfer_poll();

        // Consume any restart request that was recorded by a host poll
        // (or by the upload service below) so the occurred flag reflects
        // the latest state.
        if (program_restart_pending()) {
            program_restart_poll();
        }

        int skip_normal_stored = 0;

        // Remote restart/re-execution: re-initialize a fresh VM and load
        // the program from memory (flash). vm_create() allocates fresh RAM
        // and re-runs vm_alloc_init(), so RAM and allocators start clean.
        if (program_restart_take_occurred()) {
            if (program_store_has_valid_image()
                && !pico_transfer_header_pending()) {
                printf("[GRRVM] Restart requested; re-initializing VM "
                       "and loading stored guest program...\n");
                VM* vm = load_vm_from_bytes(program_store_image_ptr(),
                                            program_store_image_size());
                if (vm != NULL) {
                    printf("[GRRVM] Executing guest program.\n");
                    run_guest(vm);
                    printf("[GRRVM] Guest program finished.\n");

                    if (program_restart_take_occurred()) {
                        skip_normal_stored = 1;
                        continue;
                    }
                } else {
                    printf("[GRRVM] Stored image failed validation; "
                           "invalidating it.\n");
                    program_store_invalidate();
                }
            }
            skip_normal_stored = 1;
        }

        if (!skip_normal_stored && program_store_has_valid_image()
            && !pico_transfer_header_pending()) {
            printf("[GRRVM] Loading stored guest program...\n");
            VM* vm = load_vm_from_bytes(program_store_image_ptr(),
                                        program_store_image_size());
            if (vm != NULL) {
                printf("[GRRVM] Executing guest program.\n");
                run_guest(vm);
                printf("[GRRVM] Guest program finished.\n");

                // If the guest was interrupted by a restart request,
                // reload it from memory on the next iteration instead of
                // falling through to the upload state.
                if (program_restart_take_occurred()) {
                    continue;
                }
            } else {
                printf("[GRRVM] Stored image failed validation; "
                       "invalidating it.\n");
                program_store_invalidate();
            }
        }

        // Recoverable no-program / upload state.
        printf("[GRRVM] Ready to receive a guest program "
               "(protocol v%u, USB serial).\n",
               (unsigned)GRR_XFER_PROTOCOL_VERSION);
        pico_transfer_service();

        // A restart request may have arrived while servicing uploads.
        if (program_restart_pending()) {
            program_restart_poll();
        }

        if (pico_transfer_take_ready()) {
            printf("[GRRVM] Guest program verified and installed.\n");
        }

        VM* new_vm = pico_transfer_take_vm();
        if (new_vm != NULL) {
            printf("[GRRVM] Executing new guest program.\n");
            run_guest(new_vm);
            printf("[GRRVM] Guest program finished.\n");

            if (program_restart_take_occurred()) {
                continue;
            }
        }
    }
}
