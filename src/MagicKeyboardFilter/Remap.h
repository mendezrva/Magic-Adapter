// Remap.h: scancode remapping for the Magic Keyboard filter.
//
// Pure C with no kernel dependencies beyond KEYBOARD_INPUT_DATA and the
// KEY_E0/KEY_E1 flags, so it can be unit-tested on any host
// (see tests/remap_test.c).
//
// Copyright (c) 2026 Mark Mendez. MIT License, see LICENSE-MagicAdapter.md.

#pragma once

// Scan code set 1 make codes.
#define MKF_SC_CTRL 0x1D // Left Ctrl; Right Ctrl with KEY_E0
#define MKF_SC_LWIN 0x5B // Left Windows / Command, always with KEY_E0
#define MKF_SC_RWIN 0x5C // Right Windows / Command, always with KEY_E0

// Swaps Command (reported to Windows as the Windows key) and Control,
// side for side: Left Cmd <-> Left Ctrl, Right Cmd <-> Right Ctrl.
// Runs at DISPATCH_LEVEL from the class service callback: no paging,
// no allocation.
static __inline void MkfSwapCommandControl(PKEYBOARD_INPUT_DATA Data)
{
    const int e0 = (Data->Flags & KEY_E0) != 0;

    // Pause/Break arrives as an E1-prefixed sequence that includes make
    // code 0x1D; it is not a Ctrl key.
    if (Data->Flags & KEY_E1) {
        return;
    }

    switch (Data->MakeCode) {
    case MKF_SC_CTRL:
        Data->MakeCode = (USHORT)(e0 ? MKF_SC_RWIN : MKF_SC_LWIN);
        Data->Flags = (USHORT)(Data->Flags | KEY_E0);
        break;
    case MKF_SC_LWIN:
        if (e0) {
            Data->MakeCode = MKF_SC_CTRL;
            Data->Flags = (USHORT)(Data->Flags & ~KEY_E0);
        }
        break;
    case MKF_SC_RWIN:
        if (e0) {
            Data->MakeCode = MKF_SC_CTRL; // Right Ctrl keeps KEY_E0
        }
        break;
    default:
        break;
    }
}
