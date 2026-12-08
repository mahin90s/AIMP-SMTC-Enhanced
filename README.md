# AIMP SMTC Enhanced 0.5.0-dev

Native x64 AIMP plugin integrating playback with Windows System Media Transport Controls (SMTC).

## Implemented in this development revision

- AIMP Preferences settings page
- Persistent settings in the AIMP profile directory
- Master SMTC enable/disable
- Embedded album-art display toggle
- Shuffle synchronization toggle
- Repeat synchronization toggle
- Timeline seeking toggle
- Native SMTC Rewind and FastForward button handling
- Configurable rewind/fast-forward step: 5, 10, 15, 30, or 60 seconds

## Explicit exclusions

- No internet-radio-specific metadata features
- No artwork fallback/search system; existing embedded/local artwork support is retained

## Build without installing Visual Studio locally

Use the GitHub Actions workflow `.github/workflows/build-windows.yml`. The repository must retain the supplied AIMP SDK headers in `sdk/Sources/Cpp`. The workflow builds Release x64 on a Windows GitHub-hosted runner and uploads a ZIP artifact.

## Target environment

- AIMP 5.40.2731 (tested by the user with the earlier baseline build)
- Windows 11 26H2
- AIMP SDK v5.40 C++ headers

The 0.5.0-dev changes have not yet been compiled or runtime-tested. Run the GitHub Actions workflow and test the resulting DLL before treating this as a release.
