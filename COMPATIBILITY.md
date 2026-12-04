# Compatibility

## Supported configuration

Earthworks Planning `0.16.107-r8-5b-fix3` targets:

- Workers & Resources: Soviet Republic 1.2.0.9 (recorded Steam build 26953348).
- Windows x64, DirectX 11.1.
- TesmioLoader v0.4.6, Tesmio API 4.

The Tesmio installation route and the planning and interface changes were reviewed in this configuration. The final reference-field layout adjustment has not been separately reviewed in game. Compatibility with other game versions, loader versions and rendering configurations is not established. Older Earthworks builds have not been verified to reproduce the new mixed cut/fill grading plans. Keep backups of saves and blueprints before switching versions.

## Loader setup

Install TesmioLoader, subscribe to Earthworks and start the game through Tesmio. TesmioLoader 0.4.6 discovers `plugins/EarthworksPlanning.dll` in the subscribed Workshop item. Keep that folder intact. A separate manual DLL copy into the game's plugins folder is not required. Check the loader log for the loaded DLL path and version if an older manually installed copy exists. Back up or remove duplicate local copies outside the game installation. The included `Install-TesmioPlugin` scripts remain available for intentional local installations.

Republic Mod Loader (RML) 1.0.1 is retained as a fallback implementation, not a confirmed installation route for game 1.2.0.9. Its retained manifest lists game 1.1.1.13. Do not enable Earthworks in both loaders during the same game session.

## Languages

The mod interface provides Deutsch (German), English and Русский (Russian), with English as the default on first use and a persistent selection in Settings. Native names and descriptions for all three facilities are supplied in these languages and follow the game client's language independently of the mod interface. Native German building localization was confirmed; native English and Russian client runtime checks are not part of that confirmation.

## Native hooks

The plugin does not reject a game by executable timestamp or whole-file hash. Each native hook checks its target signature before patching. If a signature does not match, the affected hook must stay disabled and report the failure. This does not imply support for arbitrary game versions.

See [Known issues](KNOWN_ISSUES.md) for the retained native language registration messages. The player README contains the installation and usage instructions (`docs/PLAYER_INSTALLATION.md` in the repository; `README.md` in the Workshop package).
