# Changelog

## v0.2.0 - 2026-09-29

### Added

- Publish the `AIMP SMTC Sync` application media identifier to SMTC.
- Publish album artist, genre, track number, and album track count metadata.
- Synchronize shuffle, track repeat, and playback rate in both directions.
- Reflect AIMP command availability in the SMTC transport buttons.
- Clear and disable the SMTC session when the AIMP playback stream ends.
- Embed file and product version `0.2.0` in the release DLL.

### Changed

- Listen for AIMP property and command-state events so SMTC stays current when settings change inside AIMP.
- Map SMTC playback-rate requests to AIMP Tempo in the supported `0.8` to `1.5` range.

### Compatibility notes

- SMTC repeat `None` and `Track` map directly to AIMP repeat off/on.
- SMTC repeat `List` is not falsely advertised as AIMP track repeat; unsupported requests are followed by a refresh of the actual AIMP state.
