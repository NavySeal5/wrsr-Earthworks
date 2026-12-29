# Earthworks Planning

Earthworks Planning adds editable terrain Sites, named Projects, and dedicated Small, Medium, and Large facilities to *Workers & Resources: Soviet Republic*.

The extended planning tools include slope values in degrees and percent, precise point slopes, grading and individual side slopes, undo and redo, exact dimensions and rotation, project and Site duplication, a Blueprint Library, and terrain section profiles. The overlay defaults to English on first use and supports German and Russian as persistent alternatives; all three facilities also have native building texts in these languages.

For installation, controls and feature explanations, start with the [player README (DE/EN/RU)](docs/PLAYER_INSTALLATION.md). Read the [compatibility notes](COMPATIBILITY.md), [known issues](KNOWN_ISSUES.md), and [change log](CHANGELOG.md) before using or updating the mod. See the [documentation index](docs/INDEX.md) for developer notes and stage records.

## Loader support

TesmioLoader is the primary loader. Republic Mod Loader (RML) is retained as a fallback path, but is not verified for game 1.2.0.9 and this version of Earthworks. Do not load the plugin through both loaders in the same game session.

Earthworks targets game 1.2.0.9 (Windows x64, DirectX 11.1) with TesmioLoader v0.4.6 (API 4). Subscribe to get the files. Run `Install-TesmioPlugin.cmd` from the Workshop item or copy `plugins\EarthworksPlanning.dll` to `tesmioloader\plugins` and enable Earthworks. Update the local DLL after each release. Check its version and path in `tesmioloader.log`. Open the Blueprint Library once to migrate existing templates to `%LOCALAPPDATA%\EarthworksPlanning\Blueprints`. The original files stay in place. See [player installation](docs/PLAYER_INSTALLATION.md) and [Tesmio playtest setup](docs/TESMIO_PLAYTEST.md).

Earthworks now requires [Vanilla UI Extender](https://steamcommunity.com/sharedfiles/filedetails/?id=3865934143). Subscribe to it and enable it in TesmioLoader. Open Projects, New Site and Blueprint Library from **Terrain tools**. A green light shows which windows are open. If a button is missing, use the separate Earthworks button or **Ctrl+comma**. Support without the extender is temporary.

The retained RML fallback uses `plugins/EarthworksPlanning.rml.json` beside the DLL. Its manifest still lists game 1.1.1.13. For the retained RML diagnostic path, both the plugin and Workshop content must be enabled in the RML playlist; this is not a confirmed installation route for 1.2.0.9.

The plugin loads through TesmioLoader API 4 without checking the game executable timestamp or whole-file hash. Each native hook still checks its target signature before patching.

## Version

`VERSION` is the single source for the plugin, CMake project, RML manifest, and package name. The current version is `0.16.118-r8-5b-launcher-fallback`. Keep the version unchanged for verification builds and documentation-only changes; coordinate new release versions with the maintainer.

## Development

Read [IMPLEMENTATION_PLAN.md](IMPLEMENTATION_PLAN.md), [decision register](docs/DECISIONS.md), and [stage review log](docs/STAGE_REVIEWS.md) for historical development context before changing gameplay or UX behavior. The project uses staged implementation and user-run in-game reviews. Do not perform in-game tests unless the user explicitly asks.

Required build tools are Git for Windows and Visual Studio 2022 with the components in `.vsconfig`. Run `scripts/Fetch-Dependencies.ps1` to restore the pinned Tesmio API 4 SDK, RML fallback source, and upstream Dear ImGui source. This script does not install a game loader.

Build the player plugin with:

```powershell
./scripts/Build.ps1
```

Build the developer UI separately with `scripts/Build-DeveloperUI.ps1`. Build outputs and fetched dependencies are ignored by Git. Keep build paths short on Windows. Run CTest against the Windows Release build before distributing a new DLL. The planning and UI changes have been reviewed in game; the final reference-field layout adjustment has portable layout test coverage and no separate in-game verification. A successful build alone does not establish in-game compatibility.

## Release candidate package

Run `scripts\Build-ReleasePackage.ps1 -GameRoot "D:\SteamLibrary\steamapps\common\SovietRepublic"` to build and stage the existing item from `assets/workshop/workshopconfig.ini`. Omit `-GameRoot` to check the parent folder, the Steam library on the project drive and the default Steam folder. For an isolated check, supply a test folder with the game donor file and a copy of the item configuration and preview.

The script prepares the release in `build\playtest\EarthworksPlanning-Release`. It checks the DLL version, six icons, three facility declarations and three native language registrations. It copies changed files to `media_soviet\workshop_wip\3839682596` and checks their hashes. The package includes the three facilities, nine translation files, DLL, RML manifest, installers, player guide, release notes, compatibility notes and licenses. The player README comes from `docs/PLAYER_INSTALLATION.md`. The script preserves `workshopconfig.ini` and `previewimage.png`. It stages `description.txt` separately. Apply that text only during an authorized Workshop update. The script does not upload files.

The release builder reads native donor configuration from the game's `media_soviet` data (a copy of `buildings_types/muddy_construction.ini` can be used in an isolated verification workspace). It writes generated facility inputs under `build` and does not install the plugin or change TesmioLoader settings.

## Local Tesmio development launch

Build the developer UI with `scripts/Build-DeveloperUI.ps1`. With Steam running, close the game and the project-local TesmioLoader window. Run `launch-prototype.cmd`. It stages the developer plugin and facility assets, enables Earthworks in the isolated Tesmio configuration, then opens the project-local launcher. It does not start a game session or load a save. Errors pause the command window.

Use `launch-rml-fallback.cmd` to open the retained RML diagnostic path. `launch-diagnostics.cmd` remains a legacy alias for that fallback.

The three native language registration log messages are a known issue. No functional impairment was observed in the tested configuration; the internal parser cause remains unresolved. See [known issues](KNOWN_ISSUES.md).

A successful loader start does not prove that native hooks work. Use a disposable save and report the observed game and loader logs.
