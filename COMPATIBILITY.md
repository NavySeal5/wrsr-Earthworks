# Compatibility

## Supported configuration

Earthworks Planning `0.16.118-r8-5b-launcher-fallback` targets:

- Workers & Resources: Soviet Republic 1.2.0.9 (recorded Steam build 26953348).
- Windows x64, DirectX 11.1.
- TesmioLoader v0.4.6, Tesmio API 4.

The player approved this build for release with Vanilla UI Extender 1.26.5. Compatibility with other game versions, loader versions and rendering configurations is unconfirmed. Keep backups of saves and blueprints before you switch versions.

## Loader setup

Install TesmioLoader and subscribe to Earthworks. Run `Install-TesmioPlugin.cmd` from the Workshop item. For a manual installation, copy `plugins\EarthworksPlanning.dll` to `tesmioloader\plugins` and enable Earthworks. A local copy takes priority. Check the version and path in `tesmioloader.log` after each update.

[Vanilla UI Extender](https://steamcommunity.com/sharedfiles/filedetails/?id=3865934143) is required. Subscribe to the Workshop item and enable the plugin in TesmioLoader. The three Terrain tools buttons need version 1.21 or later. The green indicators need 1.26 or later. Version 1.26.1 and later can tell Earthworks when the game rebuilds the menu.

**Temporary backward compatibility.** If the extender is unavailable or Earthworks cannot confirm all three buttons in Terrain tools, the separate Earthworks button stays visible. **Ctrl+comma** also opens Projects. A manual copy of the extender in `tesmioloader\plugins` takes priority over the Workshop copy.

Republic Mod Loader (RML) 1.0.1 is retained as a fallback implementation, not a confirmed installation route for game 1.2.0.9. Its retained manifest lists game 1.1.1.13. Do not enable Earthworks in both loaders during the same game session.

## Languages

The mod interface provides Deutsch (German), English and Русский (Russian), with English as the default on first use and a persistent selection in Settings. Native names and descriptions for all three facilities are supplied in these languages and follow the game client's language independently of the mod interface. Native German building localization was confirmed; native English and Russian client runtime checks are not part of that confirmation.

## Native hooks

The plugin does not reject a game by executable timestamp or whole-file hash. Each native hook checks its target signature before patching. If a signature does not match, the affected hook must stay disabled and report the failure. This does not imply support for arbitrary game versions.

See [Known issues](KNOWN_ISSUES.md) for the retained native language registration messages. The player README contains the installation and usage instructions (`docs/PLAYER_INSTALLATION.md` in the repository; `README.md` in the Workshop package).
