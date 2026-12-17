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
| Code added by this fork | Build tooling; Magic Keyboard remapper (planned) | MIT ([LICENSE-MagicAdapter.md](LICENSE-MagicAdapter.md)) |

## Building

The drivers build with Visual Studio and the Windows Driver Kit on Windows (`AmtPtpDriver.sln`).
GitHub Actions builds them on every push (`.github/workflows/build-drivers.yml`) and uploads
the results as artifacts. Self-built drivers are test-signed only: installing one requires test-signing mode on the PC.
Signed packages are published on the upstream project's releases page.
