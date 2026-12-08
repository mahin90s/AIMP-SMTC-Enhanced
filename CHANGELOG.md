# Changelog

## 0.6.0-dev
- Hardened settings loading: malformed values fall back to safe defaults and unsupported seek intervals normalize to 10 seconds.
- Hardened settings saving: normalized values are flushed and read back for verification; AIMP displays a warning if persistence cannot be confirmed.
- Improved SMTC session teardown: clear metadata and timeline, stop playback status, disable all transport controls, reset repeat/shuffle/rate, unregister event handlers independently, and release callbacks before destroying the session window.
- Used a dedicated enhanced-plugin SMTC application/session identity and hidden-window class name.
- Fixed COM apartment cleanup in the artwork stream worker when stream creation throws.
- Added versioned package and checksum generation in GitHub Actions; tagged `v*` builds can be published as GitHub Releases.

## 0.5.0-dev
- Added AIMP Preferences settings page.
- Added persistent settings for SMTC, embedded artwork, shuffle/repeat sync, and seeking.
- Added native SMTC Rewind and FastForward button handling.
- Added configurable rewind/fast-forward interval: 5, 10, 15, 30, or 60 seconds.
