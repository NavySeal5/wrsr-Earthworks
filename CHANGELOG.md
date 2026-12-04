# Change log

## 0.16.107-r8-5b-fix3 - 03 December 2026

Changes since the 0.16.91-point-row-hover-background baseline, including the 04 December 2026 review improvements. The release version is subject to maintainer approval.

### Terrain planning

- Display signed edge slopes in degrees and percent together, with horizontal distance and height difference in the tooltip.
- Add precise Point Slope editing between selected From and To points in either unit, retaining the From height and using the actual horizontal distance.
- Add Undo and Redo for supported planning edits, including multi-point operations, with up to 32 history steps per session. A new edit clears the redo branch. History does not reverse machine-executed terrain work.
- Retain the original native terrain execution, facility and machine assignment, scheduling, productivity, overlap rules and Safe Angles settings.

### Slope Editor and Grading Editor

- Group Point Slope and Grading Editor in a shared Slope Editor, with independent Apply actions and contextual help.
- Plan a uniform grading plane using an anchor and heading, with independently adjustable longitudinal and transverse slopes in degrees or percent.
- Add individual side slopes per edge, a virtual crown and cut/fill transitions into existing terrain. Zero uses the standard transition. Support mixed cut and fill along the same edge, with slope direction determined by the local terrain. Retain the side-slope settings in saved plans and planning history.
- Preview the grading plane and slope controls before applying changes to planning targets. No additional strict interpolation mask or mandatory surveying is introduced; native grid and transition effects remain.

### Dimensions Editor

- Set precise length, width and heading for supported four-corner rectangular Sites, with a chosen fixed corner.
- Rotate valid polygons using absolute or relative rotation around the centre or a selected corner, without forcing a rectangular shape. Preserve target heights and supported grading data when transforming geometry.
- Support Ctrl+mouse wheel for rotation (5° per detent) for editable Sites, direct Site copies and Site/Project template map placement. Keep precise numeric rotation, Shift+drag for movement, Shift-click multi-selection and native camera controls.
- Add dimension and heading diagrams, numerical feedback and planning history for supported edits.

### Duplication and Blueprint Library

- Duplicate Sites or whole Projects with independent identifiers, reset work progress and no copied facility or machine assignments; retain the original plans.
- Duplicate a saved Site directly on the map in its current Project, using relative heights by default, without opening the library or creating a template file.
- Save reusable Site and Project blueprints in portable UTF-8 `.ewblueprint` files (JSON v1). Preview, search, filter, rename, duplicate, delete, import, export and refresh templates, and open the library folder.
- Place templates interactively on the map or using exact coordinates and heading; append Project templates to the current Project where offered.
- Support absolute heights or a common relative height reference that preserves internal height differences. Preview and confirm placement separately from actual terrain execution.
- Place template actions next to the list and the expandable preview below it. Distinguish target Project controls from height mode; default to relative heights when selecting a template. Clear stale file-success messages on selection changes.
- Distinguish direct map placement from coordinate-based placement confirmation. Adapt coordinate and reference-height inputs to available label width.
- Use a memory-backed library and explicit file operations, without periodic directory scans or a file watcher.

### Terrain Cross Section Editor

- Add longitudinal, transverse and custom A/B sections with horizontal positioning and on-demand sampling of existing terrain.
- Compare existing and planned terrain, including the target transition, cut/fill regions and the unblended control line; outside the planned area show existing terrain only.
- Add distance and height axes, hover values, Auto/1x/2x/3x visual scaling and responsive profile labels.
- Adjust Profile Point A and Profile Point B individually or together with Shift; edit a selected planning point using its profile handle. Preview, apply or discard edits with planning Undo/Redo support.

### Localization and interface

- Add English (default), German and Russian interface translations, with a persistent language selector in Settings. Localize help, messages, generated default names for new objects, editor labels, plots and units without renaming existing or user-named objects.
- Localize the names and descriptions of all three native Earthworks facilities according to the game client's language, with English fallback. The mod UI language remains independent of the client language.
- Retain the original facility models, capacities, Workshop item and building identities. Improve generated facility name recognition and preserve custom names, subject to the native reserved `Building ` prefix.
- Improve responsive window and facility table layouts, clipped-name tooltips, grouped controls, active-tab styling, information icons, warning alignment, glyph coverage and profile diagrams.
- Reduce the Site Editor default width from 580 to 500 UI units and its minimum width from 550 to 420. Preserve manual resizing and wrap controls when space is limited.
- Remove redundant internal success messages; retain actionable errors and meaningful file-operation results.
- Group Undo/Redo and arrange the Dimensions Editor, Slope Editor and Terrain Cross Section Editor in a consistent order. Retain persistent window layout settings and layout reset.
- Add minus and plus controls around precision inputs for slopes, dimensions and template rotation, retaining direct numeric entry and the existing Apply actions. Align the Grading Editor point labels with the Point Slope Editor.
- Use consistent help text and straight quotation marks across all three interface languages.
- Give Settings a minimum size, a bottom-left resize grip and persistent layout. Collapse open Earthworks window bodies while placing a Blueprint or direct Site copy on the map; restore the normal view when the map tool ends.

### Installation and user data

- Document the confirmed TesmioLoader 0.4.6 Workshop installation path: the loader finds `plugins/EarthworksPlanning.dll` in the subscribed item. Manual copying into the game's own plugins folder is no longer required. Avoid duplicate local installations.
- Store personal blueprints in `%LOCALAPPDATA%/EarthworksPlanning/Blueprints`, independently of the DLL location.
- Copy legacy templates once from known locations on first library use, preserve original files, skip identical files and suffix conflicting names. Record successful migration to avoid reimporting deliberately deleted templates.
- Reuse Open blueprint folder for the current location, even when the library is empty. The Fix3 storage change does not migrate or modify game saves.

### Build and packaging

- Integrate the nine native building language files and their three text registrations into the normal Workshop packaging route while preserving the original Workshop owner and item IDs.
- Retain production defaults with optional diagnostic UI and tracing disabled; normal planning and terrain work do not depend on diagnostic mode.
- Correct Windows compiler shadowing errors in the localization code.
- Target WRSR 1.2.0.9 (Windows x64, DirectX 11.1) with TesmioLoader 0.4.6 (API 4). See [Compatibility](COMPATIBILITY.md) for loader support.
- Known issue: three native `*_native_en.txt` registration-related log messages can appear despite the localized facility names being available. The internal parser cause remains unresolved; the working registration layout is retained. See [Known issues](KNOWN_ISSUES.md) and [Compatibility](COMPATIBILITY.md).

## 0.16.90-autosave-native-save-hook — 28 November 2026

- Save Earthworks companion data from the shared native save routine after it returns, covering autosave and other native save paths that the frame-polled save flag could miss.
- Keep the existing atomic companion write and terrain fingerprint check. The game's `saved_last` exit snapshot remains intentionally skipped.

## 0.16.87-delayed-facility-identity — 28 November 2026

- Wait three seconds after a loaded world becomes ready before resolving saved facility links or warning about unresolved assignments. Hold the Site scheduler until that first check finishes.


## 0.16.70-terrain-mismatch-choice — 28 November 2026

- Ask the player whether to load or discard saved Earthworks data when the terrain fingerprint differs.
- Pause restored active Sites for terrain review. Keep the saved Earthworks data while the player decides.

## 0.16.69-wrsr-1.2.0.9 — 28 November 2026

- Updated the native frame, world, facility, terrain, save, input, and UI bindings for WRSR 1.2.0.9.
- Targeted TesmioLoader v0.4.6 with Tesmio API 4. In-game review is pending.

## 0.16.64-release-candidate — 14 November 2026

- Moved Site centroid calculation into the core planning module.
- Kept detailed click-routing and table-wheel traces in Developer UI builds. The player build omits these diagnostic messages.
- Added a versioned package with source, license texts, compatibility notes, and known issues.

## 0.16.63-distance-based-facility-contribution

- Added optional distance-based facility contribution with editable Close, Medium, and Far thresholds.
- Set the candidate rate to 250 m³ per in-game day for each displayed vehicle Speed/Level point at 1×.
- Added the candidate release scope and player-run review checklist.

## Earlier development builds

Earlier builds added polygon Sites, per-point heights, Site editing, named Projects, facility assignment, terrain execution, persistence, and Small, Medium, and Large facilities. The [stage review log](docs/STAGE_REVIEWS.md) records their changes and acceptance status. It also lists checks that remain unverified.
