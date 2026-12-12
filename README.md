# Vice City Trainer

[فارسی](README.fa.md) · [Releases](https://github.com/Manixpcshot/vice-city-trainer/releases)

A Windows x64 trainer for GTA VI offline Story Mode through the VODKA compatibility layer. Built for the Xbox Series game build 1.0.2.1.

## Install

1. Download `ViceCityTrainer-Setup-<version>.exe` from Releases.
2. Close VODKA and choose the folder containing `vodka.exe`.
3. **Install offline** uses the trainer version embedded in the EXE. **Install online** downloads the newest published release payload from this repository and verifies its SHA-256 checksum.
4. Start the game and press **F8**. Press **L** while the menu is open to switch between English and Persian.

The setup replaces the trainer and leaves installed ViceHook and XInput loader files in place. If either dependency is absent, setup adds the bundled copy. The `mods` directory and its trainer data directory are created when needed. Existing saves are outside the installer payload.

## What's in 0.7.0

- English and Persian installer with offline and online modes.
- Outfit fitting preserves head and hair parts and checks the live appearance after committing a piece. When the game reports an incomplete look, the trainer attempts to recover the previous appearance.
- The Cars page can request removal of the current car's tracker. Instant vehicle registration is pending a reliable check for an owned garage and free capacity in the live game. Register at the game's shop for now.

## Build and publish

Install Visual Studio Build Tools with **Desktop development with C++** and PowerShell 7. From the repository root run `pwsh -File scripts/Build-Release.ps1`. Build output lands in `dist`. The build fetches a pinned ViceHook distribution and checks its SHA-256.

To release an update, bump `VERSION`, commit and push the source, then push a matching tag such as `v0.7.1`. GitHub Actions builds the EXE and payload, checks the embedded payload and publishes the three files on the release.

## Credits

The trainer reuses MIT-licensed code from [Kerosene](https://github.com/ACDevkit/Kerosene). The bundled ViceHook Binaries are from its pinned larp distribution. See [licenses](licenses), including the KLVS and Z-ROX attribution. The setup backdrop is original AI-generated art with a neon Florida setting. The project is independent of Rockstar Games and includes no game files.
