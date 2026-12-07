#ifndef GRRVM_PORT_PICO_PROGRAM_RESTART_H
#define GRRVM_PORT_PICO_PROGRAM_RESTART_H

/* Polled by the VM host hook (via vm_host_poll). Returns nonzero when a
 * restart / re-execution of the stored guest program has been requested
 * over the USB UART (GHP v1 control message), consuming the request. */
int program_restart_poll(void);

/* Non-destructive peek: a restart request was consumed by the most
 * recent poll (i.e. a running guest was interrupted for restart). */
int program_restart_occurred(void);

/* Consume and clear the "restart occurred" flag. */
int program_restart_take_occurred(void);

/* Clear the "restart occurred" flag. */
void program_restart_clear_occurred(void);

/* Record a restart request (called by the consolidated UART poller when a
 * GHP v1 RESTART / REEXECUTE message is received). */
void program_restart_request(void);

/* Non-destructive peek. */
int program_restart_pending(void);

#endif