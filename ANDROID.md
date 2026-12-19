# Out on Parole for Android

Native port: the same C game, raylib's Android backend (NativeActivity, OpenGL ES 3.0), AAudio sound and
on-screen touch controls. The desktop build is unchanged (`make`).

## Get the APK

**GitHub Actions** (`.github/workflows/android.yml`): push to `main`, or run the workflow by hand. The APK is the
`OutOnParole-apk` artifact. Push a tag like `v0.1` and it is also attached to a GitHub release.

**Android Studio**: open the `android/` folder (needs the NDK 27.2 and CMake 3.22 from the SDK Manager, plus
python3 with numpy and ffmpeg on the PATH for the first configure). Run on a device with OpenGL ES 3.0, Android 8+.

**Command line**: `cd android && gradle assembleRelease` (or run `gradle wrapper` once to get `./gradlew`).
Output: `android/app/build/outputs/apk/release/app-release.apk`, signed with the debug key unless you set
`KEYSTORE_FILE`, `KEYSTORE_PASSWORD`, `KEY_ALIAS`, `KEY_PASSWORD` (in CI: secrets `KEYSTORE_B64` as base64 of the
.jks, plus the other three).

## Art assets

The real models are baked from `raw/` through Blender (`tools/pack.py`), and `raw/` is not in the repository.
So the build generates stand-ins with `tools/placeholder_assets.py`: boxy cars, blocky people, procedural walk,
run, aim and driving animations, in the exact blob format the game loads (`tools/test/run.sh` verifies that).

To ship the real art: on a machine that has `raw/` run `make build/assets.c`, then commit that file as
`art/assets.c`. CI and CMake use it automatically.

## Controls

| | |
|---|---|
| Left thumb | floating stick. About 60% jogs, the outer edge sprints. In a car: left/right steer, up gas, down brake/reverse |
| Right thumb | drag to look. FIRE also looks while held |
| FIRE / AIM / RELOAD / JUMP | right cluster; JUMP is the handbrake in a car |
| `<` `>` | switch weapon (also browse the shop) |
| CAR / EXIT | get in or out |
| DUCK | crouch toggle |
| HORN / CAM | in a car |
| MAP | toggle the full map |
| II or Back | pause |

## What changed in the code

| File | Change |
|---|---|
| `src/render.c`, `src/city.h`, `src/world.c` | GLSL ES 3.00 header and precisions, no clamp-to-border / `glDrawBuffer` / float depth type, no MSAA path (alpha cut at 0.5 instead of alpha-to-coverage), 2048 shadow map, adaptive internal resolution (50-100%) |
| `src/out.c` | AAudio backend |
| `src/touch.c`, `src/touch.h` | new: touch input and on-screen controls |
| `src/main.c` | Android input path, no cursor/session recording/command line, pauses when the app returns from the background |
| `src/hud.c` | 1.2x UI scale, smaller radar, touch help on the pause screen |
| `src/platform_android.c` | new: stdout/stderr to logcat (`adb logcat -s OutOnParole`) |
| `android/` | Gradle + CMake project, `MainActivity` (immersive mode, notch) |
| `tools/placeholder_assets.py` | new: stand-in models and animations |

## Notes

* raylib is built from the `6.0` tag (the version the code targets: `Mesh.boneIndices`). Change `RAYLIB_TAG`.
* Not run on a device from here (no Android toolchain or network in the sandbox). If the first build reports a compile
  or shader error, `adb logcat -s OutOnParole` prints it, including GLSL logs.
* GPU memory: world texture array 48 x 512 x 512 sRGB with mips (about 67 MB). Fine on 4 GB phones; lower `TS` in
  `src/world.c` for older devices.
