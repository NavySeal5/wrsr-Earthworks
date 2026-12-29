# Change log

## 0.16.118-r8-5b-launcher-fallback

- [Vanilla UI Extender](https://steamcommunity.com/sharedfiles/filedetails/?id=3865934143) is now required. Support without it is temporary. Subscribe to the Workshop item and enable it in TesmioLoader.
- Open Projects, New Site and Blueprint Library from **Terrain tools**. Green lights show which windows are open.
- The separate Earthworks button stays at its saved position until Earthworks confirms all three Terrain tools buttons. Ctrl+comma remains available.
- Closing the Site editor or selecting another Site cancels height sampling. A later map click cannot change the previous Site.
- Escape closes the active Project or Site dialog and keeps the draft. Restoring a minimized draft keeps drawing paused.
- Updated the six Terrain tools icons and the installation instructions. The release script checks the icon set before it copies files to the Workshop item.

## 0.16.117-r8-5b-main-menu-notice

- The Vanilla UI Extender notice waits until the main menu is visible. It stays off the loading screen.

## 0.16.116-r8-5b-startup-notice

- If Vanilla UI Extender 1.21 or later is unavailable, the notice now appears when you start the game. It stays closed when you load a republic or return to the main menu.

## 0.16.115-r8-5b-short-notice

- The notice about Vanilla UI Extender now has one sentence in each language.

## 0.16.114-r8-5b-window-toggles

- Click a **Terrain tools** button to open its window. Click again to close it. If the window is minimized, a click restores it. With Vanilla UI Extender 1.26 or later, a green light shows which windows are open.
- Click **New Site** to close the draft and stop drawing. Click again to continue the draft. The editor **X** still discards the draft.

## 0.16.113-r8-5b-extender-notice

- If Vanilla UI Extender 1.21 or later is unavailable, Earthworks shows a notice when the first republic loads. It explains how to add the three **Terrain tools** buttons. You can still use the on-screen **Earthworks** button or **Ctrl+comma**. Close the notice with **OK**, **X** or **Escape**. It stays closed for the rest of the game session.

## 0.16.112-r8-5b-quick-access

- **Terrain tools** now has two more Earthworks buttons. The green plus opens **New Site** for the selected Project or continues your draft. The blue drawings open the **Blueprint Library**. These buttons require Vanilla UI Extender 1.21 or later.
- You can close **Projects** and continue to use the Site editor and the Blueprint Library. Close each window with its own X. If you close the Site editor, you discard its unsaved draft.

## 0.16.111-r8-5b-draw-chain

- The Site wireframe now stays below game windows, also when Vehicle Production Manager is installed.
- A click on a game window above the map does not go through to the map, also when Vehicle Production Manager is installed.

## 0.16.110-r8-5b-item-icon

- The icon of the **Terrain tools** button stays in the folder of the Workshop item. The mod puts no icon into the game folders. The button now needs Vanilla UI Extender 1.21 or later.
- The installer does not copy the icon.

## 0.16.109-r8-5b-terraintools

- New: an **Earthworks** button in the **Terrain tools** construction menu opens the Projects window. The button is optional. It needs the Vanilla UI Extender plugin. When this button is active, the on-screen **Earthworks** button is hidden. Without the extender, the on-screen button stays. **Ctrl+comma** did not change.

## 0.16.107-r8-5b-fix4

### Compatibility

- Fix: the Earthworks button did not show when the MoveNode plugin was also installed. Earthworks now chains its native hooks behind other TesmioLoader plugins that hook the same game functions. Before this fix, Earthworks disabled itself when it found such a hook.
- If a hook site has unknown bytes, Earthworks still disables planning and writes the hook name to the Tesmio log.

## 0.16.107-r8-5b-fix3

### Plan terrain with more precision

- Use the **Slope Editor** to set the slope between two points in degrees or percent. Edge labels show both units. Hover over an edge label to see its horizontal distance and height difference.
- Use the **Grading Editor** to preview a level or sloping surface. Set the slopes along and across the Site, then set the side slope for each edge. One edge can include both cut and fill.
- Use the **Dimensions Editor** to set the exact length, width and heading of a rectangular Site while keeping one corner fixed. Rotate a polygon around its centre or a selected corner. Hold Ctrl and scroll the mouse wheel to rotate a Site, copy or blueprint in 5° steps.
- Use the **Terrain Cross Section Editor** to compare existing and planned ground along the Site, across it or between two points you select. See where the plan cuts or fills terrain, and adjust a planning point from the profile.
- Use **Undo** and **Redo** to revise up to 32 planning edits per session.

### Copy and reuse plans

- Place a copy of a saved Site directly on the map in its current Project. You can also duplicate an entire Project. Each copy starts with zero work progress and no facility or machine assignments.
- Save, preview, import and export reusable Site and Project plans in the **Blueprint Library**. Place a blueprint on the map or enter exact coordinates and heading. Relative heights are selected by default and keep the height differences in the plan. Select absolute heights to keep the saved elevations.
- Open the Blueprint Library after updating. On first use, it copies older templates from known locations to `%LOCALAPPDATA%\EarthworksPlanning\Blueprints` and keeps the original files.

### Interface and languages

- Choose English, German or Russian in **Settings**. The game language controls the names and descriptions of the three Earthworks facilities. English is the default for the Earthworks interface and the fallback for facility text.
- The Site Editor uses less screen space and wraps controls in narrow windows. Settings remembers its window layout. Use the plus and minus buttons to adjust slopes, dimensions and blueprint rotation.
- Earthworks windows temporarily collapse while you place a blueprint or Site copy. The windows return to their previous layout when placement ends.

### Compatibility

- This update targets *Workers & Resources: Soviet Republic* 1.2.0.9 on Windows x64 with DirectX 11.1 and TesmioLoader 0.4.6. If you have an older local Earthworks DLL, check the loaded version and file path in the Tesmio log. See [compatibility notes](COMPATIBILITY.md).
- The game log can show three language registration messages when it loads the facilities. The German facility names appeared in game during the recorded checks. See [known issues](KNOWN_ISSUES.md).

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
