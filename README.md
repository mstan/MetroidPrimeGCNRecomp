# Metroid Prime

This project uses [gcnllr](https://github.com/mstan/gcnllr) to run the
original GameCube game on Windows. It targets the USA disc, revision 0
(`GM8E01`). Other revisions and the Wii games have different layouts.

## Playing

Open **Metroid Prime**, select your original disc image and choose **Play**.
The launcher verifies the image and remembers your selection. Keep the image
available while playing. The game reads it without modifying it.

The original presentation uses a 4:3 picture, 1x internal resolution and
native timing. Assign a controller to Player 1 in Controls. Gameplay
Diagnostics is available in Mods and records sessions by default.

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
