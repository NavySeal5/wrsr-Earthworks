# Earthworks Planning

Earthworks Planning adds editable terrain Sites, named Projects, and dedicated Small, Medium, and Large facilities to *Workers & Resources: Soviet Republic*.

The extended planning tools include slope values in degrees and percent, precise point slopes, grading and individual side slopes, undo and redo, exact dimensions and rotation, project and Site duplication, a Blueprint Library, and terrain section profiles. The overlay defaults to English on first use and supports German and Russian as persistent alternatives; all three facilities also have native building texts in these languages.

For installation, controls and feature explanations, start with the [player README (DE/EN/RU)](docs/PLAYER_INSTALLATION.md). Read the [compatibility notes](COMPATIBILITY.md), [known issues](KNOWN_ISSUES.md), and [change log](CHANGELOG.md) before using or updating the mod. See the [documentation index](docs/INDEX.md) for developer notes and stage records.

## Loader support

TesmioLoader is the primary loader. Republic Mod Loader (RML) is retained as a fallback path, but is not verified for game 1.2.0.9 and this version of Earthworks. Do not load the plugin through both loaders in the same game session.

Earthworks targets game 1.2.0.9 (Windows x64, DirectX 11.1) with TesmioLoader v0.4.6 (API 4). TesmioLoader 0.4.6 automatically loads `EarthworksPlanning.dll` from the subscribed Workshop item’s `plugins` subfolder. You no longer need to copy the DLL to the game’s own `plugins` folder. Remove or back up an older manually installed Earthworks DLL outside the game folder because a local DLL can take precedence. Keep the Workshop `plugins` subfolder intact. Open the Blueprint Library to migrate existing templates to `%LOCALAPPDATA%\EarthworksPlanning\Blueprints`. The original files stay in place. Use Open blueprint folder to access or back up your templates. For optional local development only, use `Install-TesmioPlugin.cmd`. See [player installation](docs/PLAYER_INSTALLATION.md) for all three languages and [Tesmio playtest setup](docs/TESMIO_PLAYTEST.md).

The retained RML fallback uses `plugins/EarthworksPlanning.rml.json` beside the DLL. Its manifest still lists game 1.1.1.13. For the retained RML diagnostic path, both the plugin and Workshop content must be enabled in the RML playlist; this is not a confirmed installation route for 1.2.0.9.

The plugin loads through TesmioLoader API 4 without checking the game executable timestamp or whole-file hash. Each native hook still checks its target signature before patching.

## Version

`VERSION` is the single source for the plugin, CMake project, RML manifest, and package name. The current version is `0.16.107-r8-5b-fix4`. Keep the version unchanged for verification builds and documentation-only changes; coordinate new release versions with the maintainer.

## Development

Read [IMPLEMENTATION_PLAN.md](IMPLEMENTATION_PLAN.md), [decision register](docs/DECISIONS.md), and [stage review log](docs/STAGE_REVIEWS.md) for historical development context before changing gameplay or UX behavior. The project uses staged implementation and user-run in-game reviews. Do not perform in-game tests unless the user explicitly asks.

Required build tools are Git for Windows and Visual Studio 2022 with the components in `.vsconfig`. Run `scripts/Fetch-Dependencies.ps1` to restore the pinned Tesmio API 4 SDK, RML fallback source, and upstream Dear ImGui source. This script does not install a game loader.

Build the player plugin with:

```powershell
./scripts/Build.ps1
```

Build the developer UI separately with `scripts/Build-DeveloperUI.ps1`. Build outputs and fetched dependencies are ignored by Git. Keep build paths short on Windows. Run CTest against the Windows Release build before distributing a new DLL. The planning and UI changes have been reviewed in game; the final reference-field layout adjustment has portable layout test coverage and no separate in-game verification. A successful build alone does not establish in-game compatibility.

## Release candidate package

Run `scripts/Build-ReleasePackage.ps1`. It builds the player plugin, prepares the three facility inputs, and stages the release files directly in the existing Workshop item folder named by `assets/workshop/workshopconfig.ini`. It updates the three building declarations and preserves the item's current title, owner, description, tags, and visibility. The same catalog (`docs/localization/building_texts.json`) provides the native English, German and Russian texts. The release script generates all nine UTF-8 text files, writes the six stable name/description IDs into the three building INIs, and adds the three registration directives to the existing Workshop config. No separate language patch or new Workshop ID is required. The game client language controls the native building text; the mod language controls the overlay. The staged files include the game content, description and preview, loader files, `.cmd` and PowerShell Tesmio installers, and license notices. The packaging script stages the player README from `docs/PLAYER_INSTALLATION.md` as `README.md`, together with `CHANGELOG.md`, `KNOWN_ISSUES.md` and `COMPATIBILITY.md`. The updated documentation packaging was verified on Windows for the private release baseline. The repository README is not distributed as the player README. **Maintainer action:** `description.txt` contains the updated feature list, supported languages and installation instructions; the script intentionally preserves the existing `$ITEM_DESC` in `workshopconfig.ini`. Apply the updated description in the usual Workshop publishing workflow and check the visible Steam description before completing the update. Corresponding source remains in this public repository. The script does not create a ZIP or upload the item. Review the staged files before the maintainer authorizes any upload through the in-game Workshop UI. Preserve the existing Workshop item and original owner. For verification by a contributor, use an isolated copy of the expected directory layout and original configuration rather than the live Workshop folder.

The release builder reads native donor configuration from the game's `media_soviet` data (a copy of `buildings_types/muddy_construction.ini` can be used in an isolated verification workspace). It writes generated facility inputs under `build` and does not install the plugin or change TesmioLoader settings.

## Local Tesmio development launch

Build the developer UI with `scripts/Build-DeveloperUI.ps1`. With Steam running, close the game and the project-local TesmioLoader window. Run `launch-prototype.cmd`. It stages the developer plugin and facility assets, enables Earthworks in the isolated Tesmio configuration, then opens the project-local launcher. It does not start a game session or load a save. Errors pause the command window.

Use `launch-rml-fallback.cmd` to open the retained RML diagnostic path. `launch-diagnostics.cmd` remains a legacy alias for that fallback.

The three native language registration log messages are a known issue. No functional impairment was observed in the tested configuration; the internal parser cause remains unresolved. See [known issues](KNOWN_ISSUES.md).

A successful loader start does not prove that native hooks work. Use a disposable save and report the observed game and loader logs.
