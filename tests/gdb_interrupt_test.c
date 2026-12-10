#include <stdio.h>
#include <string.h>
#include "../usbgdb/gdb-interrupt.h"
static int failures, checks;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)
static void feed(struct AsyncEndpoint *e, const char *s)
{
    for (; *s; ++s) { e->buffer[e->write_pos] = *s; e->write_pos = (e->write_pos + 1) % MAX_ASYNC_BUFFER; ++e->size; }
}
int main(void)
{
    struct AsyncEndpoint e = {{0},0,0,0};
    CHECK(!psplinkGdbPollInterrupt(&e)); CHECK(e.size == 0);
    feed(&e,"+"); CHECK(!psplinkGdbPollInterrupt(&e)); CHECK(e.size == 0);
    feed(&e,"\3"); CHECK(psplinkGdbPollInterrupt(&e)); CHECK(e.size == 0);
    feed(&e,"+-+\3"); CHECK(psplinkGdbPollInterrupt(&e)); CHECK(e.size == 0);
    CHECK(!psplinkGdbPollInterrupt(&e));
    feed(&e,"\3\3+\3-"); CHECK(psplinkGdbPollInterrupt(&e)); CHECK(e.size == 0);
    feed(&e,"+$m1234,4#00"); CHECK(!psplinkGdbPollInterrupt(&e));
    CHECK(e.size == 11); CHECK(e.buffer[e.read_pos] == '$');
    CHECK(!psplinkGdbPollInterrupt(&e)); CHECK(e.size == 11);
    memset(&e,0,sizeof(e)); e.read_pos=e.write_pos=MAX_ASYNC_BUFFER-2;
    feed(&e,"+-\3$?#3f"); CHECK(psplinkGdbPollInterrupt(&e));
    CHECK(e.read_pos == 1); CHECK(e.size == 5); CHECK(e.buffer[e.read_pos] == '$');
    CHECK(!psplinkGdbPollInterrupt(&e)); CHECK(e.size == 5);
    memset(&e,0,sizeof(e)); feed(&e,"x\3");
    CHECK(!psplinkGdbPollInterrupt(&e)); CHECK(e.size == 2);
    memset(&e,0,sizeof(e)); feed(&e,"+-"); CHECK(!psplinkGdbPollInterrupt(&e));
    feed(&e,"\3"); CHECK(psplinkGdbPollInterrupt(&e)); CHECK(e.size == 0);
    printf("%d checks, %d failures\n",checks,failures); return failures != 0;
}
