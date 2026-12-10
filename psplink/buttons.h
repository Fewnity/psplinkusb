/* Local exit gesture shared by the monitor, startup hint and host tests. */
#ifndef PSPLINK_BUTTONS_H
#define PSPLINK_BUTTONS_H

#define PSPLINK_EXIT_KEYS       0x0009u /* SELECT | START */
#define PSPLINK_EXIT_HOLD_US    2000000u
#define PSPLINK_EXIT_HOLD_SWITCH 0x00020000u
#define PSPLINK_EXIT_HINT "Exit PSPLINK: hold START + SELECT for 2 seconds"

typedef struct PsplinkExitButtons {
    unsigned int pressed_at;
    int holding;
    int fired;
} PsplinkExitButtons;

/* Unsigned subtraction keeps the hold duration correct across clock wrap.
 * Other game buttons (including the debug-menu chord) cancel the gesture. */
static inline int psplinkExitButtonsUpdate(PsplinkExitButtons *state,
                                           unsigned int buttons,
                                           unsigned int now)
{
    if ((buttons & 0xffffu) != PSPLINK_EXIT_KEYS ||
        (buttons & PSPLINK_EXIT_HOLD_SWITCH)) {
        state->holding = state->fired = 0;
        return 0;
    }
    if (!state->holding) {
        state->pressed_at = now;
        state->holding = 1;
        return 0;
    }
    if (!state->fired && now - state->pressed_at >= PSPLINK_EXIT_HOLD_US) {
        state->fired = 1;
        return 1;
    }
    return 0;
}

int psplinkStartExitButtons(void);
#endif
