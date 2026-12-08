# AIMP SMTC Enhanced 0.5.0-dev

Enhanced native AIMP plugin for Windows System Media Transport Controls.

## Settings page

The plugin adds an AIMP Preferences page with persistent options for:

- Enable/disable Windows SMTC integration
- Show/hide embedded album artwork
- Synchronize shuffle
- Synchronize repeat
- Enable/disable Windows timeline, rewind and fast-forward seeking
- Choose a rewind/fast-forward interval: 5, 10, 15, 30 or 60 seconds

Settings are stored in `AIMP-SMTC-Enhanced.ini` under the AIMP profile directory.

## Seeking behavior

Windows SMTC exposes absolute timeline seeking plus dedicated FastForward and Rewind buttons. Timeline dragging seeks to the requested absolute position; the separate buttons seek by the configured interval.

## Build

Use the included GitHub Actions workflow to build Release x64 on a Windows runner. The repository includes AIMP SDK v5.40 C++ headers at `sdk/Sources/Cpp`.
