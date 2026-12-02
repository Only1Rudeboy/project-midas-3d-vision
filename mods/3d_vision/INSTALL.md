# Installing the 3D Vision mod (Windows)

This mod ships as a complete Project Midas 1.0.2b build for Windows with the mod built in.
It does **not** contain the game: you need your own legally obtained copy of
**GoldenEye 007 (USA)** for the N64 as a cartridge image (dumped from your own cartridge).
No ROM is included and none will be provided.

## 1. What you need

- Windows 10 or 11 (the build is 32-bit and also runs on 64-bit Windows).
- A graphics card with OpenGL support.
- Your own GoldenEye 007 **(USA)** cartridge image, 12,582,912 bytes (12 MB).
  `.z64`, `.v64` or `.n64` all work. The file name does not matter.
  Other regions (PAL, Japan), modded or patched images and bad dumps are rejected.
  The expected SHA-1 of the `.z64` image is `abe01e4aeb033b6c0836819f549c791b26cfde83`.

## 2. Install

1. Download `ProjectMidas-3DVision-v1.0-windows.zip` from the release page.
2. Right-click the zip -> **Extract All...** and extract it to a folder of your choice, for
   example `C:\Games\ProjectMidas-3DVision`. Do not run the game from inside the zip.
   You can keep it separate from any other Project Midas install; each folder has its own
   settings and saves.
3. Copy your GoldenEye 007 (USA) cartridge image into the `Data` folder inside that folder,
   for example `C:\Games\ProjectMidas-3DVision\Data\goldeneye.z64`.
   (`Data\README.txt` lists other ways to point the game at the image.)

## 3. Start

Double-click `ProjectMidas.exe`.

If Windows SmartScreen says "Windows protected your PC", click **More info** -> **Run anyway**
(the exe is not code-signed).

On the first start the game writes `midas.ini` next to the exe.

## 4. Switch the mod on or off

The mod is **off** by default. There are three ways to switch it; all three change the
same setting and save it to `midas.ini` at once:

- **In a mission (watch menu):** press **Start** to bring up the watch, flip to the
  **Game Options** page (the one with the Music and FX volume bars), choose **Gameplay** -> **Port Options** and set
  **3D Vision** to ON (or OFF).
- **On the file select screen:** choose **PORT OPTIONS** -> **GAMEPLAY** ->
  **Port Options** and set **3D Vision** to ON (or OFF).
- **Or in `midas.ini`:** in the `[display]` section set
  ```
  mod_3dvision=1
  ```
  (`0` = off). Save the file and start the game.

Switching **on** takes effect at the **next level start** (start or restart a mission),
because the level geometry is read while the level loads. Switching **off** takes effect
at once, also in the middle of a mission.
3D Vision only works in single player; multiplayer always uses the original rules.

## 5. Uninstall

Delete the folder. Nothing is installed anywhere else.

## Troubleshooting

| Problem | What to do |
| --- | --- |
| The game says no cart image was found or it was rejected | The image must be the unmodified **USA** version, 12 MB. Check the SHA-1 above (in PowerShell: `Get-FileHash -Algorithm SHA1 <file>`; it must match for a `.z64`). Put it into the `Data` folder next to `ProjectMidas.exe`. `Data\Logs\ge_direct.log` says why an image was refused. |
| `SDL2.dll` missing | Extract the whole zip; `SDL2.dll` must stay next to `ProjectMidas.exe`. |
| Black screen or the window closes at once | Update your graphics driver. Send `Data\Logs\ge_direct.log` and `Data\Logs\crash.log` (if present) with a bug report. |
| I can't tell whether the mod is on | `Data\Logs\ge_direct.log` contains the line `ge: 3dvision: on - ... triangles cached` at every level start while the mod is on. |
| Guards behave exactly like before | Switching on takes effect at the next level start, and only in single player. Check `mod_3dvision=1` in `midas.ini`. |
| Settings are broken | Delete `midas.ini`; the game writes fresh defaults (the mod is off again). |

## Building from source

The source is on the `mods/3d_vision_v1` branch. Build it like Project Midas
(see `readme.md` in the repository: Docker, your own `baserom.u.z64` in the repository root,
`./scripts/extract_baserom.u.sh`, then the Windows CMake build). The mod code is in
`port/src/mod_3dvision.c` / `.h`; the hooks in the game code are marked "3D Vision mod".
