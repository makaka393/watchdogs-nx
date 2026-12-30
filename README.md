<div align="center">

# Watch Dogs NX, faster and steadier

A fork of [BanhMi93P's watchdogs-nx](https://github.com/BanhMi93P/watchdogs-nx) v1.0.1: Watch Dogs for the Xbox 360, recompiled
to run natively on a Nintendo Switch. The port is BanhMi93P's work. This version draws less for the same picture, keeps the
distance sharp, and mends the cause of its usual freezes.

[**Discord: help, bug reports, news**](https://discord.gg/7JYQ2s9dK3) · [По-русски](README.ru.md) · [What is different](#what-is-different) · [Installing](#installing) · [Building it](#building-it)

</div>

> [!IMPORTANT]
> There are no game files here, no code or shaders of the game, and no ready-made NRO: it would contain the game's own code.
> You build it from your own copy with one command.

This is the second version. The first has been played for three hours on one console, a Switch OLED, docked and handheld, and the table
is from that evening. If something looks or runs wrong for you, [tell us](#reporting-a-bug).

| An evening of play each, the same console and clocks | Original v1.0.1 | This fork, first version |
|---|---|---|
| Frames a second, median | 27 to 28 | 29.7 |
| Slowest 1 % of the frames | 20 to 21 | 23 to 24 |
| Stops that only HOME ended | 4 in 70 minutes | none |

## What is different

| | |
|---|---|
| **Freezes** | The game could stand still until you went to the HOME menu and back. Threads that waited for each other held all four CPU cores, and the one they waited for never got its turn. They now give the core away: the logs of the first evening show 69 such waits, the longest of 5 thousandths of a second |
| **Script errors** | An error in one of the game's scripts, which the Xbox 360 shrugs off, stopped the picture for good. It now ends that script's call only, and the log names it (`[script]`) |
| **Speed** | Six distance settings of the fast preset were turned the wrong way and made the console draw more, not less. The same view of a street takes 1,307 draws instead of 2,007 |
| **Sharpness** | The game leaves nearly all its textures unfiltered, so roads and walls blur a few steps away. They now get 4x anisotropic filtering, and you can change it in the menu |
| **Distance** | The game holds the detailed city in memory for 128 m around you, a limit of the Xbox 360. You can raise it to 192 or 256 m in the menu, but with 192 m the scripts ran into errors more often, so 128 m is the default. The presets `quality` and `auto` draw as far as the Xbox 360, and skyscrapers it leaves out, while there is time to spare |
| **Haze** | Now and then a haze covered the whole screen. Its likely causes are mended: an effect picture read from the wrong place, and a graphics test that went on after a restart. The game's own blur is off and has a row in the menu |
| **On a TV** | The HUD, all text and the last picture are drawn in full HD instead of 1280x720 |
| **Memory** | The same walk takes 270 MB less, measured in an emulator: sound decoders nobody used are gone, and so are the holes between the game's own blocks. That room goes to long sessions |
| **Loading** | The port read 256 KB from the card at every step and threw 63 % of it away. It now reads by the game's own index |
| **Long sessions** | Fixes from [the base this port grew from](https://github.com/ChanseyIsTheBest), among them one for a memory overrun |
| **At the start** | The game loads behind a card, without the three second picture before it |

The settings open with **PLUS + MINUS**. *Graphics*, *Blur* and *Texture filtering* are new, and so is *Graphics test*: stand still for
three minutes and it writes to the log what each setting costs on your console.

## Installing

1. Install [BanhMi93P's release v1.0.1](https://github.com/BanhMi93P/watchdogs-nx/releases/tag/v1.0.1) with your game as its page says,
   and make sure that it starts. Its forwarder matters: it gives the game the fourth CPU core.
2. [Build](#building-it) this version. You get two files.
3. Copy them to `/switch/watchdogs-nx/` on the SD card, over the old ones:

```text
/switch/watchdogs-nx/
  watchdogs_nx.nro     <- from this version
  watchdogs_nx.toml    <- from this version
  everything else      <- stays as it is
```

Saves stay. To go back, put the two old files in place again.

**First hour.** A new place can stutter the first time you see it, while the console finishes its shaders. They are kept on the card.

**Clocks.** This version was played at CPU 1785, GPU 768 and memory 1866 MHz. With lower clocks set the resolution to 540 in the
menu.

Controls, DLC, the forwarder step by step and checksums: [the original's page](docs/README-original.md).

## Building it

You need the folder `/switch/watchdogs-nx` of your SD card, with the original release v1.0.1 in it. The build takes the game's
program and the list of its shaders from there. Point it at the card, or copy the folder to the PC without `disc1` and `disc2`.
Allow about an hour and a quarter on a PC with 16 threads, and 10 GB of disk. You can stop it and start it again: finished steps are kept.

**Arch Linux.** The first command installs the compilers, with devkitPro's repositories:

```bash
sudo bash tools/setup_arch.sh
```

```bash
bash tools/build_linux.sh ~/watchdogs-nx
```

The two files are in `out/sdcard/switch/watchdogs-nx`.

**Other distributions.** Install these first: clang, CMake, Ninja, make, git, Python 3.14 or newer with NumPy, xxHash, glslang, pkgconf, the
headers of libX11 and Wayland, and devkitPro's `switch-dev`, `switch-libopus` and `switch-zlib`.

**Windows.** The same commands should work in an Arch Linux under WSL 2. Nobody has tried that with this version yet. The
original's own Windows scripts are still in `tools/`.

## Reporting a bug

Post it [on Discord](https://discord.gg/7JYQ2s9dK3) or open an issue, with:

1. What you did, and what you saw. A photo or a video helps.
2. The newest `/switch/watchdogs-nx/logs/renut_NNN.log`. If the game stood still, wait ten seconds before you leave it, and add
   `logs/rex/banjo_profiler.log`: it says what every thread was waiting for.
3. Your console, docked or handheld, and the clocks.

The logs hold settings, file names of the game and timings. They hold no account data.

## PROJECT Marea

[![PROJECT Marea: make Windows yours](app/splash/marea_en_1080.jpg)](https://discord.gg/7JYQ2s9dK3)

By the maker of this fork: a clock, weather and music on your Windows screen while you are away, in the colours of your wallpaper.
[See it on Discord](https://discord.gg/7JYQ2s9dK3). Marea is a separate program that has nothing to do with this game or its owners.
`startup_card = false` in `watchdogs_nx.toml` turns its card at the start off.

## Who made it

The port: [BanhMi93P](https://github.com/BanhMi93P), who takes [thanks on Ko-fi](https://ko-fi.com/banhmi93p). This version:
[makaka393](https://github.com/makaka393). Underneath: reNut by masterspike52, renut-nx and its base by
[ChanseyIsTheBest](https://github.com/ChanseyIsTheBest), optimisations by [StevensND](https://github.com/StevensND), the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) by Tom Clay and
contributors, [Xenia](https://xenia.jp), XenosRecomp by hedge-dev, and devkitPro's toolchain, libnx and deko3d. The full list is in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Licence and legal

GPL-3.0, as the original ([LICENSE](LICENSE)). The pictures and the name of PROJECT Marea belong to makaka393; you may pass them on
unchanged with this port.

A free fan project, not affiliated with or endorsed by Ubisoft, Microsoft or Nintendo. Watch Dogs and all trademarks belong to their
owners and are named only to say what this is for. You need your own legally obtained copy of the game. Homebrew can get a console
banned from Nintendo's online services; that risk is yours.
