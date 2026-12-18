# Metroid Prime

> [!WARNING]
> **Early preview — playtesters wanted**
>
> This game boots and appears to run well, but hasn’t been tested from start to finish.
>
> We’re sharing the source to show what [gcnllr](https://github.com/mstan/gcnllr) can do and find early playtesters. Build from source or [join RAID](https://discord.gg/Ad9BwSzctP) to request a playtest build.

![Metroid Prime gameplay](docs/preview/01-the-frigate-in-ultrawide.jpg)

<a href="docs/preview/02-landing-on-tallon-iv.jpg"><img src="docs/preview/02-landing-on-tallon-iv.jpg" width="49%" alt="Metroid Prime — landing on tallon iv"></a> <a href="docs/preview/03-samus-in-orbit.jpg"><img src="docs/preview/03-samus-in-orbit.jpg" width="49%" alt="Metroid Prime — samus in orbit"></a>

This project uses [gcnllr](https://github.com/mstan/gcnllr) to run the
original GameCube game on Windows. It targets the USA disc, revision 0
(`GM8E01`). Other revisions and the Wii games have different layouts.

## Playing

Open **Metroid Prime**, select your original disc image and choose **Play**.
The launcher verifies the image and remembers your selection. Keep the image
available while playing. The game reads it without modifying it.

Assign a controller or Keyboard to Player 1 in Controls. Gameplay
Diagnostics is available in Mods and records sessions by default.

## Picture and motion

New profiles start with Fit to screen, 2× internal resolution and the
game's own frame rate. In Mods, choose a fixed 16:9, 21:9 or 32:9 view
or leave Fit to screen selected to follow the window. Internal resolution
can be set independently from 1× to 4×. Frame interpolation offers
Display refresh and fixed rates including 120 fps. It generates display
frames between updates without changing how often the game processes input.

For the original picture, turn off Widescreen and Frame interpolation
and select 1× internal resolution. The launcher remembers your choices.

## Fusion Suit

Enable **Fusion Suit** in Mods before Play to use the original bonus
outfit without connecting a Game Boy Advance. This applies to new and
existing games. Turn it off to use the suit preference on the memory card.
The mod leaves the link status, equipment and other bonuses alone.

## Mouse and keyboard

Select Keyboard in Controls and enable Mouse + Keyboard in Mods. Click
inside the game during play to capture the mouse. Press Esc to release it
and adjust sensitivity. Use Mods for key bindings and Invert Y. To return
to controller play, assign the gamepad to Player 1.

| Action | Default input |
| --- | --- |
| Move and strafe | W A S D |
| Look and jump | Mouse and Space |
| Fire or charge, launch missile | Left and right mouse buttons |
| Lock on, scan or grapple | Hold F or Shift |
| Cycle available visors | Q and R or the two side buttons |
| Power, Wave, Ice and Plasma Beams | 1, 2, 3 and 4 |
| Enter or leave Morph Ball | Ctrl |
| Bomb and Power Bomb | Left click and E |
| Boost Ball | Hold Shift to charge, then release |
| Spider Ball | Hold right mouse button |
| Map and pause | Tab and Enter |
| Navigate menus | W A S D |
| Confirm and go back | Space or left click, Backspace or right click |

Equipment becomes available through the game's normal progression.

## Building from source

Initialize the pinned dependencies and run the shared title builder from
the repository root. Provide your own original image and writable work and
cache directories outside the checkout.

```powershell
git submodule update --init --recursive
python gcnllr/tools/title.py --title title.json build --disc ORIGINAL.iso --work-root WORK --cache CACHE --quality release
python gcnllr/tools/title.py --title title.json package --work-root WORK --output OUTPUT
```

The compiler uses the retail executable and the module selected by this
revision, `NESemuP.rel`. The two alternate files share its module ID.
The title profile distinguishes them so that only the active variant enters
the native catalogue. The retail loader still controls when a module loads.

The [Metroid Prime decompilation](https://github.com/encounter/prime/tree/a2c201d5647a3d64d75aa772e10ff76f9c1f8fbe)
contributes function names, ranges, section classifications and source
file mappings from `config/GM8E01_00`. The engine checks both module hashes
before using these annotations. The assembly routine `ksNesEmuFrameAsm`
has no declared size. The profile supplies its verified text range from
0x1bc4 through the branch at 0x33f0, immediately before the next function.
Native code comes from the original disc.
To inspect the mappings after preparation, run

```powershell
python gcnllr/tools/title.py --title title.json annotations --work-root WORK --checkout third_party/prime --output WORK/annotations
```

Keep disc images, generated code, game data, profiles and memory cards out
of Git. Original project files use the MIT license. Dependencies retain
their own terms and attribution. Executables linking GPL components remain
subject to the applicable GPL terms. See the engine's THIRD_PARTY.md.

---

<p align="center">
  <sub><b>R.A.I.D. — Retro AI Development</b> · a Discord for AI-assisted retro reverse-engineering, decomp &amp; recomp</sub>
</p>

<p align="center">
  <a href="https://discord.gg/Ad9BwSzctP"><img src=".github/raid-discord.png" alt="Join the Retro AI Development (R.A.I.D.) Discord" width="200"></a>
</p>
