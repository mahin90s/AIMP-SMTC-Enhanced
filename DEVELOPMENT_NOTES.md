# Development notes

- Base source: user-provided `aimp-smtc-sync-0.2.0.zip` from `kongrolo/aimp-smtc-sync`.
- SDK: user-provided AIMP SDK v5.40; C++ headers included under `sdk/Sources/Cpp`.
- User target: AIMP 5.40.2731 and Windows 11 26H2.
- User does not have Visual Studio installed; use GitHub Actions on `windows-2022`.
- User excluded internet-radio-specific metadata and artwork fallback behavior. Existing artwork retrieval for the playing item remains available and can be disabled in settings.
- New settings page stores settings in `AIMP-SMTC-Enhanced.ini` under the AIMP profile path.
- Windows SMTC exposes dedicated FastForward and Rewind buttons and enable flags. The selected seek interval applies to those buttons; the timeline scrubber continues to seek to its absolute requested position.
- Supported interval choices are 5, 10, 15, 30, and 60 seconds.
- This source revision has not been compiled in this environment. A successful GitHub Actions build and runtime testing are still required.
- The supplied upstream source archive did not contain a LICENSE file. The upstream GitHub repository also has no LICENSE file listed. Keep derivative work private unless permission/licensing is clarified with the upstream author.
