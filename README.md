# Source Dock plugin for OBS Studio

Plugin for OBS Studio to add docks.

# Download

https://obsproject.com/forum/resources/source-dock.1317/

# Install (Windows)
Requires OBS Studio 33.0 or newer. The installer puts the plugin in the location OBS Studio 33 introduced:

```
%ProgramData%\obs-studio\plugins\source-dock\source-dock.dll
%ProgramData%\obs-studio\plugins\source-dock\data\
```

For portable OBS Studio, extract the zip into the `plugins` folder next to `bin`.

# Build (Windows)
Requires Visual Studio 2026 with Windows SDK 10.0.26100.
- `build-local-vs18.cmd` downloads the dependencies, builds, and installs to `release/RelWithDebInfo`
- `installer/build-installer.ps1` creates the installer and zip in `release` (requires EXEpress 6 Pro)

# Donations
https://www.paypal.me/exeldro
