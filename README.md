# Magic-Adapter

Use an Apple Magic Trackpad and Magic Keyboard on a Windows PC the way they work on a MacBook.

This repository is a fork of [imbushuo/mac-precision-touchpad](https://github.com/imbushuo/mac-precision-touchpad).
That driver presents the Magic Trackpad to Windows as a **Precision Touchpad**, so Windows' own
multitouch gestures and the *Settings → Bluetooth & devices → Touchpad* options apply to it exactly
as they do to a PC's built-in touchpad.

The upstream project's README, including install and uninstall steps, is in
[README.upstream.md](README.upstream.md).

## Layout

| Path | What it is | License |
|---|---|---|
| `src/AmtPtpHidFilter` | Magic Trackpad over Bluetooth (KMDF filter driver) | upstream (see LICENSE.md) |
| `src/AmtPtpDeviceUsbUm`, `src/AmtPtpDeviceUsbKm` | Magic Trackpad over USB | GPL v2 |
| `src/AmtPtpDeviceSpiKm` | Built-in MacBook trackpads (SPI) | MIT |
| `src/AmtPtpDeviceUniversalPkg` | Driver package / INF | upstream (see LICENSE.md) |
| `src/AmtPtpDevice.Settings` | Settings app | upstream (see LICENSE.md) |
| `src/MagicKeyboardFilter`, `tests/` | Magic Keyboard key remapping filter (added by this fork) | MIT ([LICENSE-MagicAdapter.md](LICENSE-MagicAdapter.md)) |

## Magic Keyboard remapping

`src/MagicKeyboardFilter` is a small kernel filter driver that remaps keys on the **Magic Keyboard
only**. Its extension INF binds by hardware ID to Apple's Magic Keyboard models (2015, 2021, 2024;
Bluetooth and USB) and adds a filter on top of Windows' own keyboard driver, so a PC's built-in
keyboard is never affected.

What it does today:

- **Swaps Command and Control**, so Cmd+C / Cmd+V / Cmd+Z / Cmd+A / Cmd+S work as on a Mac.
  Ctrl on the Magic Keyboard becomes the Windows key. Option stays Alt.

To turn the swap off, set the `REG_DWORD` value `SwapCommandControl` to `0` under the keyboard's
`HKLM\SYSTEM\CurrentControlSet\Enum\<hardware path>\Device Parameters` key, then unplug and
re-pair (or disable and re-enable the device).

### Installing (test-signed build)

1. Download the `drivers-x64` artifact from the latest *Build drivers* workflow run.
2. In an administrator prompt, enable test signing and reboot: `bcdedit /set testsigning on`
3. Install: `pnputil /add-driver MagicKeyboardFilter.inf /install`
4. Re-pair the keyboard, or disable and re-enable it in Device Manager.

To uninstall, run `pnputil /enum-drivers`, find `MagicKeyboardFilter.inf`, and run
`pnputil /delete-driver oemNN.inf /uninstall`.

### If the remapping does nothing

The hardware IDs in `MagicKeyboardFilter.inf` are built from known Apple product IDs and have not
been verified on every model. In Device Manager, open your Magic Keyboard under *Keyboards* →
*Properties* → *Details* → *Hardware Ids* and check that one of those IDs is listed in the INF.

## Building

The drivers build with Visual Studio and the Windows Driver Kit on Windows (`AmtPtpDriver.sln`).
GitHub Actions builds them on every push (`.github/workflows/build-drivers.yml`) and uploads
the results as artifacts. Self-built drivers are test-signed only: installing one requires test-signing mode on the PC.
Signed packages are published on the upstream project's releases page.
