# Installation — AIMP SMTC Enhanced

> This package is a development build. Install only after a successful Windows CI build and keep a copy of the original plugin folder so you can roll back.

1. Close AIMP completely (also check the notification area and Task Manager).
2. Locate AIMP's plugin directory. In a standard installation it is under the AIMP installation directory in `Plugins`.
3. Create a folder named `AIMP-SMTC-Enhanced` inside `Plugins`.
4. Copy `AimpSmtcSync.dll` into that folder.
5. Start AIMP and open **Preferences → Plugins**. Enable the plugin if it is listed but disabled.
6. Test play/pause, next/previous and the Windows media flyout.

To uninstall, close AIMP and remove the `AIMP-SMTC-Enhanced` folder.

If AIMP reports that the plugin cannot be loaded, remove the folder and share the exact error. Do not install a DLL built for a different architecture.
