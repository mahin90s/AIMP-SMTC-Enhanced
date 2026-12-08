# 0.6.0-dev validation checklist

Run this checklist after the GitHub Actions x64 build succeeds. Keep the previously working 0.5.0 DLL for rollback.

## Settings persistence

- [ ] Open AIMP Preferences > AIMP SMTC Enhanced.
- [ ] Change each checkbox and select a seek interval (5, 10, 15, 30, or 60 seconds).
- [ ] Apply settings and close AIMP normally.
- [ ] Reopen AIMP and confirm every setting is retained.
- [ ] Reboot Windows and confirm the settings remain unchanged.
- [ ] Optional corruption check: close AIMP, back up `AIMP-SMTC-Enhanced.ini`, set `SeekStepSeconds=999` and one boolean key to an invalid string, then start AIMP. The invalid seek step should fall back to 10 seconds and invalid boolean text should fall back to that option's default. Restore the backup afterward.

## Session lifecycle

- [ ] Start AIMP and play a track; confirm one Windows media session is shown.
- [ ] Exit AIMP completely; confirm its media card/session disappears or becomes inactive rather than remaining as a stale active session.
- [ ] Start AIMP again and play a track; confirm only one AIMP SMTC session appears.
- [ ] In AIMP Preferences, disable SMTC integration, apply, and confirm the Windows media session is cleared/disabled.
- [ ] Re-enable SMTC integration and confirm one working session returns.
- [ ] Repeat with AIMP restart while a track is playing.

## Regression checks

- [ ] Play, pause, previous, next, and stop controls.
- [ ] Timeline dragging seeks to the requested position.
- [ ] Rewind and fast-forward buttons use the selected interval.
- [ ] Shuffle and repeat synchronization.
- [ ] Embedded album artwork toggle.

Record any GitHub Actions build error or runtime issue before replacing the 0.5.0 backup permanently.
