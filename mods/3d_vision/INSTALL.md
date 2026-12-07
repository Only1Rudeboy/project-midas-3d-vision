# 3D Vision for Project Midas - installation guide (players)

Project Midas is a PC port of GoldenEye 007 (N64), rebuilt from decompiled C code. This repository
(https://github.com/Only1Rudeboy/project-midas-3d-vision, branch `main`) is Project Midas with the **3D Vision** mod by Rudeboy. It is built on the unmodified Project Midas 1.0.2b release and changes one thing only: **guards see and shoot in true 3D** (sight and shot lines are tested against the real level geometry, doors, objects and characters, with height and a vertical view limit; chain-link fences and mesh gates let sight and rounds through; glass panes and door windows can be seen through as in the original). Everything else plays like the original. See [README.md](README.md) for the full description.

**The game data is NOT included.** You need your own legally dumped GoldenEye 007 **USA** cartridge ROM
(12,582,912 bytes, `.z64`, `.v64` or `.n64`). Nobody can give it to you and you must never upload it anywhere.
The game only reads the ROM, it never changes it.

Don't want to do this by hand? Paste [AI_INSTALL_PROMPT.md](AI_INSTALL_PROMPT.md) into an AI coding agent.

---

## 1. What you need

| Item | Where it comes from |
|------|--------------------|
| Windows 10/11 (the game is a 32-bit program, fine on 64-bit) or Linux | - |
| A GPU with OpenGL 3.x drivers | your normal graphics driver |
| Your own **GoldenEye 007 (USA)** ROM | dumped from your own cartridge |
| `ProjectMidas.exe` + `SDL2.dll` built from this repository | a Windows download from Rudeboy if one is offered (GitHub **Releases** of this repo), or build it yourself (section 7), or let an AI agent do it |
| The files of this repository | https://github.com/Only1Rudeboy/project-midas-3d-vision > green **Code** button > **Download ZIP**, unzip it |

## 2. Folder layout

Make one game folder, for example `D:\Games\Project Midas 3D Vision`. When you are done it looks like this:

```
D:\Games\Project Midas 3D Vision\
  ProjectMidas.exe
  SDL2.dll
  gamecontrollerdb.txt          (from the build, recommended for gamepads)
  gamecontrollerdefault.txt     (from the build, optional)
  midas_ini_help.txt            (from the build: explains every midas.ini option)
  midas.ini                     (created by the game on first start)
  Data\
    GoldenEye 007 (USA).z64     (YOUR ROM - any file name works)
```

The game finds the ROM in this order: a ROM dragged onto `ProjectMidas.exe`, `--rom-file <path>`, the `GE_ROM`
environment variable, `rom=<path>` under `[data]` in `midas.ini`, every file in `Data\` (first valid USA image wins),
then `baserom.u.z64` next to the exe.

## 3. Step by step (Windows)

1. Create the game folder. If you already have one, **copy it to a backup folder first**.
2. Copy `ProjectMidas.exe`, `SDL2.dll` and the `.txt` files of the build into it.
3. Create the folder `Data` inside it.
4. Copy your ROM into `Data` (a copy - keep your original safe).
5. Double-click `ProjectMidas.exe`. On the first start it writes `midas.ini` next to the exe.
   If Windows SmartScreen warns, click **More info** > **Run anyway** (the exe is not code-signed).

## 4. Switch the mod on or off

The mod is **off** by default. All three ways change the same setting and save it to `midas.ini` at once:

- **In a mission:** press **Start** for the watch, flip to the **Game Options** page (Music/FX volume bars), choose **Gameplay** > **Port Options** and set **3D Vision** to ON or OFF.
- **On the file select screen:** **PORT OPTIONS** > **GAMEPLAY** > **Port Options** > **3D Vision**.
- **In `midas.ini`**, section `[display]`:

```
[display]
mod_3dvision=1   ; 1 = 3D Vision on, 0 = original guard sight (default)
```

Switching **on** takes effect at the **next level start** (the level geometry is read while the level loads). Switching **off** works at once. Single player only; multiplayer always uses the original rules.

All other keys are explained in `midas_ini_help.txt`.

## 5. Check that it works

1. The game starts to the GoldenEye title / menu (log line `ge: romdata: ROM = ...`).
2. Switch 3D Vision on and start (or restart) a mission.
3. `Data\Logs\ge_direct.log` shows `ge: 3dvision: on - ... rooms, ... triangles cached` at every level start while the mod is on.
4. Guards on a lower floor now spot you on a walkway above them; you can hide behind low cover or below a ledge.

Logs are in `Data\Logs\` (`ge_direct.log`, `crash.log` if there was a crash).

## 6. Uninstall

Delete the game folder (keep your ROM!). Nothing is installed anywhere else. Restore your backup if you had one.

## 7. Build from source

The Windows exe is cross-compiled with MinGW (i686) on Linux; the Linux build is 32-bit (i686). The repo's
`Dockerfile` (Ubuntu 24.04) installs the needed packages and SDL2 2.30.11 (Linux i686 + MinGW package).

```bash
git clone https://github.com/Only1Rudeboy/project-midas-3d-vision.git
cd project-midas-3d-vision
docker build -t midas-dev .          # or install the Dockerfile's packages yourself
docker run --rm -it -v "$PWD":/home/dev/project midas-dev
# inside the container:
cp /path/to/your/rom.z64 baserom.u.z64      # NEVER commit it (it is git-ignored)
make extract_u convert_props convert_chrs convert_guns   # extracts the assets from YOUR ROM
# Windows exe:
cmake -S . -B build/win -DCMAKE_TOOLCHAIN_FILE=<mingw-i686 toolchain file> -DGE_VIDEO=ON \
      -DSDL2_MINGW_ROOT=/home/dev/sdl2-mingw/SDL2-2.30.11/i686-w64-mingw32
cmake --build build/win -j
# Linux:
cmake -S . -B build/linux -DGE_VIDEO=ON -DSDL2_LINUX_ROOT=/home/dev/sdl2-linux-i686
cmake --build build/linux -j
```

Then copy the exe, `SDL2.dll` and the `.txt` files from the build folder as in section 3.
The mod code is in `port/src/mod_3dvision.c` / `.h`; the hooks in the game code are marked "3D Vision mod".

## 8. Troubleshooting

| Problem | Fix |
|---------|-----|
| "NO ROM" / the game closes at once | The ROM is not in `Data\`, not the **USA** version, or damaged. Check the size (12,582,912 bytes); `Data\Logs\ge_direct.log` says why it was refused. |
| `SDL2.dll was not found` | Copy `SDL2.dll` next to `ProjectMidas.exe`. |
| Guards behave exactly like before | Switching on only takes effect at the next level start, and only in single player. Check `mod_3dvision=1` in `midas.ini`. |
| I can't tell whether the mod is on | Look for `ge: 3dvision: on` in `Data\Logs\ge_direct.log`. |
| Black screen / crash at start | Update your graphics driver. Send `Data\Logs` with a bug report. |
| Settings are broken | Delete `midas.ini`; the game writes fresh defaults. |

Mod by Rudeboy. Project Midas and the GoldenEye decompilation by their authors (see `PROJECT_MIDAS.md`).
