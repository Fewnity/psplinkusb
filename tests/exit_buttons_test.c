#include <stdio.h>
#include <limits.h>
#include "../psplink/buttons.h"

static int failures, checks;
#define CHECK(expression) do { ++checks; if (!(expression)) { \
    printf("FAIL line %d: %s\n", __LINE__, #expression); ++failures; } } while (0)
int main(void)
{
    PsplinkExitButtons state = {0};
    CHECK(!psplinkExitButtonsUpdate(&state, 0, 0));
    CHECK(!psplinkExitButtonsUpdate(&state, 8, 10000000)); /* START alone */
    CHECK(!psplinkExitButtonsUpdate(&state, 8, 20000000));
    CHECK(!psplinkExitButtonsUpdate(&state, 1, 20000001)); /* SELECT alone */
    CHECK(!psplinkExitButtonsUpdate(&state, 1, 30000000));
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 30000001));
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 32000000));
    CHECK(psplinkExitButtonsUpdate(&state, 9, 32000001)); /* exact two seconds */
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 40000000)); /* one exit per hold */
    CHECK(!psplinkExitButtonsUpdate(&state, 0, 40000001));
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 40000002));
    CHECK(psplinkExitButtonsUpdate(&state, 9, 42000002)); /* rearmed */
    CHECK(!psplinkExitButtonsUpdate(&state, 0x309, 45000000)); /* debug menu */
    CHECK(!psplinkExitButtonsUpdate(&state, 0x309, 48000000));
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 48000001));
    CHECK(!psplinkExitButtonsUpdate(&state, 0x209, 49000000)); /* extra button */
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 50000000));
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 51999999));
    CHECK(psplinkExitButtonsUpdate(&state, 9, 52000000));
    CHECK(!psplinkExitButtonsUpdate(&state, 0, 53000000)); /* read failure/release */
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 54000000));
    CHECK(!psplinkExitButtonsUpdate(&state, 0x20009, 55000000)); /* HOLD switch */
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 57000000));
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 58999999));
    CHECK(psplinkExitButtonsUpdate(&state, 9, 59000000));
    CHECK(!psplinkExitButtonsUpdate(&state, 0, UINT_MAX-1000000));
    CHECK(!psplinkExitButtonsUpdate(&state, 9, UINT_MAX-500000));
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 1499998));
    CHECK(psplinkExitButtonsUpdate(&state, 9, 1499999)); /* uint32 clock wrap */
    CHECK(!psplinkExitButtonsUpdate(&state, 9, 2000000));
    printf("Local exit gesture: %d checks, failures=%d\n", checks, failures);
    return failures ? 1 : 0;
}
