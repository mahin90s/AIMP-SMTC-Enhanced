# AIMP SMTC Enhanced 0.6.0-dev

Native x64 AIMP plugin integrating playback with Windows System Media Transport Controls (SMTC).

## Included functionality

- AIMP Preferences settings page
- Persistent settings in the AIMP profile directory
- Master SMTC enable/disable
- Embedded album-art display toggle
- Shuffle synchronization toggle
- Repeat synchronization toggle
- Timeline seeking toggle
- Native SMTC Rewind and FastForward button handling
- Configurable rewind/fast-forward step: 5, 10, 15, 30, or 60 seconds
- Validated INI settings with save/read-back verification
- Explicit SMTC session cleanup when the plugin is disabled or finalized

## Explicit exclusions

- No internet-radio-specific metadata features
- No artwork fallback/search system; existing embedded/local artwork support is retained

## Build

Use `.github/workflows/build-windows.yml`. GitHub Actions builds Release x64 on a Windows runner using MSBuild and the AIMP SDK v5.40 headers in `sdk/Sources/Cpp`. No local Visual Studio installation is required.

## Target environment

- AIMP 5.40.2731
- Windows 11 26H2
- AIMP SDK v5.40 C++ headers

The 0.6.0-dev changes have not yet been compiled or runtime-tested. A successful GitHub Actions build is required first, followed by runtime testing in AIMP.
