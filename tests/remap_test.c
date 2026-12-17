// Host unit test for src/MagicKeyboardFilter/Remap.h.
// Build and run: cc -std=c17 -Wall -Wextra -Werror -o remap_test tests/remap_test.c && ./remap_test
//
// Copyright (c) 2026 Mark Mendez. MIT License, see LICENSE-MagicAdapter.md.

#include <stdio.h>

// Minimal stand-ins for the ntddkbd.h definitions Remap.h uses.
typedef unsigned short USHORT;
typedef unsigned long ULONG;
typedef struct _KEYBOARD_INPUT_DATA {
    USHORT UnitId;
    USHORT MakeCode;
    USHORT Flags;
    USHORT Reserved;
    ULONG ExtraInformation;
} KEYBOARD_INPUT_DATA, *PKEYBOARD_INPUT_DATA;
#define KEY_MAKE  0
#define KEY_BREAK 1
#define KEY_E0    2
#define KEY_E1    4

#include "../src/MagicKeyboardFilter/Remap.h"

static int failures;

static void expect(const char *name, USHORT code, USHORT flags, USHORT wantCode, USHORT wantFlags)
{
    KEYBOARD_INPUT_DATA d = {0, code, flags, 0, 0};
    MkfSwapCommandControl(&d);
    if (d.MakeCode != wantCode || d.Flags != wantFlags) {
        printf("FAIL %-28s got %02X/%X want %02X/%X\n", name, d.MakeCode, d.Flags, wantCode, wantFlags);
        failures++;
    } else {
        printf("ok   %s\n", name);
    }
}

int main(void)
{
    for (USHORT up = 0; up <= KEY_BREAK; up++) {
        const char *s = up ? " (release)" : " (press)";
        char n[64];
        snprintf(n, sizeof n, "Left Cmd -> Left Ctrl%s", s);   expect(n, 0x5B, KEY_E0 | up, 0x1D, up);
        snprintf(n, sizeof n, "Right Cmd -> Right Ctrl%s", s); expect(n, 0x5C, KEY_E0 | up, 0x1D, KEY_E0 | up);
        snprintf(n, sizeof n, "Left Ctrl -> Left Cmd%s", s);   expect(n, 0x1D, up, 0x5B, KEY_E0 | up);
        snprintf(n, sizeof n, "Right Ctrl -> Right Cmd%s", s); expect(n, 0x1D, KEY_E0 | up, 0x5C, KEY_E0 | up);
    }
    expect("Pause (E1 1D) unchanged", 0x1D, KEY_E1, 0x1D, KEY_E1);
    expect("Left Alt/Option unchanged", 0x38, 0, 0x38, 0);
    expect("Right Alt/Option unchanged", 0x38, KEY_E0, 0x38, KEY_E0);
    expect("Letter A unchanged", 0x1E, 0, 0x1E, 0);
    expect("Non-E0 0x5B unchanged", 0x5B, 0, 0x5B, 0);

    // Swapping twice must give back the original key.
    const USHORT keys[][2] = {{0x5B, KEY_E0}, {0x5C, KEY_E0}, {0x1D, 0}, {0x1D, KEY_E0}};
    for (unsigned i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        KEYBOARD_INPUT_DATA d = {0, keys[i][0], keys[i][1], 0, 0};
        MkfSwapCommandControl(&d);
        MkfSwapCommandControl(&d);
        if (d.MakeCode != keys[i][0] || d.Flags != keys[i][1]) {
            printf("FAIL round trip %02X/%X\n", keys[i][0], keys[i][1]);
            failures++;
        }
    }
    printf(failures ? "%d FAILED\n" : "all passed\n", failures);
    return failures != 0;
}
