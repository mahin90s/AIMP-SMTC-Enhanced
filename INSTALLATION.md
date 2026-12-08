# Installation and upgrade

## Fresh install or upgrade

1. Exit AIMP completely (check Task Manager if necessary).
2. Back up the currently installed `AimpSmtcSync.dll` and its plugin folder.
3. Remove or disable any other AIMP SMTC integration plugin. Running two SMTC plugins at once can create duplicate Windows media sessions.
4. Place `AimpSmtcSync.dll` in its own folder under AIMP's `Plugins` directory, for example `Plugins\\AIMP-SMTC-Enhanced\\AimpSmtcSync.dll`.
5. Start AIMP and enable the plugin under Preferences > Plugins if required.
6. Open AIMP Preferences and select **AIMP SMTC Enhanced**.
7. Apply the settings. Settings are stored in `AIMP-SMTC-Enhanced.ini` under the AIMP profile directory.

## Upgrade safety

Do not delete the existing plugin backup until the new build has been tested. If AIMP fails to load the updated DLL or Windows media controls stop working, close AIMP, restore the previous DLL, and restart AIMP.

## Uninstall

1. Close AIMP.
2. Remove the `AIMP-SMTC-Enhanced` plugin folder from AIMP's `Plugins` directory.
3. Optionally remove `AIMP-SMTC-Enhanced.ini` from the AIMP profile directory to reset the plugin's saved preferences.
4. Restart AIMP.

## Notes

- The plugin is built for Windows x64 and AIMP 5.40 SDK interfaces.
- Keep only one AIMP SMTC integration plugin enabled.
- This is a development build until the 0.6.0 build and runtime test plan have passed.
