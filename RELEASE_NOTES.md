# AIMP SMTC Enhanced 0.6.0

This is a development release candidate for AIMP 5.40.2731 on Windows 11 x64.

Highlights:
- Safer settings parsing and persistence verification.
- More thorough Windows SMTC session shutdown to reduce stale/duplicate media cards after plugin disable or AIMP restart.
- Versioned x64 ZIP package and SHA-256 checksum.

Please test settings persistence across AIMP restart and Windows reboot, then test session cleanup by stopping/restarting AIMP and toggling the plugin off/on. Keep your previous DLL as a rollback copy.

No internet-radio-specific metadata or artwork fallback features are included.
