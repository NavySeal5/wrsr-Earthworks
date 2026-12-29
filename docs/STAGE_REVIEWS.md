**Stage progress and in-game review log**

Updated 28 November 2026. A stage is accepted when the user confirms the demonstrated result.

The current candidate is `0.16.70-terrain-mismatch-choice`. The next action is the [user-run terrain mismatch review](TERRAIN_MISMATCH_TESTING.md).

On 6 November the user asked to remove the two ribbed door faces at the terminal ends of the Large facility's garage wings. Removed both end-face assemblies (wall, safety strip, door surround, panel, and ribs), leaving the garage ends open while keeping the side walls and canopy structure. Regenerated the Blender scene, OBJ/MTL, and preview. The user must import the updated OBJ in ModelViewer, save a fresh NMF, stage the building, then review both open ends in game; this change is not yet accepted.

The user then reported missing ground markings on Large's ordinary parking positions and asked for a comparison with Small and Medium. Their native `$VEHICLE_PARKING` segments span 10 m; Large's were only 3 m. Updated the Large segment endpoints symmetrically around each existing center to span 10 m, keeping the same position and inward-facing vector. Restaged as a metadata-only change; the user must confirm the bay lines appear in a fresh placement. This is based on comparison and remains unverified in-game.

The user clarified that Large should cost about 30% more than Medium in total displayed materials, rather than use raw coefficients 30% higher. Since costs scale with assigned construction geometry, measured the generated surface areas by phase and adjusted the Large coefficients to target the 1.30 total ratio: asphalt 0.336, brick 0.147, wood 0.063, and roof material 0.289. Restaged the building config. These are estimates from mesh-area ratios; user confirmation of the fresh build-menu quantities is pending.

On 6 November the user revised the facility construction costs (D95). Small material coefficients are now 75% of the vanilla construction-office comparison values, and Medium coefficients are 120% of the reduced Small values. Construction work coefficients are unchanged. The generated config quantities are recorded in [Stage 12 construction cost notes](STAGE12_CONSTRUCTION_COSTS.md). This is staged for a fresh build-menu preview; the user must confirm the displayed totals in game.

The user approved a third, Large facility variant using visual proposal C. Its original D96–D97 decisions included 20 independently accessible single-depth parking stalls, two loading/unloading stations, one road connector centered at the U opening, no tandem/blocking parking, and material coefficients 30% above Medium. The intended split is 16 covered stalls (eight per wing) and four open-air stalls at the U opening (D99). An axis-sign error in the config caused some stalls to land on the main building; D100 corrects the Blender-to-game longitudinal conversion, and the user confirms those positions are now correct. D101 relocates the two loading stations and reverses the road connector direction while retaining its snap point; this config revision awaits fresh-placement review. Existing vehicle-only Road Depot behavior and the excavator/bulldozer filter carry over.

**Current position**

On 8 November the Site-point drag now builds a temporary geometry preview as the cursor moves after the existing selection debounce. The overlay handle/editor view and the native-underlay terrain wireframe use this transient plan; mouse release still sends the normal runtime move command, which validates and resamples the Site. The transient preview remaps its stored ground samples to the updated bounds to avoid stretching the old grid during a drag. Follow-up fix `0.16.14-site-point-live-preview-fix` tracks whether the mouse button is still held separately from a pending post-release preview, preventing later map clicks from issuing another point move.

The next UI-input change, `0.16.15-native-ui-draw-occlusion`, prevents armed Site map tools from claiming clicks over native game UI. The game interface pass records panel sprite rectangles; the window input hook excludes those regions from point handles, edge insertion, map picking, and drag updates. `LeftTaken` no longer blanket-blocks clicks merely because a map-pick mode is armed. A HUD-margin fallback is used if native panel capture cannot be installed. The x64 DLL build succeeded; no game or test executables were launched. Follow the native UI click protection checks in [STAGE13_TESTING.md](STAGE13_TESTING.md), especially verify the startup log reports `native UI click occlusion installed`. Stage 13 remains unaccepted pending user review.

The follow-up `0.16.16-site-grid-snap` adds an optional **Lock to Grid** checkbox to the New Site editor. It snaps Free draw vertices and the live Square/Rectangle cursor to the live native terrain grid origin and per-axis spacing, with the checkbox off by default and locked after the first point. Point heights are sampled at the resulting snapped X/Z coordinate. The x64 DLL build and RML staging succeeded; SHA-256: `CCA10886412B3E337D191EF68E3EAFFAF7C022C0B157955FBE686AD46E8B4639`. No game or in-game checks have been run. User review steps are in [STAGE13_TESTING.md](STAGE13_TESTING.md).

Follow-up `0.16.17-site-grid-snap-preview` aligns the game-native underlay preview with the same nearest-grid-vertex snapping used by map clicks. This specifically fixes Square/Rectangle live outlines and the Free draw endpoint appearing at the raw cursor while saved points landed on the snapped location. The checkbox and runtime message now explicitly say clicks can be anywhere and choose the nearest terrain grid vertex. The x64 DLL build and RML staging succeeded; SHA-256: `6A4568969B97BCB70482EB4DFBC907AB46E41DA12845BE7DF2066E3F66CCCEF2`. No in-game checks have been run. Stage 13 remains unaccepted until the user confirms the result; see the updated optional snapping checklist in [STAGE13_TESTING.md](STAGE13_TESTING.md).


Follow-up `0.16.18-nearest-site-point-hit` makes Site vertices easier to select: each projected handle has a 20-pixel screen-space hit radius, and overlapping handle targets choose the closest vertex to the click. This affects vertex selection/drag initiation; it leaves terrain-grid snapping and the 250 ms drag debounce intact. The x64 DLL build and RML staging succeeded; SHA-256: `49338F6DFF549A5A498D572A16736F585748E5BBA0206DA0191EB020A0EED484`. No in-game checks have been run. Stage 13 remains unaccepted until the user confirms the result.

Follow-up `0.16.19-free-draw-click-priority` fixes a click-routing conflict introduced by the 20-pixel handle hit area. During active new-Site drawing, draft point handles no longer intercept map clicks; the click reaches the draw action and adds the point at the displayed endpoint, including grid snapping. Clicking near the first vertex continues to use the existing close rule. The x64 DLL build and RML staging succeeded; SHA-256: `F4A0DDF3419B4CE9526F2A0338E24173403019C44DFDB26B4579E0F08FE471E7`. `git diff --check` passed. The game was not launched. User verification is listed in [STAGE13_TESTING.md](STAGE13_TESTING.md); Stage 13 remains unaccepted pending the user's review.

Follow-up `0.16.20-double-click-map-pick` addresses another Win32 input case found during continued click-path analysis. Windows emits `WM_LBUTTONDBLCLK` for the second click in a fast pair; the overlay already classified it as a mouse event but only dispatched `Action::Pick` on `WM_LBUTTONDOWN`. It now dispatches map picking for both messages, while leaving edge insertion limited to the initial down event. The x64 DLL build and RML staging succeeded; SHA-256: `CB42415C4AC8D8AF1441A3B4DC39C169F6988F8263686C499102603C5D0E1349`. `git diff --check` passed. The game was not launched; see the focused click-rate check in [STAGE13_TESTING.md](STAGE13_TESTING.md). Stage 13 remains unaccepted pending user review.

**Site draw-click route diagnostics — 8 November 2026**
- The user reported that the previous click-routing build did not change point placement. Added one log entry for each left click/double-click while drawing a new Site, recording native-UI occlusion, Earthworks-panel overlap, world hit, armed map-pick capture, ownership, foreground focus, cursor validity, and current point count. Added a second log entry when the runtime receives `Action::Pick`, recording cursor coordinates, grid-snap state, terrain-grid validity, and point count.
- Build and RML staging succeeded as `0.16.21-draw-click-route-diagnostics`; DLL SHA-256: `F81ECBA75DBD61B58B833FD83E1693149CB001507534479D5B9FE3EBFCB1261B`. `git diff --check` passed. No game launch or in-game test was performed. The next user check is documented in [STAGE13_TESTING.md](STAGE13_TESTING.md): attempt three ordinary Free draw clicks, including a previously failing location, then share matching `earthworks draw-click route` and `earthworks draw-click processed` entries from the RML runtime log. Stage 13 remains pending until that evidence identifies the failing branch and the behavior is rechecked.

On 6 November the facility assignment control was rebuilt as a table in the existing Facilities section. The runtime now scans recognized Small, Medium, and Large facility assets across the current republic (up to 128 listed; overflow is reported), instead of requiring a nearby map click. The default table includes unassigned facilities and those assigned to the selected Project. **Show all facilities** reveals facilities owned by other Projects in disabled rows; current-Project facilities can be removed from their rows. Available machine counts are shown for facilities assigned to the selected Project; unassigned rows show no count until assigned. Build 0.14.12-facility-assignment-table is staged for the user-run check; location, default filtering, disabled ownership rows, and assignment/removal remain in-game acceptance items.

The Large facility is included in the isolated RML development preset: `Stage-Diagnostics.ps1` stages Small, Medium, and Large and marks development items `9100000012`–`9100000014` enabled. Runtime identity recognition already covers all three exact descriptors. This wires Large into the local mod test experience; it is not public publishing or Stage 12 acceptance. The user-run checklist is [STAGE12_LARGE_TESTING.md](STAGE12_LARGE_TESTING.md).

The user reported that Large still could not be assigned to an Earthworks Project. Updated facility identity detection to match the unique generated object name as the final asset-path component, whether or not the game includes the Workshop id prefix. The Projects tab now reports when a map click finds no recognized Earthworks facility. This build needs user review through the focused assignment step in [STAGE12_LARGE_TESTING.md](STAGE12_LARGE_TESTING.md); no in-game test was run.

The first planning prototype, Stage 3 controlled terrain experiment, Stage 4a comparison, Stage 4b dedicated-facility checklist, Stage 4d vehicle allowlist, Stage 6 persistence and Stage 7 facility assignment are accepted by the user. Stage 4a fuel remains unmeasured. Stage 4c deferred the rail-office alternative; the regular construction-office prototype remains the previous test type. The dedicated facility blocks ordinary jobs on the verified direct assignment route. On 5 November the user changed the facility to vehicle-only work and selected the native `$TYPE_ROADDEPO` panel. Worker gating is removed under D90; see the Stage 12.2 entry below. Machine rate and native vehicle reservation remain provisional. See [Stage 4 remaining feasibility research](STAGE4_RESEARCH.md).

**Stage 13/14 sequence revision — 7 November 2026**

- The user moved the former balancing/candidate package from Stage 13 to Stage 14.
- New Stage 13 reworks Site geometry and editing: footprints can have more than four points; each point can have an independent target height for slopes/ramps; and existing Sites can be edited later by adding/removing points and changing parameters.
- The user selected click-to-add vertices plus Finish shape, select/drag vertices, add on edges, numeric or sampled point heights, and planar-triangle interpolation. Editing active work auto-pauses and any edit requires terrain review before resuming. Limit: 32 points, 5 m minimum spacing (D106).
- Implementation is in progress. The user performs the in-game checks; no game interaction or gameplay test has been performed by the agent.

**Earthworks facility Early Start availability — 8 November 2026**

- The user asked to remove research requirements and pointed out that Early Start would still make the facilities wait until 1958.
- Read-only comparison found the indirect date gate: all three generated facility definitions declared `$STYLE_FLAG modern_industry`, and `media_soviet/research/research.ini` unlocks that style under `modern_industry` research with `$YEAR 1958`.
- Removed the style flag from the Small, Medium, and Large generation scripts. `$TYPE_ROADDEPO`, construction recipes/material quantities, and the vehicle filter are unchanged. Updated staging validation to reject both explicit research/unlock directives and this 1958 style gate.
- Restaged all three Workshop items and confirmed their generated `building.ini` and `workshopconfig.ini` files contain neither explicit research/unlock directives nor the `modern_industry` flag. `git diff --check` passed. The game was not launched; the user should confirm the three facilities appear in an Early Start building menu before Stage 12 availability is accepted.

On 6 November the user expanded facility capacity to four vehicle slots, two parallel positions per garage bay (D93). The building staging script now generates four parking entries and four matching routes. The config is staged, but in-game slot display and vehicle clearance/pathing still need user confirmation.

On 6 November the user authorized a separate Medium variant: four canopy bays/eight vehicle slots, one loading/unloading station in front of the office, and the road connection at the far-right end pointing outward to the right. The user selected proposal A and approved scaling construction resource quantities with added bays. The Blender source, OBJ/MTL, baked materials, preview, separate Workshop item and descriptor recognition are prepared. The user completed the ModelViewer conversion; the resulting 1,094,780-byte NMF was copied to the project and staged. Its source/staged SHA-256 hashes match. User-run in-game review remains pending; no game was launched.

The user then reported that the Medium asphalt surface extends too far beside the garage. The previous asphalt bound reached local X=51.5, about 6.7 m beyond the canopy end at X=44.8. Reduced the edge to X=45.5 and moved the right-facing road connector anchor to the same X, preserving its outward direction. The 10 m maneuvering apron and all other surface/material areas remain unchanged. The revised config is staged; the user should check a newly placed Medium in game.

The user reported that the road snap point faces the wrong way and explicitly asked to preserve its location. Kept its first/anchor point at `(45.5, 15)` and reversed only the second point from `(55.5, 15)` to `(35.5, 15)`. This keeps the snap location fixed while reversing the road connector vector. Restaged the Medium config; verify on a newly placed facility.

Latest workflow correction: the user said "Dont do the tests yourself, just provide me with test instructions". The user has now explicitly authorized agent computer use for this Stage 8 readiness check only; other in-game checks remain user-run unless authorized. Stage 3's existing agent observations remain historical evidence. Version 0.4.0-worker-probe is compiled; the launch script stages it after the game and project-local RML are closed. The Stage 4 in-game checklist is in STAGE4_TESTING.md. No in-game check of 0.4.0 has been performed by the agent.

Stage 8's first autonomous project runner is accepted on build 0.9.1-bounds-review. The user reported “everything seems to work” after the latest review correction and authorized continuing. This is user acceptance of the current prototype, not a claim that every listed Stage 8 edge case was individually exercised. Follow-up balance, native vehicle reservation/fuel/materials and broader external-terrain-change hooks remain future work. Stage 9's concurrent scheduling checks have now been completed; the user confirmed save/reload worked. The user says the current player-facing UI is functional enough to accept; Stage 10a presentation is folded into the Stage 11 UI. The former Stage 10b named-Project/Site workflow is Stage 11, the purpose-built facility is Stage 12, flexible Site geometry/editing is Stage 13, and balancing is Stage 14.

**Stage 4e user observation — native terrain productivity**

- User reports one YAG DA-0.25 excavator present during 10 seconds of native terrain raising with the default brush. One sampled point changed from 11.66 m to about 16.35 m (about +4.69 m).
- User could not isolate 10 workers; the operation appeared to draw workers from across the city. The measurement is not attributable to a known worker count and does not establish area/volume throughput or autonomous Earthworks productivity.
- Worker-only calibration remains open. A proposed isolated low-population comparison is appended to [the Stage 4e instructions](STAGE4E_PRODUCTIVITY_TESTING.md).

**Stage 12.1 first model and placeable item — 4 November 2026**

- The approved two-bay/single-frontage concept now has a native ModelViewer mesh, a native material with authored submaterial colors, and a 512 px Workshop preview image. Blender source and OBJ exports remain editable in the repository.
- The staging script replaces the temporary large construction-office model and 16 inherited parking points with the custom model, two native parking entries and a provisional straight frontage connector. The item remains a construction-office type with inherited support/bounds files and a temporary five-worker setting. Dynamic worker capacity is not implemented yet.
- The user opened ModelViewer for this work. The model and native material loaded there; visual appearance, scale, placement, road snapping, vehicle routing, save/reload and demolition have not been checked in game. 12.1 is pending the user-run [test instructions](STAGE12_1_TESTING.md).

**Stage 12.1 model acceptance — 5 November 2026**

- The user accepted the current Earthworks building model after the geometry, textures, entrance/road layout, and native ground-area treatment iterations. This accepts the visual/model design; it does not claim the latest apron-area addition or rear-shifted parking anchors have been checked in game.
- Stage 12.2, the purpose-built building UI, is next. Stage 12.3 remains the integration between the facility UI and Earthworks Projects/Sites.

**Stage 12.2 vehicle-only Road Depot prototype — 5 November 2026**

- The user revised the facility operation: remove the worker requirement, with vehicles alone providing Earthworks capacity/output, and use `$TYPE_ROADDEPO` as the native building UI type.
- Updated the generated building configuration to explicitly declare `$TYPE_ROADDEPO`, exactly two parking bays and matching vehicle stations. The visible mesh tank remains decorative.
- Removed worker checks from project start/scheduler requirements. Each eligible parked machine now contributes one provisional machine-rate unit; no eligible parked vehicle leaves Sites waiting for a machine.
- Initially built as `0.14.0-stage12-road-depot-vehicle-only`; the game was not launched or tested by the agent. Fuel storage was removed after the panel review as recorded below. Follow [Stage 12.2 test instructions](STAGE12_1_TESTING.md#stage-122-road-depot-panel-and-vehicle-only-work).

**Stage 12.2 Road Depot fuel UI result — 5 November 2026**

- User's in-game screenshot shows the native Road Depot panel with its two vehicle slots and no fuel indicator. This is direct evidence that `$STORAGE_FUEL RESOURCE_TRANSPORT_OIL 30` does not expose fuel in the `$TYPE_ROADDEPO` panel. The setting was present in the staged config; the game ignored it for this UI.
- Native config comparison finds no `$STORAGE_FUEL` in the installed `road_depo.ini` or `road_depo_big.ini`, while fuel-bearing workplace types such as construction offices and distribution offices declare it. Official game documentation says road depots buy/sell and park vehicles, while workplace fuel is available to vehicles assigned to supported workplaces; it separately documents construction-office fuel storage ([Depot](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Depot), [Energy management](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Energy_management), [Construction office](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Construction_office)).
- On the user's instruction, omit the `$STORAGE_FUEL` declaration for now. Fuel storage, consumption and refuelling are deferred; the visible tank remains decorative. The native `$TYPE_ROADDEPO` choice is retained, with exactly two vehicle slots. No in-game retest was performed after this configuration change.

**Stage 12.2 vehicle filter narrowed — 5 November 2026**

- User revised the facility allowlist to excavators and bulldozers only. Dumpers, buses and all other vehicle types must be rejected (D92).
- The vehicle-slot filter now permits only readable native vehicle types categorized as road vehicles and whose internal names identify an excavator or bulldozer. The existing groundworks-machine classifier already uses these two classes, so the purchase/slot filter and executor eligibility now match.
- Build `0.14.2-stage12-excavators-bulldozers-only` was staged for user-run checks. The game was not launched or tested by the agent.

**Stage 12.2 vehicle restriction confirmed; Stage 12.3 integration started — 5 November 2026**

- User confirmed the excavator/bulldozer restriction itself works. The native Road Depot purchase dialog continues to show its full vehicle-category list; unsupported vehicle purchases are nevertheless blocked by the facility filter.
- Began Stage 12.3 by adding a live eligible parked-machine count to each assigned-facility row. The count appears only if the facility identity, parked list, vehicle list and all linked vehicle readings are valid. Otherwise the row says the facility is unavailable because it was removed or its readings are incomplete; it does not display a false zero.
- Worker counts are omitted from this panel because D90 removed worker staffing from Earthworks operations. Facility ownership and scheduler behavior are pre-existing and unchanged.
- Build `0.14.3-stage12-project-machine-status` is prepared for user-run review after compilation. No gameplay test was run by the agent.

**Stage 12.2 native category-picker investigation — 5 November 2026**

- Static tracing confirmed that the existing vehicle-slot hook only enforces the allowlist at vehicle selection/purchase; it does not build the native **Filter by type** popup. The installed building configuration also has no per-building vehicle-category list directive.

- Traced the native vehicle-purchase window callback at EXE+0x80CC60 and its dispatch path. Build `0.14.4` added a prologue-checked, read-only hook. The user log confirmed the plugin loaded, the hook ran for 15 seconds with the category popup open, and the game exited normally. The sampled purchase-window and child-window fields remained constant and their reported vehicle-list sizing was zero, so they did not expose the popup state.
- Build `0.14.5` sampled the callback's shared UI object as well; the user log showed its first-level fields remained zero while the popup was open. Build `0.14.6-stage12-category-ui-state-probe` compared 4 KB of that shared object and found mostly volatile frame/position fields, plus a flag at `ui+0xFC0` that toggled twice during the interaction. Build `0.14.7-stage12-purchase-window-probe` confirmed the flag changes aligned with popup opening and closing; purchase-window/child fields mostly held timers and animation data. Build `0.14.8-stage12-popup-tree-probe` compares shared-context pointers at those transitions to locate the popup controls. User-run steps are in [Stage 12.2 testing](STAGE12_1_TESTING.md#category-picker-diagnostic-builds); no in-game test was run by the agent.

**Stage 12.2 shared-context popup probe result and follow-up — 5 November 2026**

- User ran `0.14.8-stage12-popup-tree-probe` and provided the latest runtime log. It records the purchase window and child stable while `ui+0xFC0` toggles `0x101000000` ↔ `0x101000100` during the category-popup interaction. On the first opening transition, only four aligned shared-context fields differed (`+0x000`, `+0x570`, `+0xFC0`, `+0xFC8`); repeated toggles changed only `+0xFC0`. No category-control or popup-node pointer was exposed. The game exited normally. This confirms popup visibility is associated with that flag but does not identify how the menu entries are created.
- Added build `0.14.9-stage12-popup-window-delta-probe`. At each visibility-flag transition it compares pointer-like and small enum/flag fields across the purchase-window object and its child, as well as the shared context. This remains read-only; category display behavior is unchanged.
- Build completed successfully; `git diff --check` passed. DLL SHA-256: `169042747AD3AFBB2E3D5C28F0F2EB983F7150CF7776552515B11B4404E48D06`. Staged locally for the user's next run. The category-picker display issue remains open; the actual purchase restriction is confirmed working.

**Stage 12.1 vanilla-surface texture and grade revision — 4 November 2026**

- Reworked the dispatch wall, office roof, canopy roof and parking apron toward the vanilla firestation/garage surface appearance. Their OBJ UVs target selected regions in the installed firestation and garage DDS atlases; the parking apron is now a thin surface at grade instead of the raised slab. Other surfaces retain the established muted local BC1 textures.
- Converted the revised OBJ to NMF in ModelViewer. ModelViewer's save dialog rejected repository destinations outside `media_soviet`, so the NMF was saved under the local WIP item and copied into `assets/building/native/`. The saved file hash matches the repository copy. The Earthworks building stager completed successfully and refreshed the marked WIP item.
- No in-game test was run. Atlas UV alignment, texture appearance, flush ground contact, road/path behavior and the other Stage 12.1 checks remain pending the user-run review.

**Stage 12.1 material-path correction — 4 November 2026**

- The user reported a black model with atlas-like texture fragments in game. The installed game log showed ten failed reads of `media_soviet/buildings/blankdiffuse.dds`; the native blank diffuse file is at the media root. Corrected the MTL to reference root-level `blankdiffuse.dds` and restaged the Workshop item. No game was launched. The fix awaits a fresh in-game check.
- The user's follow-up screenshot showed the artifacts gone but the model reading as nearly uniform brown. Reordered native `$SUBMATERIAL` blocks to match OBJ/NMF order, added the native `$END` terminator, and increased contrast between roof/steel, light office/concrete, blue glass, olive tank, pale markings and safety red. Updated the Blender source palette and restaged. This iteration has not been checked in game.

**Stage 12.1 color response revision — 4 November 2026**
- The next user screenshot showed the whole model reading as gray. Kept the authored per-part diffuse palette and matched each ambient color to it, while reducing neutral specular brightness that could wash out the saturated colors under game lighting. Restaged for another user-run visual check; cause and result remain unconfirmed until checked in game.

**Stage 12.1 material-binding diagnostic — 4 November 2026**
- The user's next screenshot still looked effectively monochrome. File inspection confirmed the current MTL is copied byte-for-byte into the live Workshop item, but that alone does not prove the game binds its submaterials. Prepared an exaggerated temporary color palette for a decisive visual check. If the placed building remains gray, investigate NMF material-slot mapping and ModelViewer export/renderconfig association before further color tuning. No gameplay test was run.
- The user reported the high-contrast palette still rendered the same. Updated the staged renderconfig to reference `material.mtl` beside `model.nmf`, and the staging script now copies the MTL there as well as at item root. This removes ambiguity in relative material-file resolution; it does not yet prove that the game binds per-submaterial entries.

**Stage 12.1 renderconfig material-path correction — 4 November 2026**

- The user confirmed the placed model remained grayscale after a fresh game launch. Read-only inspection showed the game log had no Earthworks asset-load diagnostics, while ModelViewer displayed the expected distinct palette from the same staged NMF/MTL pair.
- Compared the Workshop layout with local modding reference documentation and working Workshop item structure: shared `material.mtl` belongs at the Workshop item root, and the object's `renderconfig.ini` points to it as `MATERIAL ../material.mtl`. The current Earthworks staging script instead pointed at a duplicate beside the NMF. Changed the source staging script to the canonical parent-relative reference and stopped copying the duplicate. This is a targeted path-resolution fix, not yet staged or verified in game because the game is open.
- After the user closes the game, rerun `scripts/Stage-EarthworksBuilding.ps1`; then the user should launch a fresh game and place a new facility. Verify that the finished building shows distinct roof, office, tank and trim colors. If it remains grayscale, capture the game log after that run and continue investigating NMF material-slot binding.

**Stage 12.1 explicit-texture diagnostic — 4 November 2026**
- User reports that a fresh in-game facility remains gray after the parent-relative MTL change. The available game log is from the corresponding 20:10 session and contains no Earthworks model/material path or failed-texture entries; it does not prove which material binding the finished building uses. RML confirms the correct test profile loaded and the world reached 1970.
- Added a temporary material probe with a uniquely named renderconfig material and one valid 4×4 BC1/DXT1 Workshop-local diffuse texture per NMF submaterial. The exaggerated palette makes a completed model's material binding distinguishable from color-constant handling; construction overlays are not diagnostic. No game test was run by the agent.
- User confirmed the finished in-game model displayed distinct colors with the diagnostic palette. This verifies that the game applies the custom renderconfig material and binds the NMF submaterials to Workshop-local compressed textures; the cause of the earlier grayscale-only material remains unproven.
- Replaced the diagnostic palette with a muted industrial palette aligned with the facility preview: pale plaster, galvanized gray roof, dark steel, blue-gray glazing, neutral tank and restrained red safety details. The same explicit texture-binding route remains in place. Updated the Blender source palette, native ModelViewer MTL and user test instructions. This follow-up is staged locally for a fresh placement; user review of final appearance is pending.

**Stage 12.1 ModelViewer comparison and local-material fallback — 4 November 2026**

- The user loaded the exact staged `model.nmf` and item-root `material.mtl` in ModelViewer. The screenshot shows the palette correctly with Object type set to both Vehicle and Building, confirming that the NMF contains the expected material names and that this ModelViewer setting does not explain the in-game grayscale appearance.
- Installed Workshop building items commonly place the MTL beside `renderconfig.ini` and `model.nmf` and reference it as `MATERIAL material.mtl`. The current staged item has a nested object folder; the previous iteration referenced the parent MTL. Updated the staging script to keep a root MTL copy for the preview and also place a copy beside the model, with the renderconfig using the local file. This is a targeted compatibility check, not yet verified in game.
- Once ModelViewer and the game/RML are closed, run `launch-prototype.cmd` to stage the local-material variant, then place a new facility in-game and inspect it after construction finishes. Stage 12.1 remains pending user review.

**Stage 12.1 construction-node rendering diagnostic — 4 November 2026**

- The user reports that the gray instance was placed immediately before the screenshot; this is a fresh instance using the local-material layout. The material-path change therefore did not resolve the in-game appearance.
- The user noted the prototype has no construction stages or resource requirements. The current generated `building.ini` indeed contains no `$COST_WORK` or `$COST_WORK_BUILDING_NODE` entries. The official [Modelling guide](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Modelling) says mesh node names are needed to define construction phases and properly render the model. This makes unassigned NMF mesh nodes a plausible cause, though it is not proven.
- Added a single zero-work, no-resource Groundworks phase assigning all ten NMF mesh nodes. This keeps construction costs undecided and is intended only to check whether explicit node assignment lets the placed building use its authored materials. No game test or staging was performed; the user should close ModelViewer, game and project-local RML, then run `launch-prototype.cmd` before the next in-game check.
- User observed the newly placed instance remained a yellow blueprint and suggested that a zero cost was the issue. Updated the diagnostic Groundworks phase to 1.0 work and one unit each of `ground_asphalt`, `wall_brick`, `wall_wood`, and `roof_woodsteel`, following the native construction-office material families. All ten NMF nodes remain assigned. These are temporary test values; final balancing is not decided. The build has not been staged or tested in-game.
- User reports the staged building remains at 0% while construction is marked running. Comparing the stage with `construction_office3.ini` and one-phase native building scripts found that Groundworks also declares `$COST_WORK_VEHICLE_STATION_ACCORDING_NODE`; the Earthworks phase had none. Added a work station attached to `mesh_foundation_concrete`, following the native pattern. This may be why an assigned crew had no valid work point, but the cause is not proven until the user checks the revised item in-game. Materials remain one unit each as requested.
- The user then reported the build-menu costs still showed 0; the screenshot confirms zero workdays and zero of each displayed material. The generated `building.ini` had placed `$RESOURCE_SOURCE_*` before the `$COST_WORK` phase, unlike native `construction_office.ini`, where construction phases precede resource-source declarations. Split these entries in the staging script and now emit the cost phase first, then resource sources and facility slot counts. This is a likely parser-order fix. It has not been staged or checked in-game.
- The user asked to increase the diagnostic values to 100. The generated and staged `building.ini` files matched and both contained work and all four materials at `100.0`; the latest project-local RML launch was later than the staged file. The user still observed zero costs. Native game configs use decimal values such as `0.0`, `1.0`, and `1.5`.
- Reworked the diagnostic from one generic phase to the native construction-office sequence: Groundworks, Brick Laying and Rooftop Building. All ten custom NMF nodes are distributed across those phases, with 100.0 work per phase and the same 100-unit material costs. This is a configuration diagnostic only; no game test was run.
- The user confirmed zero appears in the construction build-menu preview, and the placed blueprint has no requirements. The RML log's `Development inventory: local=1 enabled=0` only reports the optional DLL payload checkbox; it does not diagnose local Workshop building loading.
- The actual custom object folder was being staged with `building.bbox` and `building.fire` copied from unrelated `construction_office3` geometry. A community modding report describes precisely this symptom: construction node costs stay at zero when the bbox does not match the custom NMF; the game generates replacement geometry on startup, which requires a full game restart before it is recognized ([Steam discussion](https://steamcommunity.com/workshop/discussions/18446744073709551615/572641938359086918/?appid=784150)). Removed the donor bbox/fire from the staging output. The staging script now preserves game-generated bbox/fire files while the NMF hash is unchanged, and deletes them if the model changes. Next user check requires two full launches: first to generate those files, second to inspect fresh construction costs.
- User confirmed the bounds regeneration fixed the zero-cost issue and that construction now proceeds, but the 100.0 diagnostic coefficients made costs extremely large. User approved using the installed native construction-office recipe as the initial cost baseline: Groundworks work 0.0 with ground_asphalt 1.5; Brick Laying work 1.0 with wall_brick 0.7 and wall_wood 0.3; Rooftop Building work 1.0 with roof_woodsteel 0.8. These are starting coefficients, subject to later in-game balance feedback. The coefficient-to-total calculation is performed by the game over construction nodes; see [Stage 12 construction cost notes](STAGE12_CONSTRUCTION_COSTS.md).
- User reports the roof and other authored colors are visible while the facility is under construction but the completed building is gray. Static review changed the nested renderconfig's material reference to the parent-level `material.mtl` path (`MATERIAL ../material.mtl`) used by the project building-mod guide, and removed the duplicate MTL beside `model.nmf` to avoid ambiguity. This is a user-run fresh-placement check; no game test was performed.

| Stage | Status | Technical evidence | In-game/user acceptance |
|---|---|---|---|
| Preparation | Complete | Toolchain installed, DLL built/loaded outside game, RML discovery inspected | Preparation is not an in-game stage acceptance |
| 1 — RML in-game diagnostic | Accepted | Original diagnostic evidence below; subsequent prototype launch/world/reload checklist passed | Covered by user's accepted prototype review |
| 2 — Read-only diagnostics | In progress | Frame snapshots, lifecycle gating, cursor/camera projection and terrain sampling implemented for the accepted preview; broader save-lifecycle/time-speed investigation remains | Preview subset accepted; full Stage 2 checklist not claimed complete |
| 3 — Controlled terrain edit | Accepted | Bounded native raise/lower, readbacks and historical saved-file comparisons; 0.3.1 diagnostic UI fixes | User reports raise/lower works, both deltas zero and normal native road/building placement |
| 4 — Workforce/machinery feasibility | In progress | 0.5.2 vehicle allowlist accepted; D31 direction and D32 provisional relative rate selected | User: "working great now" after the 0.5.2 correction. The initial formula is documented; the unisolated native sample still does not validate it. Multi-machine allocation, availability/reservation and fuel remain open |
| 5 — Planning preview | Accepted | 0.2.0-prototype; build/staged/reported DLL hashes match; RML active, 16 tracked hooks, zero hook failures | User: "All checks passed" |
| 6 — Durable plans | Accepted | Versioned companion-state encoding, atomic file replacement, native save-trigger observation and saved-heightmap SHA-256 matching implemented | User accepted after confirming ordinary save/reload preserves the draft and queued project. Queued grey-wireframe visibility, stale-state protection, Save As, autosave, and corrupt/mismatched companion warning behavior were not reported as tested and are deferred. See [STAGE6_TESTING.md](STAGE6_TESTING.md) |
| 7 — Office/assignments | Accepted | Build 0.7.3-facility-identity; companion save preserves assignment by building ID and descriptor | User confirmed separate Save As/reload retained project 1's assignment to facility ID 14 and automatic recognition of `9100000012/EarthworksDevelopmentFacility`; screenshot dry-run showed 0 occupants/candidates and no terrain work |
| 8 — One autonomous project | Accepted | Build 0.9.1 adds a bounded native terrain runner, simulation-time pacing, persisted progress, start/pause/resume/review/cancel controls, and overlap-only pausing for vanilla Raise/Lower brush calls. D39–D45 set prototype rules | User: “everything seems to work”; accepted and authorized progression. Earlier probe confirmed the native terrain call target. This acceptance does not claim unreported edge cases or later balance/integration work |
| 9 — Multiple projects/operations | Accepted, with facility-slot correction carried to Stage 12 | Build 0.10.0-stage9-multiproject adds project selection, priority reordering, per-facility concurrent allocation, persistent Waiting status, paused-project reassignment and confirmation-time overlap rejection. The test item inherits 16 vehicle parking points from its native template, although D49 called for two | Concurrent project allocation, paused-project skip behavior and scheduler progression were observed in the test world. User confirmed save/reload worked. Scheduler behavior is accepted; the facility's maximum native slot capacity was not tested as two |
| 10a — Player-facing UI presentation | Accepted as part of Stage 11 | The old Plan/Projects layout was replaced by the named-Project/Site workflow. Visual styling, native icon treatment, explicitly requested icon tooltips, cursor behavior and input capture are part of the accepted current UI. |
| 11 — Named Projects and in-context Site editing | Accepted by user as functionally complete | Build 0.13.13-stage11-row-actions-stay-in-list plus follow-up commits includes the Project/Site workflow, fixed-screen Site editor, inline validation, compact panel, one-line Site rows, game-style icon hover/tooltip behavior, padded height/name inputs, modifier-based immediate target steps, sample-target information, Project creation during an open draft and automatic pause on active target editing. Invalid geometry, overlaps, missing Project, target-range errors and Site-count limits are displayed before saving. The editor includes footprint, sampled ground mean, cut/fill estimates and target height. The camera View action remains disabled by request with a TODO. Checks for the latest draft-transfer and automatic-pause changes remain useful regression tests but do not block UI acceptance. Use [the Stage 11 regression checklist](STAGE10B_FIRST_UI_TESTING.md). |
| 12 — Purpose-built facility | Facility UI accepted; full Stage 12 acceptance remains open | Small, Medium and Large vehicle-only Road Depot facilities; Project assignment UI lists recognized facilities and enforces Project ownership | User reports facility costs are OK. Medium and Large appearance, access, and construction behavior still need review. See [Stage 12 plan](STAGE12_PLAN.md) |
| 13 — Flexible Site geometry and editing | Accepted by user based on active playtesting | Latest candidate is 0.16.64-release-candidate. Polygon geometry, per-point elevations, editing, validation, execution, persistence, and the 250 m³/day-per-level rate are implemented | User reports terrain editing works after active playtesting over several days. The user also reports saving/loading works; individual recovery cases were not itemized |
| 14 — Balance and candidate package | Candidate review in progress; acceptance pending | Decisions D161–D163 set the current rate, optional distance contribution, and confirmed candidate scope. The latest x64 build and package staging succeeded. No automated tests or developer-run gameplay checks were run; user playtest results are recorded above | Intended gameplay settings, operating limits, clean install, and remaining user checks are open. See [release readiness](RELEASE_READINESS.md) |

**Current candidate playtest report — 14 November 2026**

The user reports active playtesting over several days and confirms that facility costs, terrain editing, Tesmio use, and saving/loading work. Record these as user-reported results. No logs or individual checklist results were supplied. Stage 13 is accepted based on this report. Facility cost review and Tesmio use are accepted; other facility checks and the RML fallback remain open. Specific Save As, autosave, corrupt companion, and mismatched-save recovery cases were not itemized.

**Stage 13 — first implementation, review pending — 7 November 2026**

- New Sites are drawn by sequential ground clicks and **Finish shape**. The first vertex seeds the default elevation; each vertex can then be selected, assigned a numeric height, or sampled from the map.
- Closed Sites use up to 32 vertices, require 5 m minimum point spacing, and reject self-crossing/invalid polygons, reserved-footprint overlaps, and unsupported terrain bounds. Existing Sites can have vertices moved by dragging, inserted on an edge, or removed while at least three remain.
- Terrain preview, area/volume estimates, overlap checks, terrain conflict detection, progress and the autonomous terrain runner now use the polygon and per-point interpolated target surface. Editing a running Site pauses it; edits to paused Sites require review before resuming.
- Durable state schema 7 stores vertex coordinates and heights and converts prior rectangle data into four-vertex polygons. Save/reload and all geometry behavior still need user-run review.
- Final source review fixed draft point-height sampling to update the unsaved polygon rather than trying to resolve a saved Site. Vertex handles now retain their actual point indices when some handles overlap a UI panel.
- The x64 DLL build compiled successfully and RML staging completed. DLL SHA-256: `7D03DAF885445677851D8437900FEE17452CB8DF2F33636F58FDF00E4B5572E8`. No test executables were run and no game was launched. Stage 13 acceptance is pending the user checklist in [STAGE13_TESTING.md](STAGE13_TESTING.md).
- **Startup crash follow-up — 7 November 2026:** The user reported an immediate crash. The latest RML session ended after 2.516 seconds with Windows status `0xC00000FD` (stack overflow), while the selected Stage 13 plugin loaded and hook-chain audit showed no issues. Stage 13 had placed a full `Plan` (including its 25×25 terrain grid) in each of up to 128 UI project rows, making snapshot copies unnecessarily large. Project-row snapshots now store only compact site outlines. Build `0.15.1-stage13-stack-overflow-fix` compiled and staged; DLL SHA-256: `595FB80EC18B53A1BD2EBC0D93E8584FBA6659F757C123559CB23A35FF0691F3`. No game launch or in-game verification was performed. User should first confirm startup reaches the main menu before continuing the Stage 13 checklist.
- **Second startup crash follow-up — 7 November 2026:** The user reported that the game still crashed. RML confirms build `0.15.1-stage13-stack-overflow-fix` loaded, initialized the overlay, and passed hook-chain audits, then exited after 4.416 seconds with `0xC000041D` (fatal exception during a user callback). The callback site is not identified by available logs. Snapshot structs still contain bounded UI tables, and `ReadSnapshot()` returned/copied them by value on render/window callback stacks. Build `0.15.2-stage13-callback-snapshot-fix` changes reads to reusable per-thread heap storage and returns a reference, avoiding large stack copies and a large static TLS block. DLL SHA-256: `65E691F2895DA73181D04795AE218B6A645689DBD3B78D61859CB744553627F9`. This is a plausible stack-pressure fix, not yet confirmed as the cause. Windows denied access to the Application event log. No game launch or in-game testing was performed; next user check is whether the game reaches the main menu and, if not, provide the new RML session/runtime logs.
- **Dear ImGui style-stack warning — 7 November 2026:** The user supplied a screenshot showing “Missing PopStyleVar()” in `Debug##Default`. Review of the expanded Site editor found it kept the header `FramePadding` override active through the body but popped only the last `ItemSpacing` override at function exit. The minimized path already popped the header override. The expanded path now pops both remaining style variables. Build and staging succeeded; plugin ID is `tesmio.earthworksplanning.0.15.2.stage13.callback.snapshot.fix.6a4f88e0`, DLL SHA-256: `6A4F88E04ACE5D10B285FD1E19F397D9AADC3BDBF40CCE107B3F73A829F99EAD`. No game launch or UI test was performed; user should reopen the Site editor and confirm the ImGui warning is gone.
- **Stage 13 shape modes — 7 November 2026:** Added Free draw, Square, and Rectangle choices to the New Site editor. Square and Rectangle preview a map-aligned outline from a first click to the cursor and commit on the second click; Square uses the larger cursor offset to keep equal sides. Both create four independently editable height points and enforce the existing 5 m minimum side length. Build and staging succeeded as version `0.16.0-stage13-shape-modes`, plugin ID `tesmio.earthworksplanning.0.16.0.stage13.shape.modes.1a7aee83`, DLL SHA-256 `1A7AEE83D5C99D0AF2D9204277A485A13236B69D8938F8B87EABB47042E73869`. No game launch or in-game checks were performed. User review steps are in [STAGE13_TESTING.md](STAGE13_TESTING.md).
- **Stage 13 multi-point height selection — 7 November 2026:** Shift-click now adds Site vertices to a multi-selection, while an unmodified click returns to a single point. Numeric height entry and map sampling set all selected points to one absolute height; +/- apply the same relative delta to each selected height, preserving their differences. Ctrl changes the +/- step from 1 m to 10 m; Shift no longer changes height increments. Point handles distinguish selected points, and selecting a handle without dragging no longer triggers a geometry move. Build/staging and in-game review pending; checklist added to [STAGE13_TESTING.md](STAGE13_TESTING.md). The user has not yet accepted Stage 13.

**Stage 11 row actions remain in list — 0.13.13-stage11-row-actions-stay-in-list**

- Start, pause, resume/review, and cancel row commands now act directly on the requested Site ID without selecting it first. Explicit Site-name selection still opens its editor.
- x64 build and Tesmio exports passed; staged locally; no in-game check was run. DLL SHA-256: `DAD12FFC88BBEC751E4EA701DE2769F093676B6D4E911E78988085BF7C78FEA6`.

**Stage 11 full-width progress bar — 0.13.12-stage11-full-progress-column**

- The progress bar now explicitly uses all available content width in its table cell instead of the default item width.
- x64 build and Tesmio exports passed; staged locally; no in-game check was run. DLL SHA-256: `6E0A2F6F55EE9B8C2F6282D238B37907362D5C1BF33A78128C13EA09175E2330`.

**Stage 11 empty action headers — 0.13.11-stage11-empty-action-headers**

- Kept the Cancel and Rename header cells visually empty while preserving their compact 40 px width and full-label hover tooltips.
- x64 build and Tesmio exports passed; staged locally; no in-game check was run. DLL SHA-256: `299BEA277B7739544AA1BD75FAD927C3C7A0A0388FF6E3F809F645489B7BA08C`.

**Stage 11 compact table headers — 0.13.10-stage11-icon-headers**

- Replaced the Cancel and Rename column header text with their game icons. Fixed both columns to 40 px, sized around the icon hit area, and added full-label tooltips on header hover.
- x64 build and Tesmio exports passed; staged locally; no in-game check was run. DLL SHA-256: `1F7C4B9421D8C3BECEFD73780AC097D82BBF46A7571E494EF47690767AD0978E`.

**Stage 11 Site rename popup fix — 0.13.9-stage11-site-rename-fix**

- Site-row clicks now open the rename modal after leaving both the row and Sites-list child ID scopes, matching the dialog ID and allowing existing Site names to be edited.
- x64 build and Tesmio exports passed; staged locally; no in-game check was run. DLL SHA-256: `BDE8B118182FFCFA489C4D942FB6E1D9599418FFCCF36BD00AD615B9A2248B16`.

**Stage 11 dialog cursor fix — 0.13.8-stage11-dialog-cursor**

- Track modal popup bounds with the panel and editor so the custom in-game cursor is drawn above Project name, Delete Project, and Site name dialogs, including when a dialog extends beyond the main panel. Modal bounds also remain included in mouse capture.
- x64 build and Tesmio exports passed; staged locally; no in-game check was run. DLL SHA-256: `309E0B268D87A47D1AF2942E2F159FC65E900603DC415A1D07794FAD4C114440`.

**Stage 11 clean icon buttons — 0.13.7-stage11-clean-icon-buttons**

- Removed the extra ImGui button frame and hover fill from the Site-row Cancel and Rename icons. Enlarged them to 30 px and centered each in its cell.
- x64 build and Tesmio exports passed; staged locally; no in-game check was run. DLL SHA-256: `E0CB29577380C0A7A026540DFE70EF9665B9569070164C0FF57117D4570D45AF`.

**Stage 11 compact icon rows — 0.13.6-stage11-icon-rows**

- Reduced the default panel width to 580 px (about 17% narrower than the prior 700 px build), replaced each Site-row Cancel and Rename text button with the game icons button_cancel.png and button_rename.png, and removed the disabled View column. The table retains Site, Progress, Priority, Work, Cancel and Rename in a single row.
- x64 build and Tesmio export verification passed; git diff --check passed. Staged locally; no in-game check was run. DLL SHA-256: `0ADC54364A647ED44A265D2FF2234955BD0C4DB2EBDFBB93725BB4E2EDA7C260`.

**Stage 11 Project controls row — 0.13.5-stage11-project-controls-row**

- Moved New, Rename, Delete, Facilities and Remove completed below the Project selector, and reduced the panel default width to 700 px. The Sites row layout remains horizontally single-line.
- x64 build and Tesmio export verification passed; git diff --check passed. Staged locally; no in-game check was run. DLL SHA-256: `DECE5171D0CCF25EBE01EB2F1C8FD715A8C61D9F50AE82B1BA32FCF525E385AD`.

**Stage 11 Site selection crash hotfix — 0.13.4-stage11-site-selection-hotfix**

- The user reported a crash after selecting a new Site. The local RML log ends with game exit code 0xC0000005 immediately after the completed area was recorded. The new inline validation called CheckProjectArea without an output rectangle; its internal SnapInside helper dereferenced that null pointer. The checker now supplies a local rectangle when the caller does not request one.
- x64 build and Tesmio export verification passed; git diff --check passed. The build is staged locally. No in-game retest was run. User-run retest: create a New Site and complete its two-corner selection, then verify the editor opens and overlapping-draft validation still works.
- Staged DLL SHA-256: `BCE66ACBA91306E1CAD6FB934BE73DA226C9542DDD8D61EEEFC860524FF0C9EE`.

**Stage 11 compact Sites panel — 0.13.3-stage11-compact-panel**

- Finished the first version of the Projects workflow, New Site flow, two-corner selection and separate world-anchored Site editor. Added typed and map-sampled target height, sampled ground mean, footprint dimensions, and estimated cut/fill. Existing named Projects, per-Site controls, Project-level facility assignment and Project-scoped capacity scheduling remain available.
- Clicking a Site footprint reopens its editor, including from a closed Earthworks panel. The editor starts beside the Site, then stays fixed on screen as the camera moves; after manual dragging it remains at the chosen screen position until explicitly closed. Finished Sites have visible outlines and read-only editors. Editing a running/waiting Site's target automatically pauses it; a changed target requires terrain review before resuming (D85 supersedes D83).
- The New Site editor validates the selected Project, completed geometry, native heightmap bounds/cell limits, finite target height, unfinished-footprint overlaps and save Site-count limit. It displays the first blocking reason inline and disables **Save Site** until the draft passes. Confirmation uses the same validation so displayed readiness and save behavior stay consistent.
- The user authorized continuing implementation through the first version of all Stage 11 elements. The current UI was subsequently accepted by the user as functionally complete. No game was launched and no in-game tests were performed by the agent for the latest follow-up changes.
- x64 build and Tesmio export verification passed; `git diff --check` passed. The build was staged to the project-local RML runtime. DLL SHA-256: `6257B57566F7FB20A2A8BE4AEFD1E4538D46F298F518DE7B026B40AE5AA69C4B`; staged DLL hash matches. No in-game checks were run by the agent. User-run review checklist: [STAGE10B_FIRST_UI_TESTING.md](STAGE10B_FIRST_UI_TESTING.md).

**Stage 6 implementation — accepted with deferred checks**

- User chose to preserve both drafts and confirmed projects across save/reload (D33).
- Added versioned companion-state encoding with CRC validation, bounded decode, a SHA-256 fingerprint of the matching save's `heightmap.dds`, and atomic replacement at `media_soviet/save/<slot>/earthworks.dat`. The runtime observes the native save trigger through the existing Late hook and restores only after the loaded save's fingerprint matches.
- Added a queue-only confirmation control. Confirmation moves the current draft into the queue; queued work remains visible as a grey wireframe while a new draft can be planned in cut/fill colors. Stage 6 never executes terrain work. Scheduling and autonomous work remain later stages.
- Missing companion data leaves the screen empty. Corrupt or terrain-mismatched metadata is rejected and shown as a status message; the native save and terrain are not changed. The user chose warning-and-discard with no import/recovery flow for now (D34).
- Build: `0.6.1-queued-wireframe`; x64 build succeeded and was staged in the project-local RML runtime. Built and staged DLL SHA-256: `7511A8054DBDB8AFF66C08151937F09E68CE476A8348A3E6250ECFDFA9380903`. No game or automated tests were run by the agent. User checklist: [STAGE6_TESTING.md](STAGE6_TESTING.md).
- User-run result and acceptance: ordinary save and reload preserved both the editable draft and queued project. The user accepted Stage 6 while deferring stale-state protection. Queued grey-wireframe visibility, Save As, autosave, and corrupt/mismatched companion warning behavior were not reported as tested. These are recorded as unverified; they are not treated as passed.

**Stage 7 implementation — accepted by user**

- User authorized continuing to the next stage after accepting Stage 6.
- User decisions: show distance only without an in-range claim (D37); manually assign a queued plan to the selected facility (D38); every dedicated Earthworks facility instance should be automatically recognized without per-session registration (D36).
- Current probe readings cannot establish that parked vehicles are idle, natively available or exclusively reserved. UI wording must call them candidates. Stage 4 reservation/availability remains a blocker before autonomous execution.
- The official native references establish different distances for different mechanics: terrain machinery in a depot/Construction Office within 1,000 m, and citizen walking up to 480 m on the fastest paths. Neither establishes this mod's facility range. See [Stage 7 preparation](STAGE7_PREPARATION.md).
- Community HDO source for the target game build documents the type descriptor at building+0x318 and says descriptor entries begin with an internal asset name. The user screenshot shows the actual full descriptor string `9100000012/EarthworksDevelopmentFacility`; the initial implementation compared only `EarthworksDevelopmentFacility`, causing the selected facility to be rejected as "Other building".
- Build **0.7.1-assignment-ux** automatically recognizes facility instances, applies the existing direct ordinary-job block and vehicle allowlist to those instances only, supports manually assigning one queued project, and displays observed occupants, parked bulldozer/excavator candidates, distance to plan centre and the provisional one-machine D32 rate. No range claim, completion estimate, reservation, resource use or terrain editing is part of Stage 7. The Stage 7 panel now exposes **Find Earthworks facility** and spells out map selection before assignment.
- Companion schema v2 stores the assigned native building ID; v1 remains readable with projects unassigned. Reload resolution requires one unique instance whose ID and exact asset name both match. An unresolved assignment remains queued and is not reassigned.
- Build **0.7.0-stage7-dryrun**: x64 Release build succeeded; the build script verified AMD64 and the three Tesmio exports. The built and staged DLL hashes matched: `077B8DDAA164725FDA8E23E1C7B58B8CFDB9E3617401D7B0E01D5CB459CE275D`. Staging completed and the game was not launched.
- UX correction build **0.7.1-assignment-ux** compiles successfully and the build script verifies AMD64 and all three Tesmio exports. DLL SHA-256: `B40529C52863D60D43B7FEE6D699B06638CC4ECFCE74F34BB8FB98C84CBBEE40`.
- Staging 0.7.1 was attempted while the project-local RML/game process held the previous DLL open; replacing `tools/runtime/rml/rml/plugins/EarthworksPlanning.dll` failed with a file-in-use error. The binary was not replaced; close the game and RML, then rerun `scripts/Stage-Diagnostics.ps1` before testing 0.7.1. No game was launched and no tests were run by the agent.
- Staging refreshed the project-local RML development preset and generated Workshop item `9100000012`; Steam-subscribed RML configuration is untouched. The game was not launched. No tests were run by the agent.
- User separate Save As/reload screenshot confirms project 1 remains assigned to facility ID 14, with the exact descriptor recognized automatically. The user then asked "whats next", accepting Stage 7 and authorizing progression. Dry-run showed no occupants or candidate vehicles; no terrain work occurred. See [STAGE7_TESTING.md](STAGE7_TESTING.md).

**Stage 8 readiness probe — 0.8.0-reservation-probe**

- Pinned RepublicMP `determinism/office_guard.cpp` reads `vehicle+0x698` as a mechanism job-state value and `vehicle+0x680` as a route-stop list when checking native candidates. `lockstep/route_tools.cpp` shows depot dispatch also applies an unusable/capability check, depot/type checks, and current home/owner state; these observations do not amount to a general reservation API.
- Extended the read-only Earthworks inspector to display raw job-state and route-stop readings for bulldozers and excavators. It does not classify them as available or reserve them. User-run comparison steps are in [STAGE8_READINESS_TESTING.md](STAGE8_READINESS_TESTING.md).
- The user selected no extra costs for this prototype; later fuel and quarried-stone behavior is recorded. Pause/cancel, conflict and progress display rules are recorded in D39–D42.
- Release x64 build succeeded; the build script verified AMD64 and all three Tesmio exports. DLL SHA-256: `A68AE45920F37BF95D1A810B8A374070315FA875D2856FFE72E5CB55E29C9756`. `git diff --check` passed. No tests were run and the agent did not launch the game.
- Initial staging could not replace the old project-local DLL because another process held it. The staging script now uses a version-and-hash DLL filename and updates the plugin manifest to reference it, avoiding replacement of a loaded binary. Stage-Diagnostics succeeded; the staged DLL hash matches the build hash. The agent did not launch the game. User-run instructions are in [STAGE8_READINESS_TESTING.md](STAGE8_READINESS_TESTING.md); in-game acceptance remains pending.
- On 2 November 2026, the user explicitly authorized the agent to use the open computer for this check. The dedicated facility was recognized as ID 14 and contained two parked machine candidates. After a brief money-mode stroke (displayed balance −8 rubles), the agent switched to **Build from resources**, made one brief raise-terrain stroke on empty ground, and allowed about 10 seconds of gameplay time. The inspector still showed both vehicles parked, raw job state `-1`, and zero route stops; no visible movement or fuel reading was observed. The computer-use drag was too brief to meet the planned 10-second held operation, so this does not establish native dispatch or fuel behavior. The test save has a small terrain alteration beside the facility; no save was made. Readiness remains pending. Full details are in [STAGE8_READINESS_TESTING.md](STAGE8_READINESS_TESTING.md).
- Static follow-up disassembled the installed `C3D_TERRAIN::EditRaiseLower` export at `C3DDLL64.dll+0xF8E50`. It applies changes to the heightmap and has no office or vehicle parameter. This does not reveal how the higher-level game tool selects equipment, tracks work or prevents another tool from using a candidate. That caller-side path and exclusive reservation remain the technical gate before production terrain writing.

**Stage 7 panel readability update — 0.7.2-wide-panel**

- User feedback: long Earthworks panel text is cut off; request was to widen the panel or make it side-scrollable.
- Changed the initial panel width from 430 px to 660 px (bounded by screen width), replaced automatic content sizing with a bounded, normally scrollable window, and wrapped the queued-plan note, distance disclaimer and candidate asset/category line. The window can be resized and moved during the session.
- Build **0.7.2-wide-panel** compiled in Release; the build script verified AMD64 and all three Tesmio exports. DLL SHA-256: `91BAD3D44D2F97E5A68B50555B07B13B30234B0C4D4FDCEBAF549E720C0A0E1F`. `git diff --check` passed. No tests were run.
- Staging is deferred while the game/RML holds the old DLL. After closing both, run `scripts/Stage-Diagnostics.ps1`; then use the updated [Stage 7 checklist](STAGE7_TESTING.md) to verify width, wrapping, move/resize behavior, and the facility assignment flow. User review remains pending.

**Stage 7 facility identity correction — 0.7.3-facility-identity**

- User-provided inspector screenshot shows the candidate row as **Other building ID 14**, with asset name `9100000012/EarthworksDevelopmentFacility`, category 12 / subtype 30. This proves the building selection works and the previous exact-string identity predicate omitted the Workshop item ID prefix.
- Updated the predicate to match that observed full asset path. This retains exact identity matching and does not broaden recognition to ordinary construction offices.
- Build **0.7.3-facility-identity** compiled in Release; the build script verified AMD64 and all three Tesmio exports. DLL SHA-256: `095744DF0CEA482B78DF302A38963D6E87A39302D9C10000D522463C812C0F29`. `git diff --check` passed. The game and tests were not run by the agent.
- At build time, no in-game check had been performed. The user later staged 0.7.3 and explicitly authorized agent computer use for this test stage. The live inspector recognized building ID 14 (category 12 / subtype 30) as an Earthworks facility; the staged DLL hash matched the 0.7.3 build hash. The agent clicked **Assign selected facility**, and the panel reported "Project assigned" and "Assigned Earthworks facility ID 14". The wide panel displayed wrapped text. Dry-run showed 0 occupants, 0 parked machine candidates and 0.00 manual-rate units, matching the empty facility. No terrain mutation or native save/reload was attempted. Ordinary-office exclusion remains unchecked.
- This is targeted evidence for the identity/assignment correction, not acceptance of all Stage 7 checks. The user still needs to review the result and, if desired, check ordinary-office behavior and save/reload.
- Follow-up computer-assisted attempt: the visible test area contains the dedicated facility but no ordinary construction office to inspect; none was placed. Save/reload was not performed because the current slot could not be identified safely from the available UI, so no save was overwritten. The game was left open with Earthworks reopened, project still assigned to ID 14, and no terrain edits made. These checks remain pending.
- User then placed a large native construction office for inspection. The Stage 4 inspector reported **Other building ID 15**, asset `construction_office4`, category 12 / subtype 30, and the Stage 7 panel stated the selected building was not an Earthworks facility. The native **Carabadag Construction office** panel opened and displayed its ordinary construction-source controls. No construction jobs were assigned and no vehicles were purchased, so only identity separation and native-panel access were observed. The previously queued project remained assigned to Earthworks facility ID 14; terrain was not edited. Save/reload remains pending.
- Save/reload attempt after the user reopened the game: Load Saved Games showed the newest entry as `A` (`save\autosave2`, game date 15 January 1970). Selecting it produced a **Missing Workshop item(s)** prompt asking to subscribe. The prompt was canceled without subscribing or loading the save. No save was modified or deleted. Persistence remains unverified until the local Workshop building item is available to the loaded game without that prompt.

Allowed stage statuses: Planned, In progress, Ready for in-game test, Awaiting user review, Changes requested, Accepted. Record a failed technical check explicitly rather than promoting the stage. A stage can be split if feedback would otherwise come too late.

**Stage 1 review packet — original diagnostic evidence**

- Plugin version: 0.1.0-dev, setup diagnostic only.
- Built DLL: build/windows-x64/bin/EarthworksPlanning.dll.
- SHA-256: 1ee4382a6d79705e3632fae86abb8b9189bc893528785d8edd3790ebebcb0497.
- Host: pinned RML 1.0.1 using its Tesmio API 4 compatibility layer.
- Game: build 23935965, detected as 1.1.1.9; full binary identity is in game-baseline.json.
- Profile: Earthworks Development, one diagnostic plugin enabled, zero Workshop items enabled.
- Scope: plugin initialization, main menu, disposable world entry/re-entry and normal exit. No terrain/simulation feature hooks.
- Save fixture: fresh custom game on A New Republic Is Born, Easy preset with 1970 start, saved by the user as Earthworks_Test_S01. Native folder: media_soviet/save/4504 - Earthworks_Test_S01; saved game date 5 January 1970. This fixture is for diagnostic testing, not a gameplay-balance decision.

Test procedure once the user starts Stage 1:

1. Confirm the staged diagnostic DLL still matches this packet. Close the development RML window before restaging if a new build is needed.
2. Open the project-local launcher via launch-diagnostics.cmd and confirm the named playlist and single enabled diagnostic.
3. Launch from RML and reach the main menu.
4. Enter the agreed disposable test world. Check ordinary camera/menu interaction.
5. Return to the menu and reload that test world; observe any crashes or unexpected behaviour.
6. Exit normally. Inspect the RML runtime report and log for successful plugin initialization/start and any errors.
7. Summarize actual results and ask for the user's assessment before Stage 2.

Expected diagnostic messages, possibly with an RML prefix:

    earthworks  setup diagnostic initialized; API 4, supported PE timestamp
    earthworks  setup complete: no terrain hooks, simulation hooks or gameplay changes installed

Evidence locations after execution:

- tools/runtime/rml/rml/logs/rml-runtime.log
- tools/runtime/rml/rml/state/last_runtime_report.json

Observed results, 1 November 2026:

| Check | Observed result |
|---|---|
| Pinned artifact/game | Staged DLL matches the recorded build; original executable and engine hashes match the baseline before and after the test |
| RML bootstrap | Bootstrap status 0; TsmPluginInit and TsmPluginStart returned 0; plugin reported TESMIO ACTIVE through API 4 |
| Initial menu/world entry | Main menu and fresh A New Republic Is Born custom game opened successfully |
| Ordinary interaction | Mouse camera zoom changed the view; native Resource Status and Settings panels opened |
| Save fixture | User completed Save As to Earthworks_Test_S01 and confirmed it; the native save folder exists |
| Return/reload | Returned to the full main menu, selected the named save dated 5 January 1970, reloaded it, and observed the world and Settings panel functioning |
| Normal exit | Returned to the main menu again, clicked Quit, observed the game window close; RML recorded game PID 27596 exiting with code 0x0 |
| Runtime diagnostics | Zero plugin gameplay hooks, zero hook failures, zero unmanaged init/start code changes, zero late-change windows and zero audit issues in the saved runtime report |

The session ran from approximately 18:00:52 to 18:11:09 Europe/Vienna; RML recorded 10m16.953s. This includes native asset loading and manual interaction, not a gameplay-performance benchmark. No terrain or staffing feature implementation was added in this stage.

Automation limitation: game captures were strongly overexposed, making the Save As input unreliable; the user supplied that step. Escape key injection did not visibly close native panels, so keyboard controls were not certified. Mouse-based menu navigation worked. These are recorded automation limitations, not established game/mod defects.

Session ID: 20261101T170052.326696900Z-31716. Final report/log and successful clean-exit verification are preserved in [the session evidence folder](evidence/stage-01/20261101T170052.326696900Z-31716/verification.json). The session-ID suffix identifies a launcher context; the actual game PID is taken from the session's process-creation log entry.

Added Verify-DiagnosticSession.ps1 to validate the specific session's report, plugin hash, pinned game/runtime, inactive gameplay hooks, audit state and optional clean exit. It cannot accept a stage or infer world transitions from a bootstrap report.

Verification command executed successfully:

    .\scripts\Verify-DiagnosticSession.ps1 -SessionId 20261101T170052.326696900Z-31716 -RequireCleanExit

The script's initial PID assumption was corrected using RML's actual process-creation/exit records, then the corrected script was run against this completed session. The plugin DLL itself was unchanged; no rebuild was needed. Stage 2 was not started.

Original diagnostic review was superseded by the user's batch instruction through the first planning prototype and subsequent acceptance of its launch/world/reload checklist. This does not establish completion of all later diagnostic experiments.

**Stage 5 review packet — 0.2.0-prototype accepted, 1 November 2026**

- User authorization: "Continue until the first prototype of the terraforming planning is finished"; D03/D17/D18 define the prototype's interaction.
- User acceptance: "All checks passed, Whats next on the plan" after the supplied manual checklist. These are user-reported results; the final checklist was not silently substituted with agent-only testing.
- DLL SHA-256: 8da0b348cb5ce0653a21811ee8cf66c2681a7f8b7fb9b999d131fe5bc9087e34. The compiled DLL, staged DLL and RML session report all match.
- RML session: 20261101T194757.114269700Z-16628. Bootstrap status 0; plugin 0.2.0-prototype TESMIO ACTIVE through API 4; 16 tracked hooks (2 inline, 14 IAT), zero hook failures. The directly patched COM Present slot is additional to the tracked count. Latest inspected heartbeat reports zero audit anomalies. The log subsequently recorded game PID 34428 exiting with code 0x0. Report/log and acceptance evidence are preserved in docs/evidence/stage-05/20261101T194757.114269700Z-16628/.
- Agent checks before handoff: MSVC x64 /W4 /WX build; geometry checks for reversed corners, flat/sloped/mixed cut-fill volumes and undo/redo/reset; in-game area selection, entered target, sampled height, cut/fill shading, undo/redo, zoom, clearing, paused planning and rejection/recovery of a zero-area selection.
- User checklist reported passed: latest build launch in Earthworks Development; Earthworks_Test_S01 load; on-screen button; two-corner selection; entered/sampled height; cut/fill display; undo/redo/clear; camera alignment on zoom; normal native controls after closing; paused planning; no preview/button on the main menu; button returns and old draft is cleared on reload; actual ground remains unchanged.
- Scope: read-only flat rectangular preview with sharp edges and sampled volume estimates. Session-only drafts, no execution/office/persistence. No native terrain edit export or heightmap write path is bound.
- Readback diagnostic samples the old footprint after draft commands and logs maximum native height difference. Inspected final-session entries report 625 samples with maxDelta=0.000000; the log also records a new world generation and successful world readiness on reload. This is supporting evidence, not proof that every native terrain sample or future edit path has been validated.
- Iteration history: early temporary-swap-chain graphics bootstrap crashed through Steam's overlay chain; observing actual game device creation resolved startup in the agent's gameplay session. Agent then found a stale overlay on returning to the main menu. The final build gates copied snapshots on fixed-address world availability signals; final menu/reload checks passed according to the user.
- Stage 3 terrain mutation and Stage 4 staffing/machinery experiments were deferred to reach this read-only preview, not marked complete. Stage 2's broader save-lifecycle and simulation-speed checks also remain unclaimed.
- Next proposed stage: controlled terrain-edit proof in the disposable world, after agreeing the exact temporary operation. No workforce/range/cost/rate/cancel/persistence choices are inferred from accepting this preview.

**Stage 3 review — accepted from user report, 1 November 2026**

- User first reported raising/lowering works, then clarified that reload/placement remained untested. Progression was held at that gate.
- Remaining checks subsequently completed by the user: "Both deltas are 0, road planning & building over it felt just like normal". Recorded as zero guard/reload deltas and normal native road/building placement in the disposable fixture, not independent agent gameplay verification.
- 0.3.1-terrain-test built DLL SHA-256: `a23939f539b7dd25e454b05cdc477e096c0946ee3cf9b4e6d49b53edf81875b1`. DLL/PDB preserved under tools/releases/0.3.1-terrain-test before rebuilding. This identifies the delivered build; no new runtime report has been used to claim the exact user's session hash.
- Scope accepted: controlled small raise/lower, guard/reload readback and native placement. This does not approve production terrain protection, edge blending, rates or accounting.
- Prior "Seems to work, next step now" plus completion of the remaining checks authorizes Stage 4's feasibility diagnostic.

**Stage 4a review — 0.4.0-worker-probe, user confirms checks except vehicle fuel**

- DLL SHA-256: `af750fe923e6e2cc4a4a81ce4ce31c8369830ad72371f09d323a1a871ce51730`.
- Host/game unchanged: pinned RML 1.0.1, Tesmio API 4 compatibility, supported game 1.1.1.9. No additional hooks for this inspector.
- Added a read-only inspector using a click and explicit choice among nearby building origins. It copies occupant-list entries, parked membership and vehicle home/assignment links, raw types/categories and horizontal distance. A magenta origin marker assists identity checking. Live reads stay on the game thread; the renderer receives copied values only.
- Sampling continues while Earthworks is closed, so the user can use native controls between comparisons. World load clears selection, and unresolved building identities require reselection. Invalid lists/partial vehicle scans are distinguished from zero counts. No office, productivity formula, eligibility rule or reservation is implemented.
- Technical checks actually run: MSVC x64 /W4 /WX build and AMD64/Tesmio export checks passed. Synthetic-memory executable workforce_checks passed: candidate lookup, null occupant entries, overlapping vehicle links, a vehicle linked to home while away, malformed list rejection, unreadable vehicle handling, ID mismatch invalidation and world-boundary reset. This executable did not open or attach to the game.
- In-game checks: **not run by the agent**. User reports all checklist checks passed except finding a vehicle fuel reading. Numeric readings were not supplied. No values are inferred. User checklist: [STAGE4_TESTING.md](STAGE4_TESTING.md).
- Read-only community-source scan of the pinned RepublicMP building/vehicle modules found no reliable fuel-field reference; incidental uses of the word "consumed" concern unrelated event handling. Fuel remains unavailable in this probe, with no claim that vehicles lack fuel or that the native game lacks a display elsewhere.
- Stage 4a comparison accepted from the user's report. Full Stage 4 remains active: effective productivity/eligibility and exclusive equipment reservation need evidence; native/manual competition remains a blocker for autonomous execution.
- Vehicle fuel costs or modelling remain a gameplay decision under D09; this report does not settle that choice.

**Stage 4b source review — native vehicle availability and reservation**

- User authorized continuing implementation after accepting the Stage 4a comparison, except fuel was not found.
- Pinned RepublicMP route_tools.cpp documents native depot dispatch as a sequence of checks: a vehicle compatibility predicate at EXE+0x68B2B0, depot/type compatibility calls, current owner/home relation, route/home status, and other category-specific state. This demonstrates that home/owner/parked readings alone do not identify a universally available machine.
- The referenced +0x68B2B0 predicate is a pure type/capability check in this executable, but it is only one filter used by a native depot workflow. It does not establish Earthworks eligibility. Native dispatch also changes vehicle routing/assignment state; no generic read-only reservation API was identified in the pinned source.
- This source review did not establish a general reservation mechanism or resolve machine eligibility. The user's later D25/D26 decisions selected a dedicated facility and blocking ordinary construction jobs. No native vehicle fields are changed and no dispatch predicate is called by the mod.

**Dedicated building decision — D25**

- User: "Earthworks should not use vehicles in construction offices, there should be its own building with worker slots + machine slots".
- Decision recorded: a dedicated building with its own worker and machine slots; do not borrow vehicles from ordinary construction offices.
- Temporary prototype capacity: 5 worker places and 2 vehicle stations, selected by the user for this test item only. This is not a release balance decision.
- User resolved dispatch behavior: "Block normal jobs (Recommended)". Record as D26. This build offers session-only registration of one exact building identity, then blocks that identity in the native assignment function at EXE+0x161C90.
- At implementation time, assignment coverage required user verification. The pinned RepublicMP call map shows construction-office window, pick-tool and area-office direct assignments reaching this function. The office window's automatic “add construction” operation uses EXE+0x1561C0 and is not directly intercepted. The user later reported no Stage 4b checks outstanding; individual route outcomes were not itemized.

**Stage 4b implementation packet — 0.5.0-dedicated-facility, 1 November 2026**

- Build: CMake/MSVC x64 build completed successfully; x64 and the three Tesmio entry points were verified by the build script. No tests or game launch were performed by the agent.
- Plugin DLL SHA-256: `1f56bcb07c9b92b8517290690fa8da1ad1ed34b792de052a7ea1415af8bb5bcf`.
- Building content: generated locally as Workshop item `9100000012`, using native `construction_office3` assets/configuration as a temporary shell. It has 5 worker places and two vehicle-station placements. The item is marked generated and is not part of the Git commit; the checked-in staging script recreates it from installed game assets.
- Runtime feature: inspector can register or clear one building per loaded session; the assignment hook checks exact instance address plus world vector slot and building ID before blocking. World load clears registration. Assignments to other offices forward to the original function.
- User's gameplay test has not yet been run. Instructions: [STAGE4B_TESTING.md](STAGE4B_TESTING.md). Test status remains pending, including station slot behavior, direct assignment, area assignment, automatic add-construction workflow, and unchanged ordinary-office behavior.
- Limitations: no autonomous terrain work, project queue, multiple/persistent stations, release building art or balance. The automatic add-construction routine at EXE+0x1561C0 is outside the direct hook; its behavior must be observed in game before ordinary-job exclusion can be considered complete.

**Stage 4b user report and acceptance — worker display discrepancy**

- User reports: "Can confirm nearly everything, the building doesnt show worker occupation in its vanilla UI, but i see workers running to it, and the earthworks ui shows workers there".
- Recorded observation: workers were seen travelling to the dedicated facility and the Earthworks inspector reported workers there. The vanilla building panel did not display worker occupation. This supports that workers are assigned/present, while the conflicting UI display remains unexplained; it does not by itself establish native slot limits or productivity.
- The user subsequently confirmed "no checks outstanding". Stage 4b's checklist is therefore accepted as complete. Individual route outcomes were not itemized in the conversation, so this record does not claim specific counts or outcomes beyond the worker observation above.
- The vanilla worker-display discrepancy remains documented for possible follow-up. It did not leave a Stage 4b check outstanding according to the user.

**Stage 4c source review — native staffed-office precedent**

- Installed native configuration: `construction_office3.ini` declares `$TYPE_CONSTRUCTION_OFFICE` and `$RESOURCE_SOURCE_WORKERS`; it does not define `$WORKERS_NEEDED`. The 0.5.0 staging script adds a temporary `$WORKERS_NEEDED 5`. The user's observations establish worker arrivals and non-null occupant-list readings, but the vanilla panel does not display occupation. The precise meaning/effect of those occupants at this regular construction-office type remains unverified.
- Installed native `rail_construction_office.ini` declares `$TYPE_CONSTRUCTION_OFFICE_RAIL`, `$WORKERS_NEEDED 60` and three vehicle stations; the large office declares 170 worker places. This is a genuinely staffed native office type, not simply a regular construction office with extra slots.
- The official game wiki describes rail-office workers as reporting to the office, operating track builders, and working on assigned rail construction; it describes the rail office as having internal stores for its construction materials. The official construction reference defines workdays as labor and distinguishes vehicle-produced work from worker labor. These are rail-building semantics and do not establish Earthworks machine eligibility or a general work-rate formula. Sources: [Rail construction office](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Rail_construction_office), [Construction](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Construction).
- Community precedent: the Manual Rail Laying plugin's Steam description reports office workers building assigned track sections without traveling, sharing labor across sections, and consuming stored materials; a track builder adds work. The Steam item page currently marks the item removed/incompatible, and its implementation source was not available locally, so this is a community-described precedent rather than verified source code or a dependency: [Steam Workshop item 3818624868](https://steamcommunity.com/sharedfiles/filedetails/?id=3818624868).
- The public WRSR Industrial Tycoon technical guide documents other RML plugins that substitute worker productivity in native production/building routines, and stresses that synthetic tests do not establish in-game rates or resource behavior: [technical guide](https://github.com/paladin2005/WRSR-Industrial-Tycoon/blob/main/guide.md). This supports the technical feasibility of narrow, version-checked work-rate hooks, not compatibility with the Earthworks building or a chosen rate.
- Feasibility conclusion: native worker-at-office/no-site-travel mechanics exist in the rail-construction subsystem, and community plugins have modified native labor routines. The current regular-office prototype has not demonstrated productive Earthworks work, and a rail-office type brings rail-specific native vehicle/material/assignment behavior. No productivity, machine, material, fuel, or reservation rules are inferred.
- The user initially requested an RCO-type comparison, then superseded that request with D29: "lets just stick with the construcction office prototype for now, the RCO seems overkill". The separate comparison was staged locally but never launched or tested. Its generated game-content directory, staging script, and test checklist have been removed; the research above remains as background only. The regular construction-office prototype is still the active test building.

**Stage 4d vehicle allowlist decision — D30**

- User decision: "The building should only accept Bulldozers, excavators, dumpers, and busses". Normalize spelling to buses; accepted classes are exclusive, with all other vehicle classes excluded.
- Initial source inspection: the native `construction_office3.ini` expresses the construction-office type and vehicle-station positions, with no evident per-building vehicle-class allowlist directive. The temporary Earthworks building inherits this generic type. Installed vehicle scripts expose bulldozer and excavator work skills and a dumper deck directive, while buses appear as a broad family of vehicle scripts. These are candidate classification signals, not yet proof that the native office's purchase or slot assignment code uses the same classification.
- The official construction-office reference documents the standard office's broad construction vehicle purchasing role; it does not document a configurable per-office whitelist. [Official construction office reference](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Construction_office). The official Q&A lists buses and dump trucks among construction vehicle needs generally, but does not specify an office allowlist. [Official Q&A](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Questions_and_answers).
- Implementation packet: build **0.5.1-vehicle-allowlist** hooks the pinned executable's vehicle slot selector at EXE+0x3E3F40 after checking the exact prologue. The hook filters only the exact session-registered Earthworks building and forwards other buildings unchanged. A conservative internal-name/category classifier permits bulldozer/buldozer and excavator/exvacator names in road-service category 2, plus dumper/dump_truck/dumptruck/gravel_ and bus/bust names in road category 1. Unreadable, unmatched or other-category types fail closed. The native route is used by the pinned purchase replay's depot-slot check; whether all in-game vehicle-transfer routes use it must be verified by the user.
- Limitation: the classifier does not inspect the vehicle's parsed `$SKILL_CONSTRUCTION_*` values or `$DUMPER_DECK_PIVOT` flag. Internal-name matching may miss mod vehicles with non-descriptive names and can classify name-matching types that lack the intended work skill. The official community vehicle guide describes skills and dumper animation as separate properties; this build uses names/categories only. No skill offsets are inferred.
- Technical verification: the default Release x64 build completed and the output DLL exported all three Tesmio entry points. The initial RelWithDebInfo preset failed in MSVC with C1902 (program database manager mismatch), so the preset now selects Release and the standard build script succeeds. No gameplay was launched and no tests were run. Release DLL SHA-256: `7511e8653b540223cb0b04a142cd7e571d6cb0d4a397ed1432e20db7bb0d1c8f`.
- In-game checks: pending user. Follow [Stage 4d vehicle allowlist instructions](STAGE4D_TESTING.md). The user must verify one example from each allowed class, at least one excluded type, existing vehicle transfer into the station, and unchanged behavior for an ordinary construction office. Treat D30 enforcement as unaccepted until those results are reported.
- Build-system note: the repository's RelWithDebInfo preset repeatedly failed before compilation with MSVC C1902 (program database manager mismatch), including on untouched translation units. The Release configuration built successfully; the preset now selects Release to make the project's default build reproducible. Existing tests were compiled as part of CMake's all target but were not run.

**Stage 4d first user test and correction — 0.5.1 → 0.5.2, 2 November 2026**

- User confirms the facility was registered. In build 0.5.1, disallowed vehicle types were refused, but allowed excavators and the ZiS-585 dumper were also refused. The user reports examples: all excavators, including EO-302B; dumper ZiS-585.
- The user's RML session log confirms native internal names were rejected: `service_exvacator_eo302b`, `service_exvacator_e10011`, DLC3 excavators and bulldozers, and `DLC3_zis150_gravel` (localized as ZiS-585). This is direct evidence that the allowlist was active and the name/category predicates were too restrictive.
- Root causes: the first filter required category 2 for bulldozers/excavators although these game types are road category 1; it only matched `gravel_` at the start of a type name, while the ZiS-585 identifier contains `gravel` at the end.
- Build 0.5.2 permits named earthmovers on road/road-service categories 1 or 2, and matches `gravel` anywhere within a road type name. Non-road categories and nonmatching names remain rejected. The user's next run is a focused retest, not stage acceptance.
- 0.5.2 Release x64 build succeeded and exported all three Tesmio entry points. No tests were run and the game was not launched by the agent. DLL SHA-256: `3db5d182e054a2d7b97e4160ff84d0f9a4bfc0b05ae62f9cbb5715658bad7627`.
- The installed ZiS-585 script lists availability as 1947–1963. In the user's new 1970 republic it may be unavailable due to the game's year rules even though the corrected allowlist recognizes its `DLC3_zis150_gravel` name. Use the IFA W50 gravel/dump truck for the focused 1970 test, or use a pre-1964 fixture to verify the ZiS-585 specifically.
- User acceptance: after the focused correction, the user reported "working great now". Stage 4d's vehicle allowlist is accepted. The exact checklist cases were not itemized, so this records acceptance of the observed filter behavior without claiming specific transfer-route or ordinary-office checks beyond what the user described.

**Template for each stage/test iteration**

- Stage and iteration:
- User instruction authorizing the stage:
- Resolved/open decision IDs:
- Feature changes and important limitations:
- Source revision/build identity and DLL hash:
- RML/game versions and fixture/settings:
- Technical checks actually run and results:
- In-game steps, each with expected and observed outcome:
- Logs/screenshots or other evidence:
- Performance observations where relevant:
- User feedback, including requested adjustments:
- Fixes and focused retest result:
- Acceptance: pending/accepted/changes requested, with the user's statement:
- Authorization to start the next stage:

A single user statement can accept the current result and authorize progression. Record it once; do not turn the process into repeated approval prompts. If the user requests changes, revise and retest the same stage first.

**Stage 8 diagnostic iteration — 0.8.1-terrain-call-probe, 2 November 2026**

- Added an optional, read-only probe at the pinned native `C3D_TERRAIN::EditRaiseLower` export. It activates only when the module RVA and exact 18-byte prologue match; otherwise the plugin continues without the probe. When active, it records call count, game caller address, position, brush inputs and flag, then forwards the original call unchanged. The overlay displays these readings and states that they do not identify or reserve equipment.
- This is instrumentation only. It does not perform Earthworks work, modify terrain, add costs, or establish machine reservation. Stage 8 readiness remains pending the user's sustained vanilla terrain-tool observation and review of the resulting trace.
- Release x64 build completed; the three Tesmio exports were verified; no tests were run. DLL SHA-256: `f01c0899ee3f1aea268f30f284ddfc02f5a49e257f63c788f1912b05e9ea42ec`.
- The build was subsequently staged with `scripts/Stage-Diagnostics.ps1` after confirming the game and project-local RML were closed. The staged DLL hash matches the build. The game was not launched, and the in-game check remains pending.
- The user then explicitly asked the agent to run the check in the open game. The selected fresh world was at 3 January 1970. Earthworks facility ID 14 had 0 occupants / 0 slots and one parked `service_exvacator_eo302b` (ID 0); H/A/P were all true, raw native job state was -1, and route-stop count was 0. These readings remained unchanged after short terrain-tool inputs.
- The agent selected Terrain tools > Raise terrain; the expanded mode panel visually showed Build from resources checked. One brief drag, a click and a short 140-pixel brush drag were attempted. The probe remained at 0 native `EditRaiseLower` calls, while a brown swath appeared visually along the longer drag path. No height readback was taken, so actual elevation change is unconfirmed. Money balance remained unchanged. No save was made.
- The computer drag interface could not sustain the planned 10-second hold. This partial check does not establish dispatch, fuel use or exclusive availability. The zero-call reading suggests the terrain UI may use a different terrain-write path or the brief inputs did not reach the hooked export; further source tracing is required. Full observations and limitations are in [STAGE8_READINESS_TESTING.md](STAGE8_READINESS_TESTING.md).
- The user subsequently reported that the excavator was visibly used during vanilla Raise terrain, despite the screenshot retaining unchanged H/A/P links, raw job state -1, zero route stops, and zero `EditRaiseLower` calls. Treat this as evidence that the native tool can use a facility machine without changing the exposed diagnostics; fuel use and exclusive reservation remain unverified. Trace the higher-level mechanism-selection/accounting path before proceeding with autonomous terrain writing.
- The earlier one-off authorization was renewed explicitly for this check only. No authorization for other agent-controlled gameplay testing is inferred.

**Stage 8 corrected probe — 0.8.2-angle-limit-probe, 2 November 2026**

- Static import mapping showed the native terrain tool calls `C3D_TERRAIN::EditRaiseLowerAngleLimit` through EXE IAT RVA `0x86D240`, targeting C3DDLL64 RVA `0xF9380`; the prior 0.8.1 probe watched `EditRaiseLower` and therefore could not see the vanilla tool call.
- Replaced the read-only hook with a guarded IAT probe for the exact decorated symbol, expected C3DDLL64 RVA, EXE IAT RVA/target, and pinned 23-byte export prologue. It records the game caller, position, brush parameters, flag and angle limit, then forwards the original call unchanged. It does not read or change vehicle state and does not modify terrain.
- Release x64 build succeeded; all three Tesmio exports were verified. DLL SHA-256: `a0186a5864956ceff05606e90bff873207376fa5e414df749eff937f84d7c6ac`. `scripts/Stage-Diagnostics.ps1` staged the build and matching hash in the isolated project-local RML runtime after confirming the game and project-local RML were closed. The game was not launched and no tests were run.
- Next check is user-run: load the disposable test world, make one ~10-second vanilla Raise terrain hold with **Build from resources**, then confirm the call count increments and capture the last caller. This only validates the diagnostic target; machinery reservation, fuel and autonomous execution remain open.
- User-run result: the probe showed 54,168 calls and `SOVIET64.exe+0x3AAE5E` as the last caller. This is the return address after the native brush call at `SOVIET64.exe+0x3AAE58`, confirming the correct hook. The counter is not a productivity measure. The previous user report of visible excavator use remains significant, but no fuel readout or machine reservation was observed.

**Stage 8 first runner — 0.9.1-bounds-review, 2 November 2026**

- Implemented a one-project terrain executor using the pinned native `EditRaiseLower` writer, native height readback and heightmap texture open/close. It rejects stale sampled terrain before start, writes at most 64 vertices per frame inside the selected footprint, and pauses for review if the footprint cannot be read or the 40,000-vertex cap is exceeded.
- Added simulation-time pacing, persisted project status/progress/cursor/work remainder, start/pause/resume/review-and-resume/cancel controls, and a progress bar. User decisions D43/D44/D45 select overlap-only pause for vanilla Raise/Lower brush calls, simulation-time pacing, and a provisional rate of 10 m3 per simulation hour per manual-rate unit.
- The rate uses up to 10 observed facility workers and one parked machine candidate; without a candidate it uses the facility's observed workers alone. No machine is reserved, animated, dispatched or charged fuel. External worker sources, exact vehicle skill ratings, other terrain-changing hooks, actual completion shape/rate, and multi-machine scaling remain incomplete or unverified.
- Release x64 build completed and all three Tesmio exports were verified. `git diff --check` passed; no test executable was run and no in-game test was performed. DLL SHA-256: `c6dfa03f21706b0fc9334ac62cdca58fbe65552cd8d69a08d211daeb5452e769`.
- The matching DLL and manifest were staged in the isolated project-local RML after confirming the game and project-local RML were closed. Stage 8 is ready for the user-run checklist in [STAGE8_READINESS_TESTING.md](STAGE8_READINESS_TESTING.md); acceptance is pending.

**Stage 8 bounds-review correction — 0.9.1-bounds-review, 2 November 2026**

- The user reported that new projects over old finished/cancelled footprints pause and show a terrain-review message. With permission to inspect the open game, the live panel showed project 5 paused at 0% and the specific runtime message “Terrain bounds changed or cannot be read.” The displayed “terrain changed in the footprint” text was generic for every `needsReview` pause and did not identify the cause.
- Separated native-grid/footprint validation from the stale-terrain comparison. Start/resume/review now validate grid bounds before entering Running; the executor distinguishes missing terrain, invalid grid, out-of-map, too-small and too-large footprints. A geometry rejection no longer asks for terrain-conflict review. Added runtime logging with grid origin/spacing/dimensions and project coordinates, plus logs for actual post-planning height deltas.
- Updated the review UI to say only that review is required, without asserting that the terrain changed. Build 0.9.1 compiled and passed Tesmio export verification; `git diff --check` passed, no tests were run. DLL SHA-256: `8ddea23a28884b3665f12dad5c49e8fea7a74a913471a724029f16ffe31954a5`. It is not staged yet because the game/RML session is open; no terrain was edited during inspection. User retest is pending after the game and project-local RML are closed and the new build is staged.

**Stage 8 acceptance — 0.9.1-bounds-review, 2 November 2026**

- User report: “everything seems to work, continue”. Stage 8 is accepted and Stage 9 is authorized to begin.
- Acceptance covers the user's observed first autonomous prototype behavior after the bounds-review correction. No claim is made here that every persistence, conflict, resource-use, vehicle-reservation or edge-case check was separately performed. Deferred items remain candidates for later integration/balance work.

**Stage 9 scheduling decisions — 2 November 2026**

- User selected concurrent projects using available machines, with the option for one project to use multiple machines. The player can reorder priority; each project requires explicit Start. Facility assignments remain manual under D38.
- Allocate facility workers to higher-priority eligible projects first. Skip paused or review-blocked projects so lower-priority eligible work may proceed.
- Reject confirmation of a project whose footprint overlaps any queued, waiting, running or paused project. Completed and cancelled projects do not reserve their old footprint.
- A paused project may be reassigned to a different Earthworks facility without losing progress; any existing terrain-review requirement remains in force (D47/D48).
- For Stage 9, the user approved increasing the developer-only facility from 5 to 20 worker places while keeping two machine stations. This is not a release-balance decision (D49).
- D46–D49 record the chosen rules. No Stage 9 in-game checks have been performed by the agent; follow [Stage 9 instructions](STAGE9_TESTING.md).

**Stage 9 first implementation — 0.10.0-stage9-multiproject, 2 November 2026**

- Added a scrollable project list, selection, move-up/move-down priority controls, grey outlines for live projects, per-project progress/allocation display, confirmation-time overlap rejection and a persisted `Waiting` state. Save schema 4 accepts existing schemas 1–3.
- Started jobs share each assigned facility's observed worker and parked-machine candidate counts in priority order. Each started job first receives one machine when available; remaining machines and workers go to higher-priority jobs. If there are no machines, workers are assigned to the highest-priority started project under D31. Paused/review-blocked projects are skipped. Paused work can be reassigned without losing progress.
- Reused the Stage 8 terrain executor. No machine candidate or worker is counted twice among Earthworks projects using the same facility. Candidate counts still do not prove exclusive native vehicle availability/reservation; no fuel, stone, animation, external worker source or balancing integration was added.
- The regenerated test building has 20 worker places so the user can test two fully staffed machines and concurrent projects at one facility; it retains two machine stations and remains temporary test content.
- `build.cmd` completed successfully, verifying x64 architecture and all three Tesmio exports. `git diff --check` passed. No tests were run and the game was not launched. Built/staged DLL SHA-256: `19b2dd39eb4f2c70ef3f78491eede658e10f2528de458feae8918e1b4676a0c6`.
- The isolated project-local RML and dedicated facility content were staged; built and staged DLL hashes match. In-game test instructions are in [STAGE9_TESTING.md](STAGE9_TESTING.md).

**Stage 12.1 canopy texture filtering correction — 4 November 2026**

- The user reported that the canopy roof still looked pixelated. Comparing the DDS headers showed that the vanilla 2048×2048 construction-office atlas has 12 mip levels, while the extracted 1032×408 canopy crop had none. This mismatch can cause high-frequency corrugation to alias at game camera distances.
- Updated both the Blender BC1 baker and the standalone DDS baker to write complete box-filtered mip chains and the required DDS mip-count/caps flags. Regenerated the canopy texture (11 levels) and tank texture (9 levels), then restaged the facility. The mesh, UV mapping and source texture crop did not change.
- Header inspection confirms the staged textures now have mip chains. No in-game test was run; user review of a newly placed facility remains pending.

**Stage 12.1 fuel-tank texture correction — 5 November 2026**

- The user reported that the tank appeared to share the office-wall texture. The tank had a distinct material binding, but its local DDS was baked from a mottled rounded patch on the construction-office warehouse atlas, so its appearance was too similar to the wall.
- Changed only the tank texture source to the broad-seamed steel region of the vanilla `explosive_factory_tank.dds` atlas, with a muted blue-gray bake and full mip chain. The Blender baker, standalone texture baker, authoring notes and WIP staging item were updated. The roof and mesh are unchanged; ModelViewer is not needed for this DDS-only change.
- No in-game check was run. After restarting the game, compare a newly placed facility's tank against the vanilla CO tank.

**Stage 12.1 fuel-tank texture iteration 2 — 5 November 2026**

- The fresh placement still showed a pale, clean white/red tank, unlike the user's vanilla CO reference. The explosive-factory tank atlas was too bright and its banded finish was the wrong visual style.
- Switched the tank DDS back to the weathered horizontal fuel-tank shell region in `construction_office_warehouse.dds` (pixels 1228,1238 through 1678,1480), using its source color and wear directly. The roof and model/NMF are unchanged; generated textures were restaged.
- No in-game test was run. Check a newly placed facility after restart and compare tank color/weathering against the vanilla CO tank.

**Stage 12.1 tank-cap cleanup — 5 November 2026**

- The user provided a close-up showing that the construction-office tank crop wrapped onto the upward-facing cap as a stretched, wavy atlas pattern. A separate white concrete vent cap and dark neck created the unwanted white knob.
- Assigned the top cap a separate muted solid-steel material and removed the protruding neck/vent geometry. The side shell retains the weathered CO atlas patch.
- Regenerated the Blender scene, preview and OBJ. After the user opened ModelViewer, imported the OBJ from its copy inside `media_soviet`, and saved `model.nmf` in the WIP object folder, copied that NMF into the native source folder. Added the `tank_cap_steel` material in the native template and staged object MTL. Restaged the updated item; a fresh in-game placement check remains pending.

**Stage 12.1 frontage and vehicle approach revision — 5 November 2026**

- The user reported that the office entrance and road access appeared on opposite sides, and asked for vehicles to turn 90 degrees from the road into the bays. They chose to keep the bays in place, move the entrance toward the road-facing frontage, and use one apron across both garage fronts.
- Compared the native `muddy_construction.ini` parking vectors and frontage connector. Reversed the Earthworks parking heading vectors from negative Z to positive Z and moved the frontage connector from Z `-14.5` to `+14.5`, spanning X `-7` to `21`. This places the road apron and approach headings at the open garage frontage, rather than behind the bays.
- Shifted the office door, handle, canopy and steps 1.2 m along the frontage toward the bay/road approach side. Regenerated the editable Blender scene, OBJ/MTL and preview. Updated the staging script to copy the OBJ/MTL into the object folder inside `media_soviet`, avoiding ModelViewer's outside-game-directory path error.
- A new NMF export is required for the changed entrance geometry. Do not launch a game build from the stale native NMF. Import `earthworks_facility.obj` from the staged WIP object directory in ModelViewer, save the result as `model.nmf` there, copy that file to `assets/building/native/earthworks_facility.nmf`, then run `launch-prototype.cmd` to stage the matching model and access config. No game test was run; follow the updated Stage 12.1 access instructions.

**Stage 12.1 side-access revision — 5 November 2026**

- The user tested the previous frontage connector and showed that its access stub landed in front of the office door. Their screenshot places the connecting road beside the garage bays, away from the entrance, and asks for more maneuvering room in front of the bays.
- Moved `$CONNECTION_ROAD` to the outer positive-X side of the bays, running along their depth (Z `-10` to `+10`). Kept the bay parking headings toward the garage frontage. Extended the ground-level paved apron from 4.4 m to 10 m deep in front of both bays.
- Regenerated the Blender scene, OBJ/MTL and review preview. Restaging now copies the new OBJ/MTL into the ModelViewer-accessible WIP folder. The NMF still needs to be regenerated for the extended apron mesh; do not launch the game until the new NMF is copied to native source and restaged.
- Follow the updated Stage 12.1 test instructions for the side connection and vehicle clearance. No in-game test was run for this revision.

**Stage 12.1 side-connector placement correction — 5 November 2026**

- The user tested the side connector and reported it appeared at the top-left facing up. They specified the intended placement as the bottom-left, facing left, as shown in their screenshot.
- Moved the connector anchor from the upper end of the outer side to the lower-left garage corner in the in-game view, then rotated its axis to point left toward the road. This is an INI-only access change; the existing 10 m apron and NMF remain unchanged.
- Restage the building config and check a newly placed facility. No game test was run by the agent.

**Stage 12.1 side-connector direction correction — 5 November 2026**

- The user confirmed the latest connector location was correct but its facing direction was reversed.
- Reversed the two `$CONNECTION_ROAD` endpoints without changing their coordinates, preserving the access segment location while flipping its direction. Restage and check on a newly placed facility; no in-game test was run by the agent.

**Stage 12.1 connector anchor correction — 5 November 2026**

- The user reported that reversing the endpoints corrected direction but shifted the road stub too far left. This establishes that the first `$CONNECTION_ROAD` coordinate anchors the access location, while the second controls its direction.
- Restored the first endpoint to the previously confirmed lower-left position `(24.5, 0, 10)` and set the second point to `(14.5, 0, 10)`. This keeps the anchor fixed and retains the confirmed direction. Restaged the INI; no model re-export is needed.

**Stage 12.1 forecourt clearance adjustment — 5 November 2026**

- The user confirmed the connector orientation and location generally, but reported that the road endpoint overlapped the garage pillar instead of meeting the paved forecourt.
- Moved both connector points 5 m farther into the forecourt along positive Z, preserving the confirmed left-facing orientation. The revised points are `(24.5, 0, 15)` and `(14.5, 0, 15)`. This is an INI-only adjustment; restage and verify with a newly placed building.

**Stage 12.1 snap-point gap adjustment — 5 November 2026**

- The user confirmed the connector orientation and described a small gap between the forecourt and road access snap point.
- Shifted the anchored X coordinate 2 m toward the forecourt, from `24.5` to `22.5`, keeping Z `15` and the established left-facing vector. The new connector points are `(22.5, 0, 15)` and `(12.5, 0, 15)`. This is an INI-only adjustment; restage and check a newly placed building.

**Stage 12.1 additional snap-point adjustment — 5 November 2026**

- At the user's request, moved the road snap point another 3 m toward the forecourt, changing the anchored X coordinate from `22.5` to `19.5` while keeping Z `15` and the left-facing direction. The connector points are now `(19.5, 0, 15)` and `(9.5, 0, 15)`. This is an INI-only adjustment; restage and check a newly placed building.

**Stage 12.1 parking geometry and entrance stair correction — 5 November 2026**

- The user identified two square pads in the vehicle court, both included in `mesh_foundation_concrete`, and asked to remove the complete `mesh_parking_bay_markings` group. The Blender source now omits both center pads and bay-line geometry; the parking-marking material group is removed. Small non-parking warning accents use the concrete material instead. The native asphalt rectangle remains separate metadata.
- The user also reported the entry stairs rising away from the door. Reversed the tread-height order so the lowest tread is furthest from the entrance and the highest tread is nearest it.
- Regenerated the editable Blender scene, OBJ/MTL and preview. Updated construction staging so the removed material/node is not referenced, and added the tank-cap mesh to the rooftop construction phase so every exported mesh group has a construction phase.
- Copied the new OBJ/MTL into the ModelViewer-accessible object folder under `media_soviet`. The existing NMF is intentionally still the old conversion; do not launch the game until ModelViewer exports the new OBJ to NMF, that NMF is copied to the native source folder, and the Workshop item is restaged. No in-game test was run.

**Stage 12.1 native ground-area sizing — 5 November 2026**

- The user confirmed the asphalt surface mechanism worked, then asked for asphalt across both garage bays and the front maneuvering apron, a concrete/airport area in front of the dispatch building, and gravel around the tank-side edge.
- Expanded `$CONNECTIONS_ROAD_DEAD_SQUARE` to local X/Z `(-6.5, -10)`–`(20.5, 20)`, covering the full canopy court and apron and including the confirmed side road-access point at `(19.5, 15)`. Added an adjacent `$CONNECTIONS_AIRPORT_DEAD_SQUARE` area at `(-20.5, 8.5)`–`(-6, 18.5)` for the office entrance apron, with a small shared edge to avoid a seam.
- The installed files and user's Building Editor comparison expose four rectangular area types: road/asphalt, airport/tarmac, pedestrian, and water. The user clarified that `$CONNECTIONS_PEDESTRIAN_DEAD_SQUARE` is the gravel-like surface; mud-road connection tags are distinct connection points.
- Expanded `$CONNECTIONS_ROAD_DEAD_SQUARE` and `$CONNECTIONS_AIRPORT_DEAD_SQUARE` are staged. Added the pedestrian-square area around the tank flank at local X/Z `(-25.5, -8.5)`–`(-19, 8.5)`. The user then asked to extend the airport square to align with the asphalt and gravel areas. Its local X/Z bounds are now `(-19, -8.5)`–`(-6, 20)`, adjoining the gravel edge and extending to the asphalt court's far edge. No game test was run; check a newly placed facility's ground surfaces in-game.
- After in-game review, the user observed that the airport surface slightly overshot the asphalt edge. Reduced its max-X bound from `-6` to `-6.5`, aligning it with the asphalt rectangle. The user marked an empty lower-right section beside the apron for airport concrete; added a second airport rectangle at local X/Z `(-25.5, 8.5)`–`(-19, 20)`, adjoining the apron and gravel patch without covering the gravel. This is staged and needs in-game review.
- After the user reported longer vehicles extending beyond the garage front, moved both `$VEHICLE_PARKING` anchors 5 m toward the rear (local Z `0` to `-5`) and preserved their +Z heading toward the opening. This needs an in-game fit and pathing check with longer vehicles.

**Stage 12.1 Large variant source implementation — 6 November 2026**

- Implemented the accepted Large configuration: 20 individually spaced parking entries (16 covered and 4 open-air), two loading/unloading entries, one central road connector, native asphalt court, 30%-above-Medium construction coefficients and decorative containers outside the yard routes.
- Added the editable Blender source and generated OBJ/MTL/preview, a ModelViewer preparation script, the Large Workshop staging script, diagnostics-stage integration, and automatic descriptor recognition for `9100000014/EarthworksDevelopmentFacilityLarge`.
- User reviewed the generated building and said it looked far from the accepted mockup. Revised the source geometry to make both framed garage wings and the open U court easier to recognize, articulate the rear hall and dispatch office, and add preview-only native asphalt/parking markings. Kept preview ground and stripes out of the exported OBJ; native areas remain in the Workshop config. This is a design revision, not a Stage 12.1 acceptance. ModelViewer conversion and in-game review remain outstanding.
- User then asked to scratch the generated model approach and return to the original mockup's design for a five-view review. Created `docs/mockups/STAGE12_FACILITY_LARGE_ANGLE_CONCEPT.png` with front, rear, both side perspectives, and top-down layout. The user has not accepted this concept sheet yet.
- Revised the concept sheet per follow-up: container groups are now aligned parallel to the outer garage wall and the small detached corner building has been removed in all five views.
- The user then requested a new 3D model that stays close to this design. Rebuilt the Large generator around the reference: continuous rear service hall, centered projecting dispatch office, two flanking loading doors, inward-facing shed wings, a clear U-shaped central court, garage doors on the wing end faces, and two containers aligned along the exterior wall. Removed the detached annex and decorative tank.
- Regenerated the editable Blender scene, OBJ/MTL and render preview. Preview-only asphalt, driveway and parking lines are still excluded from the exported mesh; native building metadata owns those surfaces and parking slots. This is a visual-source deliverable only: it has not been imported into ModelViewer, converted to NMF, staged or tested in game. The generated model remains WIP pending user review.

**Stage 12.1 Large model dimension revision — 6 November 2026**

- Compared the five-view render set against the accepted concept sheet. The prior model's U wings and courtyard were too shallow front-to-back. Extended both side wings to approximately 59.5 m, added matching roof/support spacing, and deepened the open central yard while preserving the rear service hall, dispatch office, 20-stall arrangement (16 covered, 4 open-air), containers and two loading positions.
- The revised structural footprint is approximately 91 m wide by 75 m deep, close to the top-down concept proportions. The native asphalt court is approximately 92 m by 94 m, including the larger forecourt and road approach. Parking coordinates and the road connector were moved to the new open-end edge; the loading stations remain at the rear hall.
- Regenerated the Blender source, OBJ/MTL, main preview and five review angles. The rendered structure's proportions now align more closely with the concept. This is still a source/model review only: the OBJ has not been converted to NMF or staged, and no in-game placement/pathing check has been run. The user must approve the proportions before ModelViewer conversion.

**Stage 12.1 Large rear-hall proportion adjustment — 6 November 2026**

- The user said the main building still looked too wide relative to the side wings. Shortened the rear service hall from 90 m to 74 m and moved both side wings inward while preserving their 17 m bay depth and 59.5 m run. This reduces the hall-to-wing length ratio from about 1.51 to 1.24, close to the reference proportions.
- Repositioned the two loading doors, roof vents, rear windows, wing roof ridges, and containers to fit the narrower arrangement. Narrowed the asphalt court from 92 m to 75 m and moved each row of ten vehicle slots to the center of its bay; the road connector and longitudinal extent remain unchanged.
- Regenerated the Blender scene, OBJ/MTL, preview, and five review angles. This remains a source-model review only; no ModelViewer conversion, staging, or in-game check was performed.

**Stage 12.1 Large central second storey — 6 November 2026**

- At the user's request, raised the center of the rear service building to a second storey above the dispatch section. Kept the two side wings at one storey and retained the existing loading doors, dispatch entrance, yard, parking layout and road access.
- Split the rear roof into two low side roofs and a higher center roof. Added upper-level front and rear windows so the extra floor reads clearly from the yard and back views.
- The revised model is still pending user review and ModelViewer conversion; no game placement test was run.

**Stage 12.1 Large road connector side adjustment — 6 November 2026**

- After the user approved the model, they reported that the Large facility's road access was on the opposite side from what they wanted.
- Moved the centered `$CONNECTION_ROAD` from local Z `-61` to `+61`, and its outward endpoint from `-71` to `+71`. This moves the connector to the opposite end while retaining its centered X position and outward direction. The NMF/model geometry is unchanged.
- Restage and check a newly placed Large facility in game. Confirm the connector is on the intended side and vehicles can still enter the yard. No in-game verification has been performed.

**Stage 12.1 Large parking orientation and approach-side revision — 6 November 2026**

- The user reported that all Large parking positions were rotated incorrectly and that the four open-air stalls were on the wrong side. They selected the U opening / road-approach end for the open-air positions.
- Rotated each `$VEHICLE_PARKING` segment 90 degrees from the local Z axis to the X axis, pointing left-side positions toward +X and right-side positions toward -X (inward toward the yard).
- Moved the four uncovered positions from Z `-54/-47` to Z `47/54`, keeping the sixteen covered positions in their existing central range. Moved the 94 m asphalt court to Z `-33..61` so it covers the revised yard and approach; the road connector remains at Z `61` and points outward to `71`.
- Restage and verify all twenty slots, open-air placement, connector side, inward orientation, vehicle access and asphalt coverage on a newly placed Large facility. No in-game check has been performed.

**Stage 12.1 Large garage parking correction — 6 November 2026**

- The user supplied an in-game screenshot showing two vehicle outlines per side on the main-building roof and vacant positions inside the garage wings.
- The user directed that all twenty stalls belong in the garage wings. This supersedes the earlier 16-covered/4-open-air layout and D98's open-air placement.
- Replaced the four roof positions at Z `47/54` with additional covered positions evenly distributed along the existing garage rows. The resulting config has ten inward-facing stalls per wing. The model mesh, asphalt bounds, road access and loading stations remain unchanged.
- Restage and check a newly placed Large facility. Confirm the two-per-side roof positions are gone, all stalls are inside the garage wings, and vehicles do not overlap. No in-game check has been performed.

**Stage 12.1 Large parking-axis correction — 6 November 2026**

- The user reported that the previous all-garage revision made the problem worse: three vehicles per side appeared on the main service building.
- Inspection of the Blender source showed the covered garage centers at Blender Y `-33,-26,-19,-12,-5,2,9,16`, while the config's game Z axis runs in the opposite longitudinal direction. The earlier config copied the sign directly, placing negative-Z stalls over the rear service block.
- Restored the agreed 16-covered/4-open-air split. The eight covered positions per wing now use game Z `-16,-9,-2,5,12,19,26,33`; the four open-air positions at the U opening use Z `47,54` on both sides. Vehicle headings and model geometry are unchanged.
- Restage and ask the user to place a fresh Large facility. Confirm eight covered positions per wing, four open-air positions at the opening, and no positions on the main service building. No in-game test was run.

**Stage 12.1 Large loading stations and road direction — 6 November 2026**

- The user confirmed the parking positions are now correct and requested the two loading/unloading stations be moved into the center of the court near the main building.
- Moved both stations side by side around the court centerline at game Z `-12`, close to the main frontage. Their endpoints remain separated to prevent overlap.
- The user also reported the road connection faced the wrong way and requested a 180° reversal without moving its location. Prior testing established that the first `$CONNECTION_ROAD` coordinate anchors the access location, so `(0,0,61)` is retained and its direction endpoint changes from `(0,0,71)` to `(0,0,51)`.
- Restage and check a newly placed Large facility. Confirm both loading stations are in the intended central court position, clear of the main building/stairs and parking, and that the road snap point is unchanged while its direction is reversed. No in-game test was run.

The user clarified that the requested label is the full title shown in the native building window header (for example, “Mormorsk Earthworks Facility (Large)”), not the custom instance-name field alone. Build 0.14.14-native-facility-titles now displays a custom instance name when one exists; otherwise it combines the building's associated city name with its configured facility name. The row retains the native building ID. The prior 0.14.13 reading exposed only the optional custom-name field and therefore did not meet this request. The new build is staged for user review; no in-game check was run by the agent.

**Facility table reads the stored building name — 7 November 2026**

The user clarified that the table should read the name from the building rather than construct one. The stored instance name is the UTF-16 field at building +0x114, documented in the pinned RepublicMP source. The table now displays only this field, without composing a city/type label or deriving a substitute from the asset name. Empty instance names display Name unavailable. The native default title visible in the game building header is not yet confirmed to be stored on the building; resolving that title remains open. Build 0.14.16 is prepared for user review; no in-game test was run by the agent.

**Facility name refresh control — 7 November 2026**

Added a manual **Refresh** button beside the Facilities filters/count. It queues a game-thread refresh that invalidates the one-second facility scan and rereads the native instance-name field for each recognized facility, then refreshes machine readings. It does not construct the location/type title. If an unrenamed building still reads Building ##, that value is what the native instance-name field currently provides; a refresh cannot reveal a different title unless the game stores it elsewhere. Build 0.14.17-facility-name-refresh is prepared for user review. No in-game check was run by the agent.

**Facility location/type fallback — 7 November 2026**

The user authorized composing a fallback name after repeated refreshes showed only `Building ##` for unrenamed instances. The facility table now treats that generated label as unnamed and builds the fallback from the linked city name (`building +0x108` → city `+0x10`) plus the recognized facility type. A non-generic user rename remains unchanged. If the city cannot be read, the row falls back to the facility type. Build 0.14.18-facility-name-fallback is prepared for user review; no in-game test was run by the agent.

**Shorter facility fallback label — 7 November 2026**

The user requested a narrower fallback label. The generated label now reads `<Location> Facility (<Size>)`, omitting “Earthworks” while preserving the size and user-renamed names. Build 0.14.19-short-facility-label is prepared for user review; no in-game test was run by the agent.

The user accepted the facility UI. Facility assignment UI work is accepted for this stage; no additional in-game checks were requested.

**Stage 13 selected point-to-ground indicator — 7 November 2026**
- Corrected the previous interpretation: only selected Site points should show height indicators. Each selected point now draws a high-contrast cut/fill-colored line from its planned height down to sampled ground, with a ground endpoint marker. The indicator is foreground-drawn so the terrain does not hide it. Shift-click toggles selection, including deselection; when selection is empty the height controls are disabled.
- Build and staging are pending; this visual change needs user in-game review.

**Launcher visibility outside active republic — 8 November 2026**
- The Earthworks launcher button is now created only while the runtime reports a loaded world. Its cached hit-test rectangle is cleared in menus/loading states so it cannot intercept clicks there.
- Build and staging pending; confirm the button is hidden in the main menu/loading screens and appears after a world becomes ready.

**Separate Site point selection from dragging — 8 November 2026**
- This prior behavior required a separate press to drag a newly selected point. It is superseded by the 250 ms same-press debounce below: short clicks still only select; a held press can drag after the delay.
- The earlier build/staging note is historical; see the current entry below.

**Free-draw close by clicking near the first point — 8 November 2026**
- Free draw now finishes the polygon when the player clicks within 5 m of its first point, provided at least three vertices have been placed. With fewer vertices, the click is rejected with guidance; it is never added as a duplicate point. The explicit Finish shape control remains available, and Square/Rectangle modes are unchanged.
- Clicking the first point's visible handle is routed to the same close action during an unfinished Free draw. In all other contexts it retains normal selection behavior.
- Build and staging succeeded as `0.16.10-free-draw-close-on-first-handle`; the diagnostic RML preset was refreshed. No in-game check was run. User should verify both auto-close paths and normal vertex placement outside the 5 m radius.

**Insert Site points directly on edges — 8 November 2026**
- Hovering within 12 screen pixels of an editable Site edge shows a muted plus-point at the nearest valid location. Clicking the edge inserts a vertex at that location and selects it. The insertion stays at least 5 m from either endpoint; existing footprint validation and terrain-review rules are retained.
- Build and staging pending; verify preview placement, insertion location, and rejection near endpoints in-game.

**Debounced drag on first Site point selection — 8 November 2026**
- A newly selected, unmodified point handle now becomes a drag candidate on that same press, but movement is ignored for the first 250 ms. A short click selects without moving; holding and dragging after the debounce allows movement. A point already singly selected remains immediately draggable, and Shift-click selection does not initiate a drag.
- Build and staging succeeded as `0.16.12-site-point-select-debounce`; the diagnostic RML preset was refreshed. No in-game check was run. Verify short clicks, a held drag after 250 ms, an already-selected drag, and Shift-click behavior in-game.

**Stage 13 progress indicator fix — 7 November 2026**
- Replaced the Site progress denominator based on coarse UI cut/fill estimates with a starting-work volume measured across the native terrain grid when the Site starts. Accumulated terrain changes now divide by that stable baseline, including sites where the coarse planner estimate is zero. The denominator is saved with the Site; schema 8 reads schema 7 plans and initializes old records lazily when they run again.
- Progress text now shows tenths of a percent.
- Build and staging succeeded as version `0.16.1-stage13-progress`, plugin ID `tesmio.earthworksplanning.0.16.1.stage13.progress.97d73815`, DLL SHA-256 `97D73815A14B930F5181A4DF647B909DF4BA62601116AA37F5260348C47F7B01`. No test executables or game were run; user verification instructions are in `STAGE13_TESTING.md`.

**Stage 13 Free draw click-routing diagnosis — 8 November 2026**
- Reviewed the user's 0.16.21 RML runtime logs. Map clicks were often rejected because `nativeUi=1`, even when the pointer was over the world and outside Earthworks UI; accepted clicks were delivered as Pick actions and appended vertices. This isolates the current failure to native UI occlusion classification rather than point creation.
- Added 0.16.22 diagnostics that record the number of captured native UI rectangles, the first matched rectangle index, and its screen-space bounds. This evidence should identify which captured rectangle falsely covers the map before we narrow the occlusion guard.
- Build and staging are pending. No game interaction or user-facing in-game test was performed. The next check is to reproduce one missed Free draw click and share its `earthworks draw-click route` line from the RML runtime log; use the bounds to identify the offending captured rectangle.
**Stage 13 Free draw cursor-occlusion fix — 8 November 2026**
- The user's 0.16.22 log showed that native UI rectangle 75 was a 32×32 rectangle tracking the pointer within 2 px. This is the in-game cursor sprite, falsely classified as an occluding panel; most map clicks consequently had `nativeUi=1`, with `mapPick=0`.
- Build 0.16.23 ignores only a matching cursor-sized rectangle during occlusion checks. Other native UI rectangles remain click blockers. The route diagnostic now records `cursorRectIgnored`.
- Build and staging are pending. No in-game test was performed. Ask the user to test ordinary Free draw points and verify clicks on native UI are still blocked.

**Stage 13 all-point height adjustment — 8 November 2026**
- Height adjustment buttons now detect Shift and apply their relative delta to all Site vertices. The current selection remains unchanged; height entry and sampling continue to affect selected vertices only. Ctrl remains the 10 m step and combines with Shift.
- The height info button explains the new modifier behavior. Build and staging are pending; no in-game test was performed. User verification is in `STAGE13_TESTING.md`.

- **Stage 13 safe-grade checks — build 0.16.25-site-safe-angle (8 November 2026):** Added optional Safe Road angle (12% maximum grade) and Safe Angle (about 20 m rise over 33 m horizontal run, approximately 60.6% grade) settings, both off by default, with adjacent info buttons. This initial terrain threshold did not match D108 and was corrected in build 0.16.26. The checks calculate the maximum gradient magnitude over the saved polygon triangulation and block draft saving when an enabled limit is exceeded. Settings persist in companion schema 9; versions 5–8 load with both options off. x64 plugin build and Tesmio export verification succeeded; DLL staged in the isolated RML development runtime. `git diff --check` passed. No automated tests were run and the game was not launched; in-game confirmation remains with the user.

- **Safe-grade unit correction — build 0.16.26-safe-angle-units (8 November 2026):** Review of D107/D108 found the first Stage 13 implementation had used the earlier 20 m / 33 m observation (~31.2°) for Safe Angle, while the accepted decision D108 specifies 37°. Corrected Safe Angle to 37° = 75.36% grade; Safe Road angle remains 12% = 6.84°. The decision record and both in-game info buttons now give the paired units. Conversion is grade-percent = `100 × tan(degrees)` and degrees = `atan(grade-percent / 100)`. Plugin rebuilt and staged; no automated or in-game tests were run.
- **Safe angles selector — build 0.16.27-safe-angles-selector (8 November 2026):** Replaced the two Site safety checkboxes with a single selector (`None`, `Roads`, `Vanilla`) and one adjacent info button. The existing thresholds are unchanged: Roads = 12% / 6.84°; Vanilla = 37° / 75.36%. Companion save schema 10 stores the selector; schema 9 migrates the old flags, preferring Roads if both were enabled. x64 plugin build and RML development-runtime staging succeeded. No automated or in-game tests were run; in-game confirmation remains with the user.

- **Road safe-grade adjustment — build 0.16.28-road-safe-grade-16 (8 November 2026):** Raised the Earthworks Safe angles **Roads** threshold from 12% / 6.84° to 16% / 9.09°, updated the player-facing explanation, validation message, and decision record. This is an Earthworks planning limit, not a verified engine-enforced road limit. Build and RML development-runtime staging succeeded; no in-game test was run.
- **Cut/fill estimate sampling fix — build 0.16.29-site-volume-estimates (8 November 2026):** Replaced whole-cell corner integration with four interior subcell samples per planning-grid cell, counting only samples inside the Site polygon. This avoids discarding an entire cell when one corner lies outside an irregular or narrow footprint. The editor now displays one decimal place to avoid rounding small nonzero volumes to `0`. x64 plugin build and RML development-runtime staging succeeded; no automated test or game launch was performed. User verification steps are in `STAGE13_TESTING.md`.
- **Site markers under native game UI — build 0.16.30-site-points-under-game-ui (8 November 2026):** Moved Site point handles and selected point-to-ground links from ImGui's foreground draw list into the existing game-native underlay pass. The game now draws native menus/panels afterward, so their text and controls remain visually in front of Earthworks markers. Point hit-target rectangles remain in the overlay input path and are unchanged. Build and RML development-runtime staging succeeded; no game launch or in-game check was performed.
- **Site point marker appearance — build 0.16.31-site-point-marker-rendering (8 November 2026):** Replaced tiny circles assembled from many individually textured C3D line segments with simple outlined plus markers. This avoids the segmented/striped appearance at the small on-screen size while retaining the primary/secondary/unselected colors and the under-native-UI draw order. Build and RML development-runtime staging succeeded; no in-game check was performed.
- **Live cut/fill estimates — build 0.16.32-live-site-cut-fill (8 November 2026):** For an existing Site open in the editor, the cut/fill estimate now samples the current terrain against its saved target every 500 ms. It therefore represents estimated remaining work and changes as terrain is modified; new drafts continue to compare against their sampled original ground. The calculation uses the same two-by-two subcell sampling and polygon coverage as the static estimate. Build and RML development-runtime staging succeeded; no automated tests were run and the game was not launched. Stage 13 remains pending user review.
- **Progress rebase after Site review — build 0.16.33-review-progress-rebase (8 November 2026):** When a partly completed Site is edited and reviewed before resuming, measure work remaining from the current terrain to its revised target. Rebuild the progress denominator as estimated completed work plus newly measured remaining work, retaining the completed-work credit. This allows progress to decrease when scope grows or increase when scope shrinks; a revised target already met completes immediately. Legacy saves without a stored denominator infer completed work from their existing percentage and measured remainder. The x64 plugin build and isolated RML staging succeeded; SHA-256: `98EE35F7B1ED333D02284BB15315E4AD2EAFC5225856A62C3237B87E3A9EBA4E`. No automated tests were run and the game was not launched. In-game verification remains with the user.
- **Always-visible point-to-ground guides — build 0.16.34-site-point-ground-guides (8 November 2026):** Draw the site point-to-ground guide for every vertex while its editor is open, regardless of selection state or whether the polygon is complete. Guides remain in the native terrain-underlay pass so native UI is still drawn over them. The x64 plugin build and isolated RML staging succeeded; SHA-256: `1C44F99D21F77E1ECD06B2CDACA63A9AF95F2A350B3A6023B5997C90B4FDE7B3`. No automated tests or in-game checks were run; verify both drafts and saved Sites in-game.
- **Live cut/fill alignment with completion — build 0.16.35-live-volume-completion-alignment (8 November 2026):** The editor previously estimated live cut/fill using a coarse two-by-two sample grid, while execution and completion use native terrain vertices. This could report large residuals after a Site was marked Completed. Live estimates now use the same native vertices, target interpolation, cell-area volume, and height tolerance as the executor's completion check. Cut and fill can still change independently during work if terrain changes shift residuals from one direction to the other; after Completed, both should be zero within that same tolerance. The x64 plugin build and isolated RML staging succeeded; SHA-256: `D17FC4E4248AE13842A3D894152A4CC35D53A179C3B5F23EC80E3CBC5AA8F97C`. No in-game check was performed.
- **Assigned capacity and Site time estimate — build 0.16.36-site-capacity-duration-estimate (8 November 2026):** The Site editor now shows total current eligible-machine capacity from the assigned facilities in m3 per in-game day, using D45's existing provisional 10 m3/simulation-hour/rate-unit conversion. A Running Site estimates its remaining time from its currently allocated machines; other states estimate at full assigned capacity. The estimate refreshes with the live terrain-volume and facility-capacity readings and notes that shared work or changing availability can alter it. No new terrain or save fields were added. The x64 plugin build and isolated RML staging succeeded; SHA-256: `8E2BBCDB9199E486AC389B27FD73748C7D6389C91261E5FBB78163F7318702BB`. No automated tests were run and the game was not launched; in-game verification remains with the user.
- **Calendar-time conversion correction — build 0.16.37-calendar-time-estimate-fix (8 November 2026):** The previous clock conversion multiplied the raw `timeIntoDay` value by 24 and the forecast assumed 24 hours per calendar day. The local game binary matches the recorded baseline, and the reverse-engineered calendar field is 0..60 with rollover at 60. Execution now uses `(year * 366 + day) * 60 + timeIntoDay`; capacity forecasts use 60 simulation hours per calendar day. At D45's provisional 10 m3/hour/rate-unit, one reference-rate machine forecasts about 600 m3 per calendar day. This explains how a 22-day estimate could finish in under half a calendar day: the prior runner credited 24 simulation hours for each of the 60 native clock units per date, yielding up to 1,440 rate-hours per calendar day. The x64 plugin build and isolated RML staging succeeded; SHA-256: `77CDDF6DAD390C465C65BE13738F374AA0ED01A75D74B2B99E947B0D549EC78D`. No in-game test was performed; verify the forecast and runtime against a controlled Site.
- **Launcher position and cursor visibility — build 0.16.38-bottom-left-launcher-cursor (8 November 2026):** Moved the Earthworks launcher to the lower-left viewport, right of the left game menu and above the bottom toolbar. Cursor hit-testing now includes the launcher, and the in-game cursor art is drawn over it while the system cursor is hidden in the same way as over the Earthworks panels. x64 plugin build and isolated RML staging succeeded; SHA-256: `08A4C37C00A0185E87AF4389E3721C3134C4BC0F2DE8AA2DB21E1F779BA5C172`. No game test was run; user verification should confirm the button is visible during play, opens/closes the panel, and the cursor remains visible while hovering and clicking it.
- **Vehicle construction-skill diagnostic — build 0.16.39-construction-skill-diagnostic (8 November 2026):** Research in installed vehicle scripts found separate native configuration tokens for bulldozer skill (`$SKILL_CONSTRUCTION_BULLDOZER`) and excavator groundworks (`$SKILL_CONSTRUCTION_GROUNDWORKS`), with stock examples ranging from 9 to 58. The Developer inspector's explicit log snapshot now reads and reports those values for vanilla vehicle folders matching the runtime internal type name. This is source-file diagnostic only; it does not modify productivity or imply the skills map linearly to terrain volume. Modded vehicle definitions and live UI agreement remain to be verified. x64 plugin build and isolated RML staging succeeded; SHA-256: `30615AAB0A2BDD6DBFD6EAA3B806347CEA2174CBE9ADA8EFA31E4E36E2757133`. No game test was run. See `PRODUCTIVITY_SKILL_DIAGNOSTIC.md` for user instructions.

### Displayed Speed/Level productivity source — 12 November 2026

- Changed machine rate inputs to match the Speed/Level value displayed by the game's vehicle panel. Bulldozers use `$SKILL_CONSTRUCTION_BULLDOZER`; excavators use `$SKILL_GRAVELMINING`. The separate excavator `$SKILL_CONSTRUCTION_GROUNDWORKS` value remains diagnostic only.
- The confirmed snapshot gives the M-III P 1.5 level 21 and the Stalinets S-65 level 25. The initial `/3` mapping was superseded by direct Speed/Level scaling: 350 m³/day per point at 1×, or 7,350 m³/day and 8,750 m³/day respectively.
- Updated the player-facing capacity tooltip and diagnostic documentation. Build and in-game verification are pending; the game was not launched.
- **Developer-only inspector build access — 8 November 2026:** The default `windows-x64` preset omits the technical Developer tab, so the earlier diagnostic build did not expose the inspector in-game. Added `-DeveloperUI` switches to the build and staging scripts to use the isolated `windows-x64-developer-ui` preset and Earthworks Development runtime, without affecting the normal build or subscribed RML configuration. The Developer UI build succeeded and was staged; SHA-256: `5F912B7F934F109E42E7C701CF0DC16D6E3DC6AB4439636ACFC6FF56E79CE248`. Game not launched. User can open the inspector at Earthworks → Developer after starting `launch-prototype.cmd`; instructions are in `PRODUCTIVITY_SKILL_DIAGNOSTIC.md`.
- **Developer launcher staging correction — 8 November 2026:** The user's latest session log showed RML actually loaded the regular plugin (`...30615aab`); the Developer tab therefore could not appear. The prototype launcher was restaging the normal preset unless an argument was passed. Changed `launch-prototype.cmd` to always stage the developer-only preset in the isolated profile. Current staged manifest and playlist both reference the developer DLL (`...5f912b7f`), whose compile commands define `EARTHWORKS_DEVELOPER_UI=1`. No game launched; after closing any old launcher/game session, run `launch-prototype.cmd` again. The tab is in the Earthworks panel's tab bar next to **Projects and Sites**.
- **Unresolved facility assignment recovery — build 0.16.41-facility-assignment-warning-ok-cleanup (9 November 2026):** After a successful companion-state load, the first complete facility reconciliation shows the warning when saved facility links remain unresolved. **OK** removes only unresolved facility IDs and matching identity anchors from the saved companion file. The X dismisses the warning without cleanup. Valid facility links, Projects, and Sites remain. The write uses the existing temporary-file/flush/replace path; on failure the warning stays open and saved data stays unchanged. The x64 Developer UI build and isolated RML staging succeeded; SHA-256: `EE23874119FAFD79D1EB35E3B7855AD223D82C83E54AF89B026BD2BC7E4DED49`. No game was launched; use `STAGE13_TESTING.md` for player verification.
- **Winter wireframe colors — build 0.16.42-winter-wireframe-mode (10 November 2026):** Added a **Winter Mode** checkbox to the Projects and Sites tab. It changes game-native wireframe colors, cut/fill shading, status outlines, and point markers to a darker high-contrast palette. The mode is off by default and changes no terrain, Site data, or project state. The Developer UI x64 build and isolated RML staging succeeded; SHA-256: `70103AE7FE28B3520D9F08C3B3859685CDDBADE5A2C9A75728078C84B21F8765`. `git diff --check` passed. No automated tests were run and the game was not launched. Follow the in-game check in `STAGE13_TESTING.md`.
- **Persistent Site editor validation — build 0.16.43-site-editor-validation (10 November 2026):** Route Site draft and saved-Site validation failures, plus Start/Resume/Review and asynchronous terrain/facility failures, into persistent messages keyed to the affected Site. Show red wrapped text in that Site's editor. Blocked Start/Resume controls also show wrapped facility guidance. Reopening an unchanged draft preserves its message; correcting it, discarding it, retrying successfully, or removing the Site clears the message. Keep table actions from opening the editor; opening the affected Site reveals its stored error. This changes feedback only. The x64 Developer UI build and isolated RML staging succeeded; SHA-256: `2BCB34BCE1D1BE6127374EE24E007357E2165562D61061E4196639D110928917`. `git diff --check` passed. No automated tests were run and the game was not launched. Follow the in-game check in `STAGE13_TESTING.md`.
- **FIFO Site scheduling — build 0.16.44-fifo-site-scheduling (10 November 2026):** Updated the scheduler to give the full available machine pool to the highest-priority eligible started Site in a named Project. Lower-priority started Sites wait until it completes. Paused and review-blocked Sites remain skipped, and Sites still require explicit Start. This supersedes D46's concurrent allocation among Sites; multiple facilities remain pooled within their assigned named Project. The x64 Developer UI build succeeded and all three Tesmio entry points were verified; DLL SHA-256: `80BC84729EFCC0CBB2DBB1B72ABED584E22AD3B8460BE17A75F029BB21D3648B`. `git diff --check` passed. No in-game checks were run by the agent. Use [Stage 9 FIFO checks](STAGE9_TESTING.md) for player review.
- **Shift-drag Site repositioning — build 0.16.45-shift-drag-site-reposition (10 November 2026):** Added Shift-click-and-drag inside an editable Site's wireframe to move the complete footprint. The live preview moves every point by one horizontal offset and retains each target height. Point-handle Shift-click selection and normal edge-click insertion keep their existing behavior; Shift-drag on the perimeter moves the Site, while a normal edge click adds a point. Invalid, overlapping, or out-of-bounds moves are rejected by the existing Site edit validation; successful moves resample ground, and active work pauses and requires terrain review. The x64 Developer UI build succeeded and all three Tesmio entry points were verified; DLL SHA-256: `B061C28F75383565BE1B900B2F97D08D42360FBEEBCA74CB2AF63134309F15B3`. `git diff --check` passed. No automated tests or in-game checks were run by the agent; player checks are in `STAGE13_TESTING.md`.
- **Project-scoped Site overlap — build 0.16.46-project-scoped-site-overlap (10 November 2026):** Allow overlapping Sites inside one named Project. Keep overlap rejection for unfinished Sites in different named Projects during draft validation and geometry edits. Completed and cancelled Sites keep the existing behavior and do not reserve their former footprints. The x64 Developer UI build succeeded and all three Tesmio entry points were verified; DLL SHA-256: `343A9095E0A3FE332BC39879F54A9C7C827598818359D7D6C9FB60F3D600FB10`. `git diff --check` passed. No automated tests or in-game checks were run by the agent; user checks are in `STAGE13_TESTING.md`.
- **Brighter Winter Mode colors — build 0.16.47-winter-warm-colors (10 November 2026):** Replaced Winter Mode's dark blue and muted colors with brighter yellow and orange tones across fill/cut shading, Site outlines, point markers, and insertion guides. The normal palette and Site behavior remain unchanged. The x64 Developer UI build succeeded; DLL SHA-256: `59A0F98D07C916355EEA433D6277576BE09BD43F60D8D21E24557903C0D78485`. `git diff --check` passed. No automated tests or in-game checks were run; player verification steps are in `STAGE13_TESTING.md`.
- **Completed Site restart and X-only deletion — 10 November 2026:** Changed the completed Site Work action to **Restart**. Restart samples the current terrain as the new baseline, keeps the saved shape and target heights, resets progress, and starts when facility and terrain checks pass. If no work remains, the Site stays completed. The X button now cancels unfinished Sites and deletes completed or cancelled Sites. Removed the bulk completed-Site deletion action. Project deletion now requires an empty Site list, so it cannot delete Site records indirectly. The Developer UI x64 build succeeded and verified the Tesmio exports; DLL SHA-256: `57E530B8E4FC3A03FE7D5B18260A3F02903162B96F1E351D1AF9AB78D08663A4`. `git diff --check` passed. No automated tests or in-game checks were run. Player steps are in `STAGE13_TESTING.md`.
- **Live Site point-drag preview — 10 November 2026:** Publish the moving point's preview to the terrain underlay during mouse movement, so the wireframe updates before the final release action. Point drags take priority over a pending whole-Site preview. The Developer UI x64 build succeeded and verified the Tesmio exports; DLL SHA-256: `4775097A54650982F7AF4F6D267E578962615826B235C37810977764D139C19E`. `git diff --check` passed. No automated tests or in-game checks were run. Player steps are in `STAGE13_TESTING.md`.
- **Cancelled Site restart — 10 November 2026:** The Work action now offers **Restart** for both Completed and Cancelled Sites. Restart resamples current terrain, preserves the saved shape and target heights, resets progress, and begins only when facility and terrain checks pass. Failure messages preserve the actual prior status. The X button remains the delete action for Cancelled Sites. The x64 Developer UI build succeeded and verified the Tesmio exports; DLL SHA-256: `239D783666E42BFD24A13BCAAA24B4504168E14040A24C27DCF73FE13265A0C4`. `git diff --check` passed. No in-game test was run; player verification steps are in `STAGE13_TESTING.md`.
- **Remove the Cancelled Site state — build 0.16.47 (10 November 2026):** Removed Cancelled from the Site state machine. Pause retains unfinished work and progress. The Site-list X button now opens a confirmation dialog and deletes the Site only after confirmation, regardless of status; terrain changes remain in place. Completed Sites retain Restart. Schema 12 maps legacy status 5 (Cancelled) to Paused and legacy status 6 (Waiting) to Waiting. The x64 Developer UI build succeeded and verified the Tesmio exports; DLL SHA-256: `B17B4C3162B802E0D492865C9A0F29C594FEAA3A00BF877D43E355401ECEAC47`. `git diff --check` passed. No automated or in-game tests were run. Use the updated [Stage 13 checks](STAGE13_TESTING.md) for player verification.
- **Per-Site and Project-wide visibility — build 0.16.48-site-visibility (10 November 2026):** Added a **Hide/Show** button to each Site row and a **Hide Project Sites/Show Project Sites** button beside **New Site**. Hidden Sites do not draw terrain wireframes, outlines, point handles, or ground guides, and map clicks cannot select them. Their saved records, work state, and progress continue. Save schema 13 stores visibility; schemas 5–12 default to visible. The x64 Developer UI build succeeded, verified the Tesmio exports, and was staged in the isolated RML development runtime. DLL SHA-256: `22A9672DB4ED8E48E7DA6E71C1E4EE00752B9290C0ABE6B4C86DE38C0C4C8136`. `git diff --check` passed. No automated or in-game tests were run by the agent. The user-run checks are in [Stage 13 testing](STAGE13_TESTING.md); acceptance is pending.
- **Completed Sites move to the bottom — build 0.16.49-completed-sites-bottom (10 November 2026):** On completion, move the Site entry to the end of its own Project's saved order. Apply this to terrain-run completion, completion during Review, and immediate completion when Start or Restart finds no remaining work. Other Sites keep their relative order, so FIFO priority among unfinished Sites remains unchanged. The new order is saved with the next native save. The x64 Developer UI build succeeded and all three Tesmio entry points were verified and staged in the isolated RML development runtime. DLL SHA-256: `B89312BA84C1B321BF3E17247C8F5D91C0BB79E2C93BF2C7CE6F6C0339398298`. `git diff --check` passed. No in-game checks were run by the agent; player verification steps are in [Stage 13 testing](STAGE13_TESTING.md).
- **Native Site row icons — build 0.16.50-site-row-native-icons (10 November 2026):** Replaced text Hide/Show controls with the game's view and view-cancel eye icons. Replaced text up/down priority controls with the game's sort-up and sort-down icons. No new tooltips were added. If either visibility icon is unavailable, the table falls back to a **Hide** header and row checkboxes; priority controls fall back to text arrows if their icons are unavailable. The x64 Developer UI build succeeded, the Tesmio exports were verified, and the plugin was staged in the isolated RML development runtime. DLL SHA-256: `DBC5E78781832BE282E0E8110F42F6DF93D752715A64715A3F6E353FACA7AD06`. `git diff --check` passed. No in-game checks were run by the agent; use the user steps in [Stage 13 testing](STAGE13_TESTING.md).
- **Site table column sizing — build 0.16.51-site-table-column-sizing (10 November 2026):** Sized **Priority** to its header, reduced the two priority icons, increased the **Work** column's stretch share, and compacted the visibility column to match the delete and rename icon columns. The visibility fallback retains width for the **Hide** header and checkbox. The x64 Developer UI build succeeded, Tesmio exports were verified, and the plugin was staged in the isolated RML development runtime. DLL SHA-256: `3C274D3F2584D74C117D1518BDECA6DA9091BBD1EB0F3422B229BAD3952A17CB`. `git diff --check` passed. No in-game checks were run; user verification steps are in [Stage 13 testing](STAGE13_TESTING.md).
- **Visibility state icon — build 0.16.52-visibility-state-icon (10 November 2026):** Changed the per-Site eye icon to represent current state: open eye means visible, eye with X means hidden. Clicking still toggles visibility. The x64 Developer UI build succeeded, Tesmio exports were verified, and the plugin was staged in the isolated RML development runtime. DLL SHA-256: `D747A7CFCD8C4BDB809282E7ADD71B07F2A67C03935B06866C1C45F013B098DA`. `git diff --check` passed. No in-game checks were run; see [Stage 13 testing](STAGE13_TESTING.md).
- **Priority button hit targets — build 0.16.53-priority-button-hit-target (10 November 2026):** Kept the native sort icons and increased each control's invisible click target to 24 × 28 px. Sized **Priority** to fit both targets and its header. The x64 Developer UI build succeeded, Tesmio exports were verified, and the plugin was staged in the isolated RML development runtime. DLL SHA-256: `806FAD48467FA2D8396F497265B46E6822FE1444BF8B809714109EB8537D8284`. `git diff --check` passed. Reorder behavior still needs player confirmation; see [Stage 13 testing](STAGE13_TESTING.md). No game test was run by the agent.
- **Clean Site name column — build 0.16.54-clean-site-name-column (10 November 2026):** Removed status and hidden-state suffixes from the first Site column, leaving the Site name. The Work control continues to show the action for the Site's state. The x64 Developer UI build succeeded, Tesmio exports were verified, and the plugin was staged in the isolated RML development runtime. DLL SHA-256: `F9D29F9E717A12178161A2ED1B86448F8C3B027ED449C9D430CC80578FC15688`. `git diff --check` passed. No game test was run by the agent.
- **Site status icon column — build 0.16.55-site-status-icons (10 November 2026):** Added a dedicated Status column after Site. Queued/Waiting use the native clock, Completed uses the native check, and Sites requiring terrain review use the native warning icon. Running, Paused, and Draft use compact play, pause, and draft symbols; missing native status assets have matching drawn fallbacks. Review status takes precedence. No tooltips were added. The x64 Developer UI build succeeded, Tesmio exports were verified, and the plugin was staged in the isolated RML development runtime. DLL SHA-256: `BF28D2491BF98687499B0D674442BAC22B3AF762E68E1029ACC445CEAB146078`. `git diff --check` passed. No in-game checks were run by the agent; player verification is pending.
- **Site table layout fit — build 0.16.56-site-table-layout-fit (10 November 2026):** Shortened **Status** to **State** and **Priority** to **Order**. Kept **Progress** fully visible, sized its column to fit the header, and sized **Work** to fit **Restart**. Site name uses the remaining width. The x64 Developer UI build succeeded, Tesmio exports were verified, and the plugin was staged in the isolated RML development runtime. DLL SHA-256: `EA628094B61F1B10DC470246E766F70B17B3342236C5E0E83F68D43CD0BE984A`. `git diff --check` passed. No in-game checks were run by the agent; player verification is pending.
- **Site table space reclamation — build 0.16.57-site-table-space-reclaim (10 November 2026):** Reduced the gap between the two **Order** controls to 2 px while retaining 24 × 28 px hit targets. Tightened the three trailing icon columns to 30 px, with 24 px icons and reduced horizontal cell padding. This gives the Site name column more width while preserving the visible **Progress** and **Work** widths. The x64 Developer UI build succeeded, Tesmio exports were verified, and RML development runtime staging succeeded. DLL SHA-256: `4414DD50E0D48D56FA23448ABE41F7990C73E25094D28E389C022A806A97D343`. `git diff --check` passed. No in-game checks were run; player verification is pending.
- **Global Earthworks settings — build 0.16.58-global-settings-site-speed (10 November 2026):** Added a gear button to the main panel header and a compact Settings panel. Moved the winter palette toggle out of Projects and Sites and renamed it **High contrast colors**. Added a globally saved construction-speed multiplier from 0.1× to 10×, default 1×. The multiplier scales Site terrain work and capacity and time estimates. Settings are stored outside republic saves at `%LOCALAPPDATA%\EarthworksPlanning\settings.ini`. The x64 Developer UI build and Tesmio export checks succeeded; the plugin was staged in the RML development runtime. DLL SHA-256: `095744DF0CEA482B78DF302A38963D6E87A39302D9C10000D522463C812C0F29`. `git diff --check` passed. No in-game checks were run. Player steps are in [SETTINGS_TESTING.md](SETTINGS_TESTING.md); acceptance is pending.
- **Launcher avoids native UI — build 0.16.59-launcher-avoids-native-ui (10 November 2026):** Replaced the fixed launcher position with per-frame placement that checks captured native UI rectangles and selects a nearby clear position. It skips the in-game cursor sprite and uses reserved HUD bands if native UI capture is unavailable. If no clear location exists, the launcher is hidden rather than drawn over a game control. The x64 Developer UI build and Tesmio export checks succeeded; the plugin was staged in the RML development runtime. DLL SHA-256: `B02E74149C090B656CDDCE2143AD715522A1F11E704A6D8ABF7640FC1B3AC7E0`. `git diff --check` passed. In-game placement checks are pending; see [LAUNCHER_TESTING.md](LAUNCHER_TESTING.md).
- **Fixed launcher behind native UI — build 0.16.60-fixed-launcher-under-native-ui (10 November 2026):** Restored the fixed lower-left position from D131. Draw the launcher button and compact bitmap label in the game's native under-UI pass, before vanilla panels, so vanilla UI covers it naturally without moving it. When a vanilla UI element overlaps the launcher, its click passes through instead of toggling Earthworks. The x64 Developer UI build and isolated RML staging succeeded; DLL SHA-256: `8AB0B0845C3C7CBC4EFA3B77CB84CAF084F62705F065A3CC4A6577B4B0ABC077`. `git diff --check` passed. In-game overlap and click checks are in [LAUNCHER_TESTING.md](LAUNCHER_TESTING.md); the game was not launched by the developer.
- **Completed Site deletion — build 0.16.61-completed-site-delete-no-confirm (10 November 2026):** The Site delete control removes a Completed Site immediately. Sites in every other state still open the existing confirmation dialog. The x64 Developer UI build and isolated RML staging succeeded; DLL SHA-256: `96C367BB2E2529B3CC86B0DB99253D182167C04E6D19703C1C0B6F4813662DE1`. `git diff --check` passed. In-game verification is pending; see [SITE_DELETE_TESTING.md](SITE_DELETE_TESTING.md). The game was not launched by the developer.

## Tesmio-primary loader migration — 11 November 2026

- **Decision:** TesmioLoader is primary; RML remains a fallback. This supersedes D01. The player-facing Earthworks behavior and native hook code did not change in this integration step.
- **Changes:** `launch-prototype.cmd` stages and opens the project-local TesmioLoader. The RML fallback remains available through `launch-rml-fallback.cmd`. The combined package includes one installer that copies the DLL and enables it in Tesmio's plugin configuration.
- **Compatibility:** Plugin loading has no executable timestamp or whole-file hash gate. Runtime hook signatures remain checked before patching.
- **Validation status:** No game launch or in-game test was performed. No loader integration claim is accepted until the user checks it in-game. Tesmio's manual plugin installation and ordinary game launch behavior follow the [official TesmioLoader README](https://github.com/MaxLegend/TesmioLoader/blob/master/README.md) and [plugin documentation](https://github.com/MaxLegend/TesmioLoader/blob/master/docs/09-plugins.md).
- **Next user check:** Install TesmioLoader in the game directory, run the package installer, then launch a disposable save and check the game and loader logs.

### Installer and loader gate cleanup — 11 November 2026

- Removed whole-executable hash rejection from the facility staging scripts and PE timestamp rejection from Tesmio staging and plugin initialization.
- The package installer now copies the plugin and enables it in `tesmioloader.ini` in one step. It does not create backups or require a force flag.
- Per-hook native signature checks remain. They prevent a detour from patching unexpected instructions; they are not a game-version gate.
- Documentation and developer instructions now describe this behavior. No build or in-game test was performed for this cleanup.

### Tesmio installer path detection — 11 November 2026

- The optional `-GameRoot` argument now defaults to automatic detection through Steam's registered library folders. If no game folder is found, the installer asks for it. An explicit path remains available as an override.
- No game installation was modified as part of this documentation and script change.

### Facility construction crane support — 12 November 2026

- **Clarification:** The requested crane is used by a construction office to build an Earthworks facility. It is not part of the finished facility's Site fleet.
- **Change:** Added one native `$COST_WORK_VEHICLE_STATION` to the brick-laying and rooftop phases for Small, Medium, and Large facilities. Groundworks remains unchanged. No vehicle filter, parking slot, Site capacity, or Site scheduling rules changed.
- **Build and checks:** Regenerated the three facility Workshop configs and the combined local playtest package. Static config inspection confirmed the station appears in the two later construction phases for each size. No in-game test was run by the agent.
- **Player check:** Use one crane in a construction office and build each facility size. Confirm the crane is used during brick-laying and rooftop phases, is not required during groundworks, and that the completed facility still exposes only its existing Earthworks Site vehicle rules. Review and adjust station placement if the crane collides with the model.

### Machine rate reduced to 250 m³/day — 12 November 2026

- **Change:** Reduced throughput from 350 to 250 m³ per in-game day for each displayed vehicle Speed/Level point. The 60 simulation-hours-per-day conversion is unchanged. The global speed multiplier continues to scale both work and forecasts.
- **Capacity examples:** At 1×, level 21 now contributes 5,250 m³/day and level 25 contributes 6,250 m³/day.
- **Build and checks:** Updated the shared productivity constant, player-facing capacity tooltip, runtime comment, and plugin version to `0.16.62-speed-level-rate-250`. The x64 plugin build and combined local package staging succeeded. DLL SHA-256: `5BDF4670F99E9A9E283B81DEC4F9D32F14E2A5F84B0F1238D46CCDBDE28F6B6D`. `git diff --check` passed. No automated tests or in-game checks were run by the agent.
- **Player check:** In a disposable save, check assigned capacity for a known level 21 or level 25 vehicle at 1×. Compare with 5,250 or 6,250 m³/day per vehicle, then set the global multiplier to 2× and confirm the displayed capacity and completion estimate scale consistently.

### Distance-based facility contribution — 12 November 2026

- **Decision:** Added a globally saved, optional distance contribution setting. Defaults are 3,500 m at 100% contribution, 5,000 m at 50%, and 10,000 m at 25%. Contribution falls linearly between the three thresholds and remains 25% beyond Far. Thresholds are positive integer metres and are normalized to Close < Medium < Far.
- **Implementation:** Apply the distance factor to each facility's machine capacity before summing assigned capacity or scheduling FIFO Site work. Distance is horizontal from facility origin to the Site polygon's area centroid. The Settings panel contains a master toggle, three integer inputs, and a short explanation button on each row. Threshold and toggle edits trigger scheduler rebalancing, including while simulation time is paused. Disabled mode preserves full contribution at every distance.
- **Build and checks:** The x64 plugin build and combined local package staging succeeded. DLL SHA-256: `867BE5D0D1C4B62C874A0DE7A8A77D6173F8038BCB3F43B832B146CFA4A573F5`. `git diff --check` passed; Git reported only existing LF-to-CRLF conversion notices. No automated or in-game tests were run by the agent.
- **Player check:** In Settings, enable distance-based contribution. Check assigned capacity with a facility within 3.5 km, then at 5 km and 10 km. Confirm the displayed contribution is 100%, 50%, and 25% at those thresholds, with gradual changes between them. Edit each threshold and verify values persist after restarting the game. With a Site paused, change a threshold and confirm its capacity estimate updates before resuming.

## Release readiness audit — 14 November 2026

- **Current candidate:** Build `0.16.63-distance-based-facility-contribution`. The recorded x64 build and combined package staging succeeded. No automated or in-game tests were run for this build. Do not treat technical packaging as player acceptance.
- **Candidate scope:** The user confirmed the Earthworks plugin, three facility sizes, named Projects, editable Sites, terrain preview/work, the 250 m³/day-per-level rate, and optional distance contribution. TesmioLoader is primary; RML is optional. Fuel storage/refuelling and terrain fuel, money, or quarried-stone accounting are excluded. D163 records this decision. Public upload remains a separate decision under D15.
- **Compatibility:** The recorded target is WRSR 1.1.1.13 / Steam build 24922914 with TesmioLoader b0.3.7 and Tesmio API 4. RML is an optional fallback. The latest Tesmio migration has no in-game acceptance. Never enable both loaders in one session.
- **Open stage acceptance:** Stage 12 facility UI is accepted and the Small model is accepted. The Medium and Large facility updates still need the checks in `STAGE12_PLAN.md` and their test guides. Stage 13 remains unaccepted for the current candidate. Stage 14 balance and candidate acceptance remain open.
- **Release blockers:** User-run checks, intended gameplay settings, operating/workload limits, clean-install/upgrade/disable review, and source/license packaging remain open. The current package is a playtest package. See [release readiness](RELEASE_READINESS.md) for the combined checklist.
- **Documentation:** Older Stage 13 instructions still refer to the project-local RML launcher. Tesmio is now primary. The status matrix and the end of `IMPLEMENTATION_PLAN.md` also contained stale status text; the matrix and immediate next action were updated during this audit. Remaining package and version inconsistencies are listed in the release checklist.
- **Next action:** Prepare one identified candidate with the release materials, then provide the user-run checklist in `RELEASE_READINESS.md`. Record the user's observations here. Do not perform in-game tests on the user's behalf.

### Version and package separation — 14 November 2026

- **Version source:** Added the root `VERSION` file. CMake uses its numeric version for the project version and generates the plugin's displayed version from the same value. RML staging and package creation fill the manifest version from that file. The manifest target now matches the recorded game baseline, 1.1.1.13.
- **Separate outputs:** The playtest builder writes to `build/playtest/EarthworksPlanning` and continues to refresh the local WIP item. The release builder prepares facility inputs in package-only mode, builds the player DLL, and creates a versioned folder and ZIP under `build/release`. It does not edit the Tesmio configuration, game WIP folder, or public Workshop item.
- **Release contents:** The candidate includes the plugin, three facilities, player install guide, source, pinned dependency/build files, GPL and MIT license texts, third-party notices, and a SHA-256 package manifest. Existing output for the same version causes a safe stop instead of reusing files.
- **Build and package result:** `Build-ReleasePackage.ps1` completed. The CMake build verified an x64 DLL and all three Tesmio entry points. Package manifest version and RML manifest version both read `0.16.63-distance-based-facility-contribution`; the RML target is game 1.1.1.13. All 136 file checksums listed in the package manifest match. DLL SHA-256: `DCF56A6A0EFBA6C1CB716E5A2B265198D974C5D1E35942BCEBB4E0828EF56279`.
- **Artifacts:** `build/release/EarthworksPlanning-0.16.63-distance-based-facility-contribution` and its `.zip` archive. The folder contains 88 source files and is about 22.4 MB; the archive is about 10.5 MB. The playtest WIP item and Tesmio configuration were not changed by the release builder.
- **Validation status:** No automated or in-game tests were run. The package build does not establish loader or gameplay compatibility. The release checklist remains open.
- **Next action:** Review the candidate package, then run the user checklist in `RELEASE_READINESS.md` on a disposable save. Do not launch the game or upload the package on the user's behalf.

### Player materials, documentation index, and code structure — 14 November 2026

- **Player materials:** Added a change log, compatibility notes, and known-issues list. The release package includes all three beside the installation guide. Updated the third-party notice for the Tesmio-primary candidate.
- **Documentation cleanup:** Added `docs/INDEX.md` and `docs/CODE_STRUCTURE.md`. Kept historical checklists and the archived plan because current review records link to them. Updated Stage 13 instructions to point current candidate reviews to the Tesmio installation and release checklist. Fixed one broken local link in the archived plan. A local Markdown link scan found no broken links across 46 Markdown files.
- **Code cleanup:** Moved polygon centroid calculation from the runtime integration file into `core/planning`. The formula and fallback are unchanged. Limited detailed draw-click and table-wheel logs to builds with `EARTHWORKS_DEVELOPER_UI`; the player build omits those diagnostics. The wheel-input capture state remains because the input hooks use it.
- **Build and package:** Build `0.16.64-release-candidate` completed. The x64 DLL and Tesmio exports were verified. Release folder and ZIP were created under `build/release`. The package has 139 checksum entries and 88 source files; all package checksums match. DLL SHA-256: `5DC7791B9C560939F7139FC96B620FD18134E80B8456308EBD7441CE0B69118D`.
- **Validation status:** `git diff --check` passed. No automated test executable or game was run. The user-run release checks remain open.
- **Next action:** Review `build/release/EarthworksPlanning-0.16.64-release-candidate.zip` and run [the release checklist](RELEASE_READINESS.md) in a disposable save.

### Runtime package cleanup — 14 November 2026

- **Package contents:** The release builder now keeps only the three facility assets, `workshopconfig.ini`, the plugin DLL, RML metadata, Tesmio `.cmd` and PowerShell installers, and license texts/notices in the installable folder. It omits source, review documents, package checksums, and preview artwork. Corresponding source remains in the public repository.
- **Build result:** Rebuilt `0.16.64-release-candidate`. The package contains 47 files and the ZIP is about 2.2 MB. The x64 build and Tesmio export checks passed. No game or automated tests were run.
- **Installer usability:** Added a double-clickable CMD wrapper. Both the wrapper and direct PowerShell installer keep their window open until the user acknowledges the result.

### Facility asset names — 14 November 2026

- Renamed the Small, Medium, and Large internal asset folders to `EarthworksFacility`, `EarthworksFacilityMedium`, and `EarthworksFacilityLarge`. The player-facing names were already `Earthworks Facility (Small/Medium/Large)`.
- Updated model staging scripts and plugin matching. Runtime recognition retains the previous internal names for older local copies.
- Rebuilt the 0.16.64 release candidate. The x64 build and Tesmio exports passed. No game or automated tests were run after the asset rename; verify the new assets in game before upload.
- **Artifacts:** `build/release/EarthworksPlanning-0.16.64-release-candidate` and its ZIP.

### Steam Workshop description — 14 November 2026

- Added `description.txt` with mod purpose, installation, usage, Project/Site and facility behavior, Site creation controls, license/source links, and an AI disclosure. The release builder copies it to the Workshop item root.
- Rebuilt the candidate package. It contains 48 files; the ZIP is 2,355,941 bytes. The x64 build and Tesmio export checks passed. No game or automated tests were run.

### In-game Workshop item integration — 14 November 2026

- The game created Workshop item `3839682596` with title `Earthworks`, Workshop tag `13`, the full item description, and a 503,608-byte preview image. The owner ID stays in the local Workshop config and is not stored in the public repository.
- Copied the item config and preview into `assets/workshop`. The release builder reads this metadata and adds the three facility declarations.
- Rebuilt the candidate package with item ID `3839682596`. It contains 49 files; the ZIP is 2,860,796 bytes. The metadata has all three facilities, the description, and preview. No Workshop upload or game test was performed.
- The release command now stages game files directly into the existing Workshop item folder. It preserves the current item metadata, replaces generated building declarations, and does not create a ZIP or upload the item. The command can be repeated for the same version.

### Launcher cursor exclusion — 18 November 2026

- The user reported that the Earthworks button disappeared when a road placement cursor moved over it. D164 keeps the launcher hidden when vanilla UI overlaps it and excludes verified cursor and tool-indicator draws.
- Build `0.16.65-cursor-occlusion` checks the native draw call before it excludes a rectangle. When vanilla UI hides the button, Earthworks also clears its click target.
- The player and Developer UI builds passed the x64 and Tesmio export checks. A static check matched all 30 cursor draw signatures to the installed `1.1.1.13` executable. The player DLL is in `build/windows-x64/bin`.
- In-game verification is pending. Use the [launcher checklist](LAUNCHER_TESTING.md) in a disposable save.

### Movable launcher — 20 November 2026

- Build `0.16.66-movable-launcher` draws the launcher above game UI during play. The six-dot grip moves it. Earthworks saves the position in the global settings and keeps the launcher within the game window.
- The player and Developer UI builds passed the x64 and Tesmio export checks. In-game verification is pending. Use the [launcher checklist](LAUNCHER_TESTING.md) in a disposable save.

### Keyboard shortcut for the main panel

- Build `0.16.67-panel-shortcut` opens or expands the Earthworks panel when the player presses Ctrl+comma in a loaded republic.
- The player and Developer UI builds passed the x64 and Tesmio export checks. The [launcher checklist](LAUNCHER_TESTING.md) includes the pending in-game key checks.

### Exit snapshot log — 24 November 2026

- The TesmioLoader log for `0.16.67-panel-shortcut` records a successful Earthworks companion save at 19:33:26. The game then reports write errors under `media_soviet/saved_last` before the Earthworks warning at 19:33:28.
- Build `0.16.68-exit-save-log` reports that Earthworks skipped the game's `saved_last` exit snapshot. A failed companion write still logs a failure. The message makes no claim about the native save result.
- The player and Developer UI DLLs passed the x64 and Tesmio export checks. The player DLL is in `build/0.16.68-exit-save-log/player/bin`. SHA-256: `8DABFF3118275ABE49D3EDA4445411D0FD3B2196FF9DD1709225FFFD269FA8DC`.
- In-game review is pending. On supported Steam build `24922914`, use TesmioLoader and a disposable republic. Save manually and check for the terrain fingerprint success message. Quit from the loaded republic and check for the `saved_last` skip message. A read-only check found that the currently installed Steam build `26869140` fails the existing frame hook signature check.

### WRSR 1.2.0.9 and TesmioLoader v0.4.6 — 28 November 2026

- The existing loader log shows that TesmioLoader v0.4.6 initialized Earthworks 0.16.67 through API 4 from Workshop item `3839682596`. The old frame signature failed on game 1.2.0.9.
- Build `0.16.69-wrsr-1.2.0.9` updates the native bindings for Steam build `26953348`. The pinned build SDK still uses API 4. The build targets the 1.2.0.9 native layout.
- Both x64 DLLs built and exported all three Tesmio entry points. Read-only checks matched six native hook prologues, 30 cursor draw signatures, 20 named import slots, and five terrain exports against the installed binaries. The installer passed a copy and enable check in a workspace fixture.
- The synthetic workforce check passed in both builds. The geometry check fails on its flat-fill fixture with the same result in the previous 0.16.68 build.
- The player DLL is in `build/0.16.69-wrsr-1.2.0.9/tesmio/plugins`. SHA-256 is `EA9ACD7A68E3695BB1136B4BF26CE03A5B18DFCE00A7B86CB12CE3BF2BAD4AA8`.
- In-game review is pending. Use the [compatibility checklist](COMPATIBILITY_TESTING.md). RML compatibility on the new game version is unverified.
- Staged a separate Tesmio test runtime for `Launch-Game.ps1`. The launcher's `--find` check detected game 1.2.0.9, loader 0.4.6, and the local Earthworks DLL. It returned 0 and reported `target loader version unknown` for the plugin. The check did not start the game.
- The user's test log shows that the updated DLL loaded, all 30 cursor draw signatures matched, and one newly created Site started terrain work. The log does not show a manual save and reload of that Site.
- On two later loads, the log reports a missing companion and a terrain fingerprint mismatch. Read-only inspection found one intact schema 13 companion that contains one Project and one Site. The native save's terrain file is newer than the companion, and no local save terrain file matches its recorded fingerprint. The load refused the companion under D34. Compatibility acceptance is pending.
- The user confirmed they continued playing the save with Earthworks inactive and made many manual terrain changes. This explains the different terrain fingerprints. The mismatch shows that the existing restore check worked. The manual save and reload check with the new DLL is still pending.

### Terrain mismatch choice — 28 November 2026

- Build `0.16.70-terrain-mismatch-choice` adds the two choices in D168. **Load Sites** restores the saved state and pauses active Sites for review. **Discard Earthworks data** removes the companion from the save that opened the dialog. Save writes wait for the choice.
- Both x64 builds and Tesmio export checks passed. A workspace fixture passed matching load, mismatch decode, changed-file protection, corrupt-data refusal, discard, and retry. Launcher discovery detected game 1.2.0.9 and TesmioLoader v0.4.6.
- Rebuilt both DLLs with the user's revised dialog text and button labels. The staged player DLL is at `build/0.16.70-terrain-mismatch-choice/tesmio-test/plugins/EarthworksPlanning.dll`. SHA-256 is `1C16B39C543A1AB21C6317B5B72792CE6B86B4D00D0E12EB1CB53B4E518C54F4`.
- In-game review is pending. Use the [terrain mismatch checklist](TERRAIN_MISMATCH_TESTING.md) for a disposable save and review both choices.

### Site point height field refresh — 28 November 2026

- **Change:** The Site editor now reloads the Height field when the selected point changes. Shift-selecting points keeps the most recently selected point as the displayed height source.
- **Build:** `0.16.71-site-height-refresh`. The player x64 DLL and all three Tesmio entry points built successfully. DLL SHA-256: `6051BC5FF1FB16A9912DE895079EA6D804096302A23489EB75A0D2EB8B341BAA`. The DLL is staged in the isolated Tesmio runtime at `build/0.16.70-terrain-mismatch-choice/tesmio-test/plugins/EarthworksPlanning.dll`.
- **Review status:** Build passed. No tests or game checks were run by the agent. User review is pending.
- **Player check:** On a disposable save, open an editable Site with different heights on at least three points. Select each point in turn and confirm **Height (m)** immediately shows that point's saved target. Then Shift-select two points in sequence; confirm the field shows the height of the point selected last. Change selection again and confirm the field follows the new last-selected point without reopening the editor. Enter a new height and confirm the selected point or points update as usual.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.70-terrain-mismatch-choice\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Site editor sample button width — 28 November 2026

- **Change:** Increased the **Sample selected** button width from 104 px to 128 px so its full label fits.
- **Build:** `0.16.72-sample-selected-button`. The player x64 DLL and all three Tesmio entry points built successfully. The DLL is `build/windows-x64/bin/EarthworksPlanning.dll`.
- **Review status:** Build passed. No game or in-game checks were run by the agent. User review is pending.
- **Player check:** Launch a disposable save and open a Site editor with at least one selected point. Confirm the button reads **Sample selected** in full, stays within the row, and clicking it still starts target-height sampling. Click a ground point and confirm the selected target height updates while terrain remains unchanged.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.70-terrain-mismatch-choice\tesmio-test"`
- **Next action:** Record the user's visual and functional result as passed, failed, or pending after they report it. Do not perform gameplay verification on the user's behalf.

### Site point selection panel — 28 November 2026

- **Change:** Replaced the point dropdown with a visible, scrollable point list. Added **All**, **None**, and **Invert** controls above it. The list scrolls independently; height controls remain outside it. Single-click and Shift-click selection keep their existing behavior. Selection controls update the same point mask used by height editing.
- **Build:** `0.16.73-site-point-selection`. `scripts/Build.ps1` built the player x64 DLL and verified all three Tesmio entry points. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `08D097BFB67998AE3EAAB1B7DED97293CD1AF9EA197B24D672EE63ECB90D0F1A`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** Use a disposable save and open a Site with several points. Confirm the point list appears directly in the panel. Check **All**, **None**, and **Invert**. With a Site containing more points than the visible list area, scroll the rows and confirm the three selection buttons and height controls remain in place. Select points by clicking rows and with Shift-click; confirm both methods update the map handles. Enter or adjust a height with multiple points selected and confirm the existing behavior applies to the selection. Choose **None** and confirm height editing is disabled. Confirm the terrain remains unchanged during these checks.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.73-site-point-selection\tesmio-test"`
- **Next action:** Record each check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Site panel point hover highlight — 28 November 2026

- **Change:** Hovering a point row now enlarges and brightens its matching point marker on the map. The highlight clears when the pointer leaves the point list. Hovering does not change selection or Site data.
- **Build:** `0.16.74-site-point-hover-highlight`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `97A93CE92DE462F08D284E3EDEB008401CC75C104438937F90AA6FDD5E1414EB`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, open a Site editor and move the pointer over each point row. Confirm the matching map point becomes larger and brighter, including for a point that is not selected. Move the pointer outside the point rows and confirm the hover highlight clears. Confirm hovering does not change which points are selected or alter Site geometry/heights. The scrollable list and its selection buttons should still work.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.74-site-point-hover-highlight\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Site point row checkboxes and target heights — 28 November 2026

- **Change:** Replaced `[x]` / `[ ]` text in the point list with actual clickable checkboxes. Added each point's target height in a right-aligned column. Checkboxes toggle membership directly; clicking the point label selects one point or uses Shift to toggle it into the current selection. Coordinates remain beside the point name.
- **Build:** `0.16.75-site-point-list-columns`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `FE814D15E272FFEC6176E6D9D6253B7FB5ECD50FE03B83DC6A416C7BE55D044C`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, open a Site with different target heights. Confirm each row has an actual checkbox, coordinates, and the matching target height aligned at the right. Click a checkbox and confirm it toggles selection without changing other selected points. Click a point name normally and with Shift to confirm the existing selection behavior. Confirm the map hover highlight still follows the hovered row and the list scrolls while the controls remain visible. Site terrain must remain unchanged.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.75-site-point-list-columns\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Site point list wheel capture — 28 November 2026

- **Change:** Added the point-list rectangle to the overlay's wheel-capture check. Mouse-wheel messages over the list are swallowed by the overlay, and the existing input hook suppresses the matching game camera-axis input during the wheel event.
- **Build:** `0.16.76-site-point-list-wheel-capture`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `7F7B270D4945EFE07148656C54F8D34AAA3151D3C06A6C683712ECC4E43F1694`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, open a Site with more points than the visible list. Place the pointer over the point rows and scroll up and down. Confirm the list moves and the game camera does not zoom. Repeat with the pointer over the scrollbar. Move the pointer outside the list and confirm ordinary game zoom works again.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.76-site-point-list-wheel-capture\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Site editor outer scrollbar removal — 28 November 2026

- **Change:** Increased the Site editor's normal height budget for the added point controls, constrained the window to available screen height, and reduced the point-list viewport when the screen is short. Disabled scrolling on the Site editor window itself; the point list remains its own scrollable region.
- **Build:** `0.16.77-fixed-site-editor-height`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `8D9B9594BC34A3E0FB5E2E2F0A9E807EBC3371C4E5E1CF6E5FEBE0F7A7A8070A`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, create a polygon Site and add points until the Site panel shows at least 12 / 32 points. Confirm the Site editor itself has no scrollbar and does not move when scrolling over its body. Confirm only the point list scrolls, while **All**, **None**, **Invert**, height controls, **Finish shape**, and save/discard actions remain visible and usable. Repeat at a lower game resolution if available; the point list may show fewer rows, but the editor must remain non-scrollable and its controls accessible.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.77-fixed-site-editor-height\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Four-row point list from open — 28 November 2026

- **Change:** Set the point-list viewport to start at four rows, even when the Site has fewer than four points. It can grow to six rows as points are added, then scrolls. The existing screen-space adjustment can reduce its size only when needed to keep the full Site editor usable.
- **Build:** `0.16.78-four-row-point-list`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `8B72C74FF6308A679ABD56F6AC07B8A12DE5DD9685BC5D86AA1DFD84DE2D85FE`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, start a new Site and confirm the point list is already four rows high before adding points. Add points one at a time and confirm the viewport stays at four rows, grows to six, then scrolls internally. Confirm the Site editor itself does not scroll.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.78-four-row-point-list\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Stable Site editor height through shape completion — 28 November 2026

- **Change:** Draft Site editors now reserve a fixed height for the validation-message area, so clearing the incomplete-shape message does not resize the panel when the player finishes the shape. The editor position is clamped to the available screen on every frame so the bottom controls remain on-screen.
- **Build:** `0.16.79-stable-site-editor-height`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `61A09F986996D3BF2501CDBD9A2BEB7995E424016A6DBB450A7E4249FE57380C`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, create a draft Site and note the editor's total height and bottom buttons. Finish the shape. Confirm the editor stays the same height, remains in the same position unless it needs to move to fit the screen, and shows the full **Save Site** and **Discard draft** buttons. Confirm the validation message clears without moving or clipping the bottom controls.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.79-stable-site-editor-height\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Four complete point rows — 28 November 2026

- **Change:** Sized the Site point-list viewport from the checkbox row height and the child panel's vertical padding. It now keeps a fixed four-row view from the start; extra points scroll within the list. This replaces D174's grow-to-six proposal.
- **Build:** `0.16.80-four-visible-site-points`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `B4AFCC97CC8D72490D8AA4A71D636EF740F9CBB45DAC727010C213E9870556DB`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, open a new Site before placing points and confirm the point list has room for four complete rows. Add points and confirm the viewport stays the same size, shows four complete rows, and scrolls internally when more than four points exist. Confirm the outer editor remains non-scrollable and the bottom buttons remain visible.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.80-four-visible-site-points\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Single selected point-row highlight — 28 November 2026

- **Change:** Removed the selected/hovered fill from the point-name selectable. The table row retains its single selection background, with no darker second overlay in the name cell.
- **Build:** `0.16.81-single-point-row-highlight`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `4FDF8640C42DDF4A5F3F0A90D59B55EE0618EA945D50A7A332B8DCB441DFF320`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** In a disposable save, select point rows. Confirm each selected row shows one consistent brown highlight across the checkbox, point label, and height. Confirm there is no darker second fill behind the point label. Confirm selecting and scrolling still work.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.81-single-point-row-highlight\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Map point hover highlight — 28 November 2026

- **Change:** The point under the mouse on the map now uses the same enlarged, bright marker as a hovered point-list row. The list hover takes priority. Hover feedback is limited to visible Site point handles and is suppressed over Earthworks panels and native game UI.
- **Build:** `0.16.82-map-point-hover-highlight`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `185224968A2AE0A5C23FC7AC9C3423FC2D56712703BE51194D294EAA1F2292A4`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, open a Site with several points. Move the mouse near each point on the map and confirm the matching point marker enlarges and brightens before clicking. Confirm the highlight clears when the mouse leaves the point. Hover a list row and confirm it still highlights that point. Confirm hover alone does not select or move points, and that map selection still works as before.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.82-map-point-hover-highlight\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Edge insertion preview spacing — 28 November 2026

- **Change:** The edge hover preview and click target now stay at least 15 m from each endpoint, up from 5 m. This applies to the interactive edge insertion preview; the general 5 m Site geometry validation rule is unchanged.
- **Build:** `0.16.83-edge-insert-spacing`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `21EAA0D9EA38EEACFEE91F3DD39A400F05AB90C313AEBA0102D9695C780B0F3A`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, open a polygon Site editor. Hover near both ends of an edge and confirm the **+** preview does not appear within 15 m of either endpoint. Move the cursor farther toward the edge center and confirm the **+** appears at least 15 m from both endpoints. Click it and confirm a point is inserted at the preview location. The normal Site point spacing validation remains 5 m.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.83-edge-insert-spacing\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Live Site point drag cursor capture — 28 November 2026

- **Reported issue:** A point drag sometimes left the Site wireframe unchanged until mouse release.
- **Change:** A point handle under the pointer normally sets `mouseCapture`, which suppresses the relative input used by the game's terrain cursor. During an active point drag, the overlay now leaves that relative input available so the game cursor and live terrain preview can keep updating. The drag itself remains captured for point editing.
- **Build:** `0.16.84-live-point-drag-cursor`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `151A103581EF2A0C0275EAEDB4C7091528584BF4B423CA776AD1A39109ABB433`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, open an editable Site and drag an already-selected point slowly across the map. Confirm its handle and wireframe follow continuously before release, including while passing near another point handle. Repeat with a newly selected point by holding past the existing 250 ms debounce before dragging. Release and confirm the final point stays at the previewed location. Confirm a short click still only selects a point and does not move it.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.84-live-point-drag-cursor\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Match point click and hover hit areas — 28 November 2026

- **Change:** Map point hover and click now use the same nearest-handle test in display coordinates. This avoids a mismatch between the UI-scaled highlight area and the raw client coordinates used by clicks.
- **Build:** `0.16.85-point-hover-click-match`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `1CCB3E46BCFA3AF243E69C59DEA9641F20B0E34AE754B26EFBB4BF81BE462106`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, hover just inside the visible point highlight range without placing the cursor on the point center. Click once. Confirm the matching point becomes selected and the Site does not add an edge point or place a new point. Repeat on an unselected point and confirm it selects; test both the point name and map handle selection flows as appropriate.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.85-point-hover-click-match\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Keep Site editor open during point-handle interaction — 28 November 2026

- **Reported behavior:** When a point was clicked just outside the Site footprint, the Site editor panel disappeared during the drag and returned on release. That also hid the live wireframe preview.
- **Cause and change:** The click-away rule closed the editor when the map cursor was outside the Site, even when the click had hit a point handle. Click-away now ignores clicks on point handles and handled edge insertions, so the editor stays open during the drag.
- **Build:** `0.16.86-point-drag-editor-retention`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `51CDE94BF21A85CADBC0852D6746069704237DB4E73C08D5A2111968CBC5E4EE`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, open an existing editable Site. Click and drag a point from just outside the Site's polygon but within the point handle's hit area. Confirm the Site panel stays open from mouse-down through release and the wireframe follows the point before release. Confirm the final point position remains after release. Then click farther away, outside the Site and all handles; confirm the editor still closes as before.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.86-point-drag-editor-retention\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Delay facility assignment restoration after load — 28 November 2026

- **Cause from the latest game log:** At 05:19:31, one facility was not yet available during identity reconciliation. The post-load warning appeared, then the facility was found less than one second later. This points to the load scan running before the game's facility list had settled.
- **Change:** Defer the first saved-facility identity reconciliation until three seconds after the world becomes ready. Do not run the Site scheduler until this first reconciliation completes. Continue later identity scans at the existing one-second interval.
- **Decision:** D182 records the three-second settle period and scheduler hold.
- **Build:** `0.16.87-delayed-facility-identity`. The player x64 DLL built and all three Tesmio entry points verified. DLL SHA-256: `D4B915D2BE9ADC66D3542F6464148A06991604ED1F3668C338F8EB111A0F5578`.
- **Player review:** Pending. The agent did not launch or test the game.
- **Checklist:** Use a disposable save with a named Project assigned to at least one Earthworks facility. Save and reload it. Confirm saved facilities reconnect after the world settles, and a transient unresolved-assignment warning does not appear when the facility becomes available during the three-second wait. Confirm running Sites do not pause during this wait. If a facility is still genuinely missing after the wait, confirm the unresolved-assignment warning still appears and offers the existing cleanup choice. Inspect `tesmioloader.log`: the initial restored-link or post-load warning entry should occur no earlier than three seconds after the `world ready` entry.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.87-delayed-facility-identity\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Lock Finished Site point movement — 28 November 2026

- **Change:** Map handles on a Finished Site can still be selected, but they no longer start point drags or show a temporary move preview. The drag path also stops if the Site becomes Finished while the pointer is held. Restarted Sites use the existing point-editing behavior.
- **Build:** `0.16.88-finished-site-points-locked`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `5BAF4001E0C7A060A5150F67B292D3B410D7199AAA8562904F90618375D018B4`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, open a Finished Site and try to drag a map point. Confirm it cannot move and the wireframe does not show a temporary moved point. Confirm the point can still be selected. Restart the Site, pause it if needed, and confirm point dragging is available again. Confirm a non-Finished editable Site remains draggable.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.88-finished-site-points-locked\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Restart Finished Site as Paused — 28 November 2026

- **Change:** Restart still samples current terrain and resets progress, but the Site now enters Paused. It does not begin work until the player uses **Resume**. A restart also stays Paused when the sampled terrain already matches its target, so the player can edit the Site first.
- **Build:** `0.16.89-restart-site-paused`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `C6355AB2757E0577F945ADE2FD49E26FEF25C949FB7B07D2ACEF7209D25BC426`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** On a disposable save, open a Finished Site with an assigned facility and choose **Restart**. Confirm it enters **Paused**, its progress resets, and terrain does not change while simulation time advances. Confirm you can edit a point; the existing terrain review requirement should apply after that edit. Test a Site already at its target as well: it should still enter Paused. Resume a restarted Site only when ready and confirm work begins.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.89-restart-site-paused\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Save Earthworks data after the native save returns — 28 November 2026

- **Reported issue:** Autosaves updated native save slots but did not save or restore Projects and Sites.
- **Evidence:** The installed 1.2.0.9 log records native writes to `autosave1`, `autosave2`, and later slots with no Earthworks companion-save messages; read-only slot inspection found the native terrain files but no `earthworks.dat` companions. Static disassembly of the installed Steam build `26953348` shows the autosave path at EXE+0x333C3B calling the shared native save routine at EXE+0x450F50. That routine reads the save path at `world+0xA20` and returns after its serialization path. The previous frame polling could miss the short-lived save trigger.
- **Change:** Hook the shared native save routine with an exact build-specific prologue check. Write Earthworks data after the original native save returns, using the existing atomic companion writer and terrain fingerprint. Manual saves, Save As, and autosaves now share this completion boundary. Preserve the `saved_last` skip and mismatch-choice hold. Remove the frame-polled trigger path.
- **Static binding evidence:** Disassembly of the installed `SOVIET64.exe` for Steam build `26953348` shows the autosave scheduler calling EXE+0x450F50. Its 19-byte entry signature matches the hook preflight. The save routine reads its slot string at `world+0xA20`; the existing bounded path parser accepts the observed `save\autosaveN` form. This is static executable evidence, not in-game confirmation.
- **Build:** `0.16.90-autosave-native-save-hook`. The player x64 DLL built and exports `TsmPluginApiVersion`, `TsmPluginInit`, and `TsmPluginStart`. SHA-256: `51833DD6F03F777D3C6C2EEFE83AEF33A255A372078EC3B4D9C5FD9788E15E77`. `git diff --check` passed. No automated or in-game tests were run by the agent.
- **Player checklist:** Use the detailed [autosave persistence check](AUTOSAVE_TESTING.md) on a disposable republic. It covers manual save, autosave, autosave reload, Save As, and exit-snapshot handling.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.90-autosave-native-save-hook\tesmio-test"`
- **Player review:** Pending. Record the manual save, autosave, Save As, and autosave reload checks separately as passed, failed, or pending from the user's report and log.

### Point-list row hover background — 28 November 2026

- **Change:** Added a warm brown hover background across the full point row, including the checkbox and target-height columns. The selected row keeps one row-wide fill; hovering changes that fill to the hover color instead of adding a second overlay.
- **Build:** `0.16.91-point-row-hover-background`. The player x64 DLL built and all three Tesmio entry points verified. `git diff --check` passed with existing LF-to-CRLF notices. DLL SHA-256: `DD89C21359E5B54A4329F48E7C7136C405C3C2A17D320FDC3134B97A5C88DA6E`.
- **Player review:** Pending. The agent did not run automated tests or launch the game.
- **Checklist:** In a disposable save, hover an unselected point row and confirm the checkbox, point name, and height share one warm background. Hover a selected row and confirm the hover state changes that same row background without creating a darker second overlay. Move the pointer out and confirm selected rows return to the selected color while unselected rows clear.
- **Launch command:** `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.91-point-row-hover-background\tesmio-test"`
- **Next action:** Record each user-run check as passed, failed, or pending after the user reports the result. Do not perform gameplay verification on the user's behalf.

### Terrain tools menu button — 24 December 2026

- **Change:** Optional Earthworks button in the Terrain tools menu through Vanilla UI Extender (D185). The panel opens after the release of the mouse button.
- **Launcher:** Hidden while the Terrain tools button is registered (D186).
- **Build:** `0.16.109-r8-5b-terraintools`, player x64 build. All ctest tests passed.
- **Icon:** From `0.16.110-r8-5b-item-icon`, the icon is in `media_soviet\gui` of the Workshop item. The installer puts no icon into the game folders. Vanilla UI Extender 1.21 or later is necessary.
- **Install:** Close the game. Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\scripts\Install-TesmioPlugin.ps1" -GameRoot "D:\SteamLibrary\steamapps\common\SovietRepublic"`. Vanilla UI Extender must be installed and enabled.
- **In-game checks (all pending):** (1) Terrain tools shows the Earthworks heading and icon. (2) A click opens the Projects window. No control in the window operates from that click. The camera and the mouse work normally after the click. (3) Minimize the window and click the button again. The window is restored and stays open. (4) The on-screen button is hidden. Clicks at its old position go to the game. Ctrl+comma still works. (5) Without Vanilla UI Extender, the game starts, the on-screen button shows and the log has one line about the missing button.

### Native UI imports behind other plugins — 25 December 2026

- **Reported issue:** Vehicle Production Manager patches the import slot of the native panel draw function during startup. Earthworks then logged `native UI import mismatch`, drew the wireframe in the foreground and did not install the native UI click occlusion.
- **Change:** `InstallGameUnderlay` accepts an import slot that points to executable code in a loaded module. It keeps that function in the call chain and writes the module name and the address to the log. Other unknown slot values are rejected as before. The export, slot and RVA checks did not change.
- **Build:** `0.16.111-r8-5b-draw-chain`, player x64 build. All 34 ctest tests passed, which include the new `import_chain_test`. DLL SHA-256: `044BF358BF1526153754A3C904C53BD8857AD28F76B4F37D11D20FA12FD10F5C`. Not checked in the game yet. The agent did not install the DLL.
- **In-game checks (all pending):** (a) The log has `chains to VehicleProductionManager.dll`, `native UI terrain underlay installed` and `native UI click occlusion installed`. (b) Open a game window above a visible Site wireframe. The window covers the lines. (c) With a Site drawing tool active, click a game window above the map. No Site point is placed. A click on free terrain places one point. (d) The factory window still shows the dimmed controls of a factory that Vehicle Production Manager controls. (e) Repeat (b) without Vehicle Production Manager.

### Terrain tools shortcuts and independent windows — 26 December 2026

- D187 and D188 add **New Site** and **Blueprint Library** in the Earthworks section. The Site editor shows the Project name if Projects is closed or minimized. **Close Projects** leaves the editor and library open. The editor X still discards an unsaved draft.
- The player x64 build is `0.16.112-r8-5b-quick-access`. The build check verified the three Tesmio exports. All 34 non-game checks passed after a correction to the order of the translation keys. Menu tests cover the item order, callbacks, mouse release, missing icons, invalid world and missing Project selection.
- Installed the DLL in `tesmioloader\plugins`. Its SHA-256 matches the build at `E9B542A3895D75552FCD92C8CEE4F691E5AFF180EAAB067FDAB0B2102E98B848`. All three PNG files in `media_soviet\workshop_wip\3839682596\media_soviet\gui` match the source files. No Workshop upload.
- Launch with `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic\tesmioloader"`. Use a disposable republic.
- **Pending 1.** Open Terrain tools. Verify the excavator, green plus and blue drawings appear in that order. Click the excavator. Projects must open. The separate on-screen launcher must be hidden.
- **Pending 2.** With no Project selected, click the plus. Projects must open. Select or create a Project and close Projects. Click the plus again. Only the Site editor must open. The menu click must not place a point.
- **Pending 3.** Add two points. Press Escape once. Minimize the editor and click the plus. Both points must remain. Complete and save the Site. Repeat with Projects minimized. It must stay minimized.
- **Pending 4.** Close the Site editor. Click the blue drawings. Search and scroll in the library. The camera must not zoom. Open and close Projects. The library must stay open with the same search. Minimize the library and click its shortcut to restore it.
- **Pending 5.** With Projects closed and no draft active, select a saved Blueprint. Click **Place directly on map**. Move the pointer and use Ctrl + mouse wheel. The preview must follow the pointer and rotate. Press Escape. Placement must stop and the library must remain open. Repeat and click clear ground. The new plan must appear without starting work.
- Player review is pending. The agent did not launch the game. Check the loader log after the user reports the results.

### Vanilla UI Extender notice — 26 December 2026

- D189 records the user's choice. Show the notice once per game session when the first republic loads. Keep the existing controls. The notice uses the Earthworks language. Terrain and facility warnings have priority. A missing icon alone does not trigger the notice.
- **Passed outside the game.** Player build `0.16.113-r8-5b-extender-notice` passed the x64 and Tesmio export checks. All 34 CTest checks passed. They include the extender API check, notice state and translations. The installed DLL in `tesmioloader\plugins` matches the build. SHA-256 `9839705FB56936EDAA514139297FF8369A353C220C27915E9EB0998A4BF50B6B`. No loader settings or Workshop files changed.
- **Launch command.** Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic\tesmioloader"` after each change in the launcher. Use a disposable republic.
- **Pending 1.** With the game closed, disable Vanilla UI Extender in TesmioLoader. Keep Earthworks enabled. Start the game. Expect no notice at the main menu. Load the republic. After any save warnings, expect one notice with the required version and both ways to open Projects.
- **Pending 2.** Select **OK**. Click the on-screen Earthworks button. Close Projects and press **Ctrl+comma**. Both controls must open Projects. Reload the save in the same game session. The notice must stay closed.
- **Pending 3.** Restart with the extender still disabled. The notice must return after load. Press **Escape**. Only the notice must close. Repeat with **X**.
- **Pending 4.** Close the game. Enable Vanilla UI Extender 1.21 or later again. Restart and reload. Expect no notice, three Earthworks buttons in Terrain tools and no separate launcher button.
- The agent did not launch the game. Player review is pending. Check the loader log and record each result after the user replies.

### Terrain tools window controls — 26 December 2026

- **Previous build.** The player reported that all three buttons lacked a close action and an open indicator. The loader log for Earthworks 0.16.112 and Vanilla UI Extender 1.25.1 records `terraintools inserted 3 of 3 buttons` at 06:41:53. The three buttons were present. Other checks for that build remain pending.
- **Changes.** D190 and D191. Clicking an open button closes that window. Clicking a minimized window's button restores it. New Site refers to the draft editor. After Save Site, the plus can start another draft. A hidden draft keeps its points, shape, grid setting and name. Drawing stops. The editor X still discards an unsaved draft.
- **Passed outside the game.** Earthworks `0.16.114-r8-5b-window-toggles` passed the x64 and export checks and all 34 CTest checks. Vanilla UI Extender `1.26.0` passed its build and eight local test programs. The API headers match. The local TesmioLoader DLLs and six PNGs in the Earthworks test item match the builds and source files. No Workshop upload.
- **Installed SHA-256.** Earthworks `2013D1007445335DB5E0393B2F72DE760944BA2EECFDF28353C67264DA6ED043`. Vanilla UI Extender `F341549FBDFA00072C3AAB890049354C2C2700241B1B19CF290CD859D3D48247`.
- **Launch.** Use a disposable republic. Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic\tesmioloader"`.
- **Pending 1.** Select or create a Project and close Projects. Open the three windows from Terrain tools. Check that each light comes on. Click each button again. Check that only its window closes and its light goes out.
- **Pending 2.** Minimize each window in turn. Its light must stay on. Click its button to restore it. Press Ctrl+comma with Projects closed. Its light must come on. Close Projects with X. Its light must go out.
- **Pending 3.** Start a Site, name it and place two points. Click the plus to close it. Check that the preview and light go away and drawing stops. Click the plus again. Check the name and both points. Finish the Site and save it. The plus light must go out. Click the plus to start a new draft.
- **Pending 4.** Discard the draft. Start Blueprint placement and click the library button. Check that placement stops, the library closes and its light goes out. Reload the disposable save. Check the three buttons and lights again.
- The agent did not run the game. Check the loader log and record the results after the player replies.

### Short Vanilla UI Extender notice — 26 December 2026

- D192 replaces the text from D189 in all three languages. The English message reads “Earthworks now requires Vanilla UI Extender for its menu buttons.”
- **Passed outside the game.** Build `0.16.115-r8-5b-short-notice` passed the x64 and export checks and all 34 CTest checks. The version and all three texts are in `build\0.16.115-r8-5b-short-notice\EarthworksPlanning.dll`. SHA-256 `348EEFAAF5DDEC454B62F487642353E0604C6B50E2697FB34DB8E40FB3C14432`.
- **Installation pending.** Another process held the local DLL open. The installed build remained at 0.16.114.
- **Pending in game.** After installation, disable Vanilla UI Extender in TesmioLoader. Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic\tesmioloader"`. Load a disposable republic. Expect only the new sentence. Select OK and reload. The notice must stay closed. Enable the extender again after the check.

### Vanilla UI Extender notice at startup — 26 December 2026

- D193 supersedes the first-republic timing in the previous checks. The plugin checks for the extender at startup. The overlay can show the short notice as soon as the game draws its first visible frames. Loading a republic closes an open notice. The facility scan and save warnings are independent of this notice.
- **Passed outside the game.** Build `0.16.116-r8-5b-startup-notice` passed the x64 and export checks and all 34 CTest checks. The DLL contains the short text in all three languages. The copy in `tesmioloader\plugins` matches the build. SHA-256 `729C43E4C5B623862B25E3859CD063796AC734E5F0B945D46DA26F72A58D5F6B`. This build includes the text from 0.16.115. No separate installation of that build is necessary.
- **Launch.** With the game closed, disable Vanilla UI Extender in TesmioLoader and keep Earthworks enabled. Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic\tesmioloader"`.
- **Pending 1.** Before you load a republic, check for one short notice. Select **OK**. No menu item behind it must activate.
- **Pending 2.** Load a disposable republic. Check that the on-screen button and Ctrl+comma open Projects. Return to the main menu. The notice must stay closed throughout.
- **Pending 3.** Restart with the extender still disabled. Press **Escape** to close the notice. Check that the game stays open. Repeat with **X**.
- **Pending 4.** Close the game. Enable Vanilla UI Extender 1.21 or later and restart. Expect no notice at startup or when you load the republic.
- The agent did not launch the game. Check the loader log and record the results after the player replies.

### Main menu timing for the extender notice — 26 December 2026

- D194 replaces the earlier timing check. The existing panel draw hook identifies the main menu by its screen number and a draw of the menu panel with at least one row. The first menu frame has no notice. A second consecutive menu frame permits the notice. Leaving the menu closes it. A republic load prevents any later notice in that session.
- **Static checks passed.** The installed game executable matches the 1.2.0.9 index entry `3eb4649c01c6`. The menu object, screen field, row count and draw signatures match. The panel call at RVA `2902D6` uses the import at `8B1900`. The screen field at `A23F94` must be 1. If detection fails, the notice stays off. No new hook is necessary.
- **Build and installation passed.** Build `0.16.117-r8-5b-main-menu-notice` passed the x64 and export checks and all 34 CTest checks. These include 500 frames without a menu, an isolated menu frame, dismissal and a direct republic load. The local TesmioLoader DLL matches the build. SHA-256 `5E18616F04C5BBF05F3440C06E016F33F90514B8C60440CBC8B56A2CCAA1DD4F`.
- **Launch.** With the game closed, disable Vanilla UI Extender in TesmioLoader and keep Earthworks enabled. Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic\tesmioloader"`.
- **Pending 1.** Watch startup. No notice should appear on a loading screen. When the main menu is visible, expect the short notice. Select **OK**. No menu item behind it should activate.
- **Pending 2.** Load a disposable republic, then return to the main menu. The notice must stay closed.
- **Pending 3.** Enable Vanilla UI Extender 1.21 or later again and restart. Expect no notice.
- The agent did not launch the game. After the player replies, check the loader log for `main menu detected. Showing Vanilla UI Extender notice.` and record each result.

### Local installation of 0.16.115 — 26 December 2026

- The user requested 0.16.115 if it included the button changes. The archived build contains all three pairs of button icons by path. The six installed PNGs match the project files.
- **Installation passed.** Replaced the local 0.16.117 DLL with `0.16.115-r8-5b-short-notice`. The installed SHA-256 matches the archived build at `348EEFAAF5DDEC454B62F487642353E0604C6B50E2697FB34DB8E40FB3C14432`. Vanilla UI Extender 1.26.0 remains enabled. The source and archived 0.16.117 build are unchanged.
- **In-game checks pending.** Use the launch command and window checks under Terrain tools window controls. The 0.16.115 notice follows D192. The later timing changes in D193 and D194 do not apply to this installed build.

### Terrain tools artwork — 29 December 2026

- **D195.** The new drawings show an excavator above a cut, a survey plot with a plus, and a rolled blueprint. A green light in the upper right shows an open window. The drawings use a parchment background and fine hatching. The generator does not read or copy native assets.
- **Source.** Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\scripts\Generate-ButtonIcon.ps1"` to generate the six PNGs in `assets\gui` from `scripts\EarthworksMenuArt.cs`.
- **Passed outside the game.** Compared the icons with native terrain, construction and copy tools at 96, 64 and 48 pixels. Windows PowerShell and PowerShell Core generated identical PNGs. Each pair has transparent margins and measures 96 by 96 pixels. Differences between each pair are confined to the light. The six files in local item `3839682596\media_soviet\gui` match the generated PNGs. The installed DLL remains `0.16.115-r8-5b-short-notice`. No Workshop upload.
- **Launch.** Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic\tesmioloader"`.
- **Pending 1.** Load a disposable republic, select a Project and close Projects. In Terrain tools, compare the three new icons with the adjacent buttons. Check for missing textures, clipping and legibility.
- **Pending 2.** Click each button. Check that the corresponding window opens and its light comes on. Minimize the window. Its light must stay on. Restore it and click the same button to close it. Its light must go out. The agent did not run the game.

### Terrain tools fallback and local staging — 29 December 2026

**Build `0.16.118-r8-5b-launcher-fallback`.** D196 and D197 apply. The previous registration check could hide the launcher before the game added the buttons. Earthworks now checks the Terrain tools menu once when a republic is ready. A new load or an extender menu reset invalidates that result. The check reads the menu and does not change it. The separate launcher stays available unless Earthworks confirms all three registered buttons. The indicators are optional.

| Check | Result | Evidence |
|---|---|---|
| Windows x64 release | Passed | The DLL exports all three Tesmio entry points. All 35 CTest checks passed. See `build\windows-x64\Testing\Temporary\LastTest.log`. All seven binding checks matched the installed game file for 1.2.0.9. |
| Menu and service simulations | Passed | Tested no consumer, no service, older API sizes, rejected registration, missing base and alternate icons, incomplete menu insertion, duplicate IDs, invalid lists, unreadable memory, signature mismatch and a reset during the check. Only a complete menu hid the launcher. |
| Input simulations | Passed | After editor close, a click on Site B left the target of A at 5 m. A valid sample set B to the test value of 15 m. Switching Sites cancelled sampling. Escape closed the Project dialog without a discard command. Restoring a minimized draft sent no drawing command. |
| Package failure check | Passed | An isolated copy lacked `earthworks_blueprints_open.png`. The script stopped before it changed any of the 68 files. |
| Workshop item `3839682596` | Passed | PowerShell 7 reproduced all three existing facility images. All 68 package files matched by SHA-256. The item retained three `.bbox` and three `.fire` files. It contains six 96 × 96 menu icons, three facilities, nine translation files, one DLL, the RML manifest, both installers, the player guide, release documents and licenses. |
| Local installation | Passed | The DLL in `tesmioloader\plugins` replaced 0.16.115. The build, installed DLL and WIP DLL have SHA-256 `E17223F4A14C68C23AAF9CE55D8C274F1A1B26C195EDBA2FDC667A465D733FEA`. The RML manifest and player guide identify 0.16.118. |
| Unchanged files | Passed | Checked the subscribed item, `workshopconfig.ini`, `previewimage.png`, `tesmioloader.ini` and Vanilla UI Extender 1.26.5. The updated description is in `description.txt`. No tag or upload. |

#### Original player checklist for 0.16.118

**Pending.** The agent did not start the game. Use a disposable republic with the Earthworks buildings enabled. Use TesmioLoader only. Keep the simulation paused and do not start terrain work. Run this command for each start.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic\tesmioloader"
```

1. **Pending — menu.** Start with Vanilla UI Extender enabled. Load the disposable republic. Open **Terrain tools**. Expect the excavator, plus and blueprint buttons and no separate launcher. Click each button. Expect Projects, New Site and Blueprint Library respectively. Select a Project before you use the plus. Check the green indicators with 1.26 or later. Close the library.
2. **Pending — draft.** In New Site, select **Free draw**. Put two points more than 5 m apart. Press Escape to pause. In Projects, select **Rename Project** and press Escape. Only the dialog must close. Minimize the draft. Click the plus and then the map. The draft must still have two points. Use the editor **X** to discard only this test draft.
3. **Pending — sampling.** Save two separate visible rectangles A and B in the same Project. Open A and note a point height. Select that point and click **Sample selected**. Close the editor with **X** before selecting a height. Click inside B. B must open. Reopen A and verify that the point height did not change.
4. **Pending — reload.** Reload the disposable republic with the extender enabled. Check the three buttons and the launcher again. Press **Ctrl+comma** to toggle Projects.
5. **Pending — fallback.** Exit the game. Disable only Vanilla UI Extender in TesmioLoader. Restart. Expect one notice at the main menu. Dismiss it and load the disposable republic. Open Projects with the separate Earthworks button at its saved position. Press **Ctrl+comma** to close and reopen Projects. Return to the main menu. The notice must stay closed. Exit and enable the extender again.

### Workshop release of 0.16.118 — 29 December 2026

The player confirmed that the in-game check was complete and approved the release of `0.16.118-r8-5b-launcher-fallback`. Decisions D198 and D199 apply. The agent did not run the game. The checklist above gives the original test steps.

| Check | Result | Evidence |
|---|---|---|
| Player acceptance | Passed | The player confirmed that the build was ready for release. |
| Workshop extender and Terrain tools | Passed | The 19:04 session of TesmioLoader 0.4.6 loaded local Earthworks 0.16.118 and Vanilla UI Extender 1.26.5 from item `3865934143`. Log lines 290–292 show the three registrations. At 19:05:28, line 1315 confirms all three buttons in Terrain tools and the decision to hide the launcher. |
| Individual click, indicator, draft, sampling, reload and fallback checks | Pending individual results | The player approved the build as a whole. The log does not establish each result separately. |
| Build and package | Passed | The x64 build and all 35 CTest checks passed. The DLL matched the player build recorded above. All 68 package files matched the staged item. The six existing building cache files stayed in place. Only the description changed in the local item configuration. |
| SteamCMD upload | Passed | At 19:14:36, SteamCMD recorded success for [Earthworks](https://steamcommunity.com/sharedfiles/filedetails/?id=3839682596) with manifest `1649321578126696188`. The public Steam API returned the same manifest and description. |
| Required Items | Passed | The user added Vanilla UI Extender. The public page lists both TesmioLoader `3773169177` and Vanilla UI Extender `3865934143`. |

The [public change note](https://steamcommunity.com/sharedfiles/filedetails/changelog/3839682596) matches the approved text. “Vanilla UI Extender is now required. Support without it is temporary.”

### Direct Workshop loading — 29 December 2026

The user confirmed that TesmioLoader loads both plugins from Steam Workshop. D200 replaces the manual installation instructions for subscribers. The existing session log gives the following results. The agent did not start or control the game.

| Check | Result | Evidence |
|---|---|---|
| Earthworks | Passed | At 19:26:18, TesmioLoader 0.4.6 loaded Earthworks `0.16.118-r8-5b-launcher-fallback` from `workshop\content\784150\3839682596\plugins\EarthworksPlanning.dll`. The DLL hash matched the release. |
| Vanilla UI Extender | Passed | The same session loaded version 1.26.5 from `workshop\content\784150\3865934143\plugins\VanillaUIExtender.dll`. |
| Terrain tools | Passed | The log shows all three registrations at 19:26:18. Earthworks found all three buttons in the menu at 19:27:24 and hid the separate launcher. |
