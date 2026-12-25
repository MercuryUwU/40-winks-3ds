# 40 Winks for 3DS

> **Version 0.4.** Playable on a New 2DS / New 3DS, with sound and saves.

The N64 game, recompiled to run directly on the New 3DS. It is not an emulator.

![cover](images/cover.png)

![screenshots](images/screenshots.png)

## Support

Donations are very much appreciated, but never required: ☕ [ko-fi.com/mercuryuwu](https://ko-fi.com/mercuryuwu)

## Download

- [Download 0.4 from Releases](../../releases/latest), or [directly from this repo](downloads/40Winks-3DS-v0.4.zip).

| File in the .zip | What it is | Size | SHA-256 |
|---|---|---|---|
| `40Winks3DS.cia` | Installs with FBI, shows on the HOME Menu | 2.2 MB | `b157e5adfcf48cd36c19521494d8f7b875928c0fafa9c979370ef02ad2ba8356` |
| `3ds/40Winks/40Winks3DS.3dsx` | For the Homebrew Launcher | 3.6 MB | `16a2abb312c1a2b7b1920c54152a9283e61cdea9e5e9d68ec472f887a27d2100` |

**No ROM is included.** You need your own copy: 40 Winks (Piko Interactive, 2020), 32 MB, md5 `8c3e4fe5f6b2d37c66a71097e8b1c72a`.

## Install

Your New 3DS, New 3DS XL or New 2DS XL needs custom firmware (Luma3DS).
1. Unzip the download and copy its `3ds` folder to the root of your SD card.
2. Put your ROM (any file name) in `/3ds/40Winks/` (or `/roms/n64/`) on the SD card.
3. Install `40Winks3DS.cia` with FBI, or start `40Winks3DS.3dsx` from the Homebrew Launcher.

## New in 0.4

- First public release, tested on a real New 2DS.
- New **Screen size** button on the bottom screen: Original, Big or Full.
- The game's cover as the icon, and its logo as the banner on the HOME Menu.
- Simple bottom screen: save, load, three slots and the screen size.

## Fixed before this release

- The top screen stayed black at the start.
- The main menu was cut off at the bottom.
- "No Controller Pak found" sometimes showed although saves work.
- Sound could turn into noise after a slow moment.

## Controls

The game runs at 30 fps, as on the N64.

| 3DS | Game |
|---|---|
| Circle Pad | Analog stick |
| D-Pad | D-Pad |
| A / B | A / B |
| L / R | Z / R |
| START | Start |
| X / Y / ZL / ZR | C buttons |
| SELECT | Settings menu |

## Bottom screen

![bottom screen](images/bottom-screen.png)

- **Save / Load:** quick saves in three slots. A quick save from an older version does not load after an update.
- **Screen size:** *Original* is the N64 picture with its own black border, *Big* cuts that border off, and *Full* fills the whole top screen.

The game's own save works too (jump onto the chair in the house) and carries over between versions.

## Good to know

- Every level and boss was opened in an emulator, but not all were played to the end. Two-player and the endings are not tested yet.
- The Rumble Pak message at the start of a level is the original game's: press START.
- In *Big* and *Full* the top of the title logo is slightly cut off.

## Report a bug

Open a [bug report](../../issues/new?template=bug_report.yml) with your 3DS model, the app version, `/3ds/40Winks/log.txt` and a photo of the screen.

## Source code

Everything needed to build it is in [source](source). [BUILD.txt](source/BUILD.txt) has the steps. You need your own ROM; code made from the ROM is not in this repository.

| Folder | What is in it |
|---|---|
| `source/platform/3ds` | The 3DS app: start-up, screen and control settings, icon and banner |
| `source/common` | Game-specific parts, such as the Controller Pak kept as a file |
| `source/config` | Function list and settings for N64Recomp |
| `source/tools` | Scripts that generate the game code, and a test build for PC |
| `source/patches` | Changes to N64ModernRuntime and rt64-3ds |

## More 3DS ports

- [Beetle Adventure Racing! (N64)](https://github.com/MercuryUwU/beetle-adventure-racing-3ds)
- [Ogre Battle 64: Person of Lordly Caliber (N64)](https://github.com/MercuryUwU/ogre-battle-64-3ds)
- [Quest 64 (N64)](https://github.com/MercuryUwU/quest-64-3ds)
- [Blast Corps (N64)](https://github.com/MercuryUwU/blast-corps-3ds)
- [Hybrid Heaven (N64)](https://github.com/MercuryUwU/hybrid-heaven-3ds)
- [Chase H.Q. II (Genesis)](https://github.com/MercuryUwU/chase-hq-2-3ds)
- [007 The World Is Not Enough (N64)](https://github.com/MercuryUwU/007-the-world-is-not-enough-3ds)
- [1080 Snowboarding (N64)](https://github.com/MercuryUwU/1080-snowboarding-3ds)
- **40 Winks (N64)** ⬅ this repo
- [Super Robot Taisen 64 (N64)](https://github.com/MercuryUwU/super-robot-taisen-64-3ds)
- [Final Fantasy (NES)](https://github.com/MercuryUwU/final-fantasy-3ds)
- [Sonic The Hedgehog (Genesis)](https://github.com/MercuryUwU/sonic-the-hedgehog-3ds)
- [Sonic The Hedgehog 2 (Genesis)](https://github.com/MercuryUwU/sonic-the-hedgehog-2-3ds)
- [Digimon Rumble Arena (PS1)](https://github.com/MercuryUwU/digimon-rumble-arena-3ds)

## Credits and licenses

- 3DS port and testing: [MercuryUwU](https://github.com/MercuryUwU)
- Original game: Eurocom; N64 release by Piko Interactive
- Sound code from [mupen64plus-rsp-hle](https://github.com/mupen64plus/mupen64plus-rsp-hle) (GPL-2.0 or later); its source is in `source/patches/1080-rt64-3ds/0005-*.patch`
- [N64Recomp](https://github.com/N64Recomp/N64Recomp) (MIT) and [N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime) (GPL-3.0) by Wiseguy and contributors
- [rt64-3ds](https://github.com/oneup03/rt64-3ds) by oneup03 (MIT), based on [RT64](https://github.com/rt64/rt64)
- OpenDSP, [devkitPro](https://github.com/devkitPro), libctru and citro3d
- Icon and banner: the game's cover art and title logo, which belong to the game's owners

License: GPL-3.0 (see LICENSE). Other licenses are in [licenses](licenses).

40 Winks is a trademark of its owners. This is a free fan project, not made, approved or supported by the game's publishers. Please don't ask for ROMs or share them.
