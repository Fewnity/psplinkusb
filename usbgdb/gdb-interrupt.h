/* PSPLINK - BSD license, see LICENSE in the project root. */
#ifndef PSPLINK_GDB_INTERRUPT_H
#define PSPLINK_GDB_INTERRUPT_H

#include "usbasync.h"

/* Called with interrupts disabled. ACKs can arrive after continue has
 * returned to the run loop. Consume those and coalesce raw Ctrl-C bytes,
 * but leave framed packets (and unexpected bytes) for the packet reader. */
static inline int psplinkGdbPollInterrupt(struct AsyncEndpoint *endpoint)
{
    int interrupt = 0;
    while (endpoint->size > 0) {
        unsigned char ch = endpoint->buffer[endpoint->read_pos];
        if (ch != '+' && ch != '-' && ch != 3)
            break;
        endpoint->read_pos = (endpoint->read_pos + 1) % MAX_ASYNC_BUFFER;
        --endpoint->size;
        if (ch == 3)
            interrupt = 1;
    }
    return interrupt;
}
#endif
