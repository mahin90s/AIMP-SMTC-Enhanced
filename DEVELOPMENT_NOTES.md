# Development notes

- The project source was supplied as `aimp-smtc-sync-0.2.0.zip`.
- AIMP SDK v5.40 C++ headers were supplied separately and copied into `sdk/Sources/Cpp`.
- Target application: AIMP 5.40.2731; target OS: Windows 11 26H2.
- User does not have Visual Studio installed and prefers CI-based Windows x64 builds.
- User explicitly excluded internet-radio-specific metadata and artwork fallback behavior.
- Keep ordinary embedded/track artwork support from the original plugin.
- Existing timeline seek is absolute. Configurable step size should be associated only with explicit fast-forward/rewind commands, not the timeline scrubber.
- The settings UI and new preference wiring have not yet been implemented in this source revision; do not describe them as completed.
- No Windows build or runtime test has been performed in this environment.
- The original uploaded source archive had no LICENSE file; confirm upstream licensing before redistributing.
