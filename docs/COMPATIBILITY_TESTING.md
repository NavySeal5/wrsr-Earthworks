# WRSR 1.2.0.9 compatibility review

For the newer terrain mismatch build, use the [launch command in the terrain mismatch review](TERRAIN_MISMATCH_TESTING.md).

Use Earthworks `0.16.69-wrsr-1.2.0.9`, game 1.2.0.9 (Steam build 26953348), and TesmioLoader v0.4.6. Use a disposable republic with access to the Earthworks buildings.

## Run the workspace test build

Start Steam and close the game and TesmioLoader. Run this command from PowerShell.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "D:\dev\earthworks-mod\Launch-Game.ps1" -GameDirectory "D:\SteamLibrary\steamapps\common\SovietRepublic" -RuntimeDirectory "D:\dev\earthworks-mod\build\0.16.69-wrsr-1.2.0.9\tesmio-test"
```

The test runtime loads the local Earthworks DLL and puts `tesmioloader.log` in the test runtime folder. Keep the Earthworks Workshop subscription for the building assets. Check the log for the loaded DLL version and path before you start the republic check.

## Test the local 0.16.69 package

These steps apply only to the historical test build. For the current release, follow the [Steam Workshop instructions](PLAYER_INSTALLATION.md#installation-and-updates).

1. Close the game and TesmioLoader. Keep the Earthworks Workshop subscription for the building assets.
2. Leave the subscribed item intact. TesmioLoader loads the local test DLL in `tesmioloader\plugins` before the copy in the Earthworks Workshop item.
3. Run `Install-TesmioPlugin.cmd` from the test build folder. If Steam discovery selects a different loader installation, run `Install-TesmioPlugin.ps1 -GameRoot <folder>` with the folder that contains the v0.4.6 launcher. Start that launcher. Use TesmioLoader only for this session.
4. Check `tesmioloader.log` beside the loader configuration. Expect one Earthworks entry for `0.16.69-wrsr-1.2.0.9` from the intended `plugins` folder. Check for the frame, world-load, office assignment and vehicle slot installation message, the native terrain-overlap guard, and the native UI click occlusion message. The cursor draw signature count must be `30/30`.

## Check a disposable republic

1. Open and close the panel with the launcher button. Press Ctrl+comma to open it again. Create a small Site on clear, dry ground and sample a point height. Rotate the camera and move the cursor. The point handles and terrain preview must follow the terrain. Operate a vanilla UI control while Site picking is active. The click must reach the game UI.
2. Place an Earthworks facility, buy one bulldozer or excavator, and assign it to the Project. Check that Earthworks reports the facility and vehicle capacity. Check that an unsupported vehicle and an ordinary construction assignment are refused for that facility.
3. Start the small Site and let it work for a short time. Pause it and compare the changed ground with the preview. Resume it and use the native terrain brush inside the running Site. The Site must pause for terrain review.
4. Make a manual save and reload it. Check that the Project, Site, facility assignment, and saved work state return. Look for the matching terrain fingerprint messages in `tesmioloader.log`. Exit from the loaded republic and check the exit snapshot message if the game writes `saved_last`.

Record any failed step and send the matching Earthworks log lines. Include the build and loaded DLL path.
