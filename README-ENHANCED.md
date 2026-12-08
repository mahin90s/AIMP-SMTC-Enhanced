# AIMP SMTC Enhanced — development build

A native C++ AIMP plugin that publishes AIMP playback information to Windows System Media Transport Controls (SMTC).

## Target

- AIMP 5.40.2731
- Windows 11 26H2
- x64
- AIMP SDK 5.40 headers supplied with this workspace

## Current source baseline

The supplied v0.2.0 code already contains:

- Windows SMTC session integration
- Play, pause, stop, previous and next commands
- Timeline updates and absolute seeking
- Shuffle and repeat synchronization
- Playback-rate synchronization
- Album artwork extraction through the AIMP Album Art service
- Command availability updates

## Scope agreed for the enhanced fork

- Keep standard album-art support; no alternate artwork fallback system.
- Do not add internet-radio-specific metadata handling.
- Add an AIMP-accessible settings interface and per-feature toggles.
- Add configurable seek behavior where supported by Windows SMTC.
- Preserve playback, shuffle and repeat synchronization.

## Important implementation note about seek intervals

The standard SMTC timeline scrub event supplies an absolute requested playback position, not a configurable seek increment. A 5/10/15/30-second step can only sensibly apply to explicit rewind/fast-forward button commands if those buttons are exposed and enabled by the Windows SMTC implementation. It must not quantize the timeline slider or make normal seeking inaccurate.

## Build without installing Visual Studio on your PC

This repository includes a GitHub Actions workflow at `.github/workflows/build-windows.yml`. Push the source to a GitHub repository, then use **Actions → Build AIMP SMTC Enhanced → Run workflow**. The workflow builds Release x64 on a Windows Server 2022 runner and uploads the DLL and ZIP as downloadable artifacts.

The workflow is build automation, not proof that the plugin works on the target PC. The resulting DLL still needs runtime testing with AIMP 5.40.2731 and Windows 11 26H2.

## Local build (optional)

Requires Visual Studio 2022 Build Tools with **Desktop development with C++**, MSVC v143, and Windows SDK 10.0.26100.0 or newer. Run `build-x64.cmd` from a Developer Command Prompt.

## Licensing

The uploaded archive did not include a license file. Check the upstream repository's license and preserve all notices before publishing or redistributing a modified fork. Do not assume that source availability alone grants redistribution rights.
