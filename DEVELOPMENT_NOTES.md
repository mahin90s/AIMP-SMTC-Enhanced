# Development notes

- Base source: user-provided `aimp-smtc-sync-0.2.0.zip` from `kongrolo/aimp-smtc-sync`.
- SDK: user-provided AIMP SDK v5.40; C++ headers included under `sdk/Sources/Cpp`.
- User target: AIMP 5.40.2731 and Windows 11 26H2.
- User does not have Visual Studio installed; build with GitHub Actions on `windows-2022`.
- User excluded internet-radio-specific metadata and artwork fallback behavior. Existing embedded/local artwork support remains and can be disabled in settings.
- Settings are stored in `AIMP-SMTC-Enhanced.ini` under the AIMP profile path.
- 0.6.0-dev validates booleans and seek-step values, flushes profile settings, and reads them back to verify persistence. A warning is shown if the save cannot be verified.
- 0.6.0-dev clears the SMTC display/timeline, stops playback status, disables transport controls, resets repeat/shuffle/rate, removes each event token independently, clears callbacks, and then releases the session/window during shutdown.
- The SMTC session is tied to a dedicated hidden window. Destroying it after disabling/clearing the session is intended to avoid stale cards after plugin teardown/reinitialization; verify using `TEST-PLAN.md`.
- Build workflow generates a versioned x64 ZIP and SHA-256 checksum. Pushing a `v*` tag publishes a GitHub Release if the build succeeds.
- This source revision has not been compiled in this environment. A successful GitHub Actions build and runtime testing are required before treating it as stable.
- The supplied upstream source archive did not contain a LICENSE file. Keep derivative source private unless permission/licensing is clarified with the upstream author.
