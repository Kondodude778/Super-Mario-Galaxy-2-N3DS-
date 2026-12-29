# Super Mario Galaxy 2 – New Nintendo 3DS

<a href="https://discord.gg/bWfbfGHgR"><img src="https://raw.githubusercontent.com/Kondodude778/MKDD3DS/main/discord.jpg" alt="Join the project Discord" width="48" height="48"></a>
<a href="https://youtube.com/@kondo778?si=5JdK2GbGC7HQ7mqK"><img src="https://raw.githubusercontent.com/Kondodude778/MKDD3DS/main/OIP%20%284%29.webp" alt="Visit the project YouTube channel" width="48" height="48"></a>

An experimental native port of Super Mario Galaxy 2 for the New Nintendo 3DS family, built upon the foundations of GalaxyCTR by Im-Monee.

This project aims to bring the original Wii experience to handheld hardware while maintaining smooth performance, faithful gameplay, and a dedicated Nintendo 3DS interface.

## Native N7 preview

This repository contains the ARM11 runtime, PICA200 shader, scripted checks and build tools. The runtime uses libctru and Citro3D. Gameplay targets 20, 25 or up to 60 FPS depending on profile. The extended map view targets 30 FPS. Sustained frame rates and startup on physical hardware remain unverified. A previous build had reports of audio with black screens.

## Build on Windows

1. Install devkitPro at `C:\devkitPro` with devkitARM, libctru, Citro3D, Picasso, smdhtool and 3dsxtool. Install Python 3 for resource verification.
2. Download and unzip the source or clone this repo. Open PowerShell in the repository root.
3. Compile and link without any game files.

```powershell
cd native
.\build.ps1 code
```

This produces `Galaxy2-Native-N7.elf`. The ELF alone cannot run the game.

4. For a playable package you need the **prepared N7 resource set**. Place the 69 files directly inside `native/preview/`. If you already have your own locally prepared N7 build, you can recover those resources in a clean checkout with the command below. Replace the example path with yours. The tool verifies each file against `resources.json` and refuses to overwrite an existing folder.

```powershell
python resources.py "D:\MyBuilds\Galaxy2-Native-N7.3dsx"
```

5. Package the game from the same native folder.

```powershell
.\build.ps1
```

The output is `native/Galaxy2-Native-N7.3dsx`. The build uses the default libctru icon unless you provide a local `demo.smdh`. Copy the 3DSX into its own directory under `/3ds/` on your SD card to test in the Homebrew Launcher. Back up existing Galaxy2N5 saves and icons before testing. Check `/Galaxy2-N7.log` on the SD card for boot progress.

**Resource limitation** This snapshot does not include the raw Wii disc conversion pipeline. A clean clone and a Wii disc image alone are insufficient to create a playable package. Keep game data, audio, saves and packaged builds out of public commits.

## Controls and testing

- Hold A and B at the title. Use the D-pad and A or touch to select a file and icon.
- On the map use the D-pad to fly, X to zoom and A to select. Sky Station and Yoshi Star open a six-slot mission picker. Press B to cancel. A Star Bit marks a cleared mission.
- Spin with L or R near a Launch Star or Yoshi egg. Hold a jump button to flutter while mounted, use Y for the tongue and ZL to dismount.
- Press Start to pause and select Performance to change the profile.
- Run `.\build.ps1 check` to compile a separate scripted test build. Use an isolated emulator SD directory. The checks force positions and scene transitions, write test saves and frame captures, and create `passed7.bin` on success. Remove any old success marker before testing.

## Mission coverage

Each course has two main slots, one timed slot and three Green Star slots. These are experimental native objectives. Routes, enemy groups, boss behavior, clocks and Green Star locations are approximate. The other map destinations are test scenes. Full cutscenes, power-ups, character animations, audio coverage and end-to-end playthroughs are unfinished.

Development is assisted by AI tools.

## Credits

- **[Im-Monee](https://github.com/Im-Monee)** – Creator of [GalaxyCTR](https://github.com/Im-Monee/galaxyctr-beta), which serves as the foundation for this port.
- **[SMGCommunity](https://github.com/SMGCommunity/Petari)** – Petari decompilation project.
- **devkitPro and Citro3D contributors** – Nintendo 3DS development tools and libraries.
- **Nintendo** – Original game, characters, music, and assets.

Special thanks to Im-Monee for his incredible work on GalaxyCTR, without which this project would not have been possible.

## Disclaimer

This is an unofficial, fan-made homebrew project and is not affiliated with or endorsed by Nintendo. Users must provide their own legally obtained copy of Super Mario Galaxy 2.
