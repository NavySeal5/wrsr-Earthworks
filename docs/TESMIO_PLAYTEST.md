# Tesmio playtest setup

## Steam Workshop

Follow the [player guide](PLAYER_INSTALLATION.md#installation-and-updates) for the published version. Subscribe to Earthworks and Vanilla UI Extender. Enable both in TesmioLoader and start the game from the launcher. TesmioLoader loads the plugins directly from their Workshop folders. Steam updates both plugins.

Check the [loaded DLL paths](../COMPATIBILITY.md#loader-setup) in `tesmioloader\tesmioloader.log`. A local DLL takes priority. To return to the Workshop build, close the game and launcher and move the local DLL out of `tesmioloader\plugins`. Leave the subscribed files in place.

## Local development builds only

TesmioLoader does not load DLLs from `workshop_wip`. Use the following steps only to test an unpublished Earthworks build with the installed loader.

1. Close the game and TesmioLoader. Keep Vanilla UI Extender enabled.
2. From a source checkout, run `scripts/Build.ps1`. To assemble a [local package](PLAYTEST_PACKAGE.md), run `scripts/Build-CombinedModPackage.ps1`.
3. Run `Install-TesmioPlugin.cmd` from the local test package. To select a specific game folder, run the PowerShell installer from that package instead.

   ```powershell
   powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Install-TesmioPlugin.ps1 -GameRoot "D:\SteamLibrary\steamapps\common\SovietRepublic"
   ```

4. The installer copies `EarthworksPlanning.dll` to the `plugins` folder beside `tesmioloader.ini` and enables `EarthworksPlanning=1`.
5. Start the game through TesmioLoader. Check the version and local path in the loader log.

The [development launcher](../README.md#local-tesmio-development-launch) also installs and enables a local copy. This copy takes priority over the Workshop version.

## RML fallback

Use RML only if the Tesmio path is unavailable. Keep the package's `plugins/EarthworksPlanning.rml.json` beside the DLL. Add the package as an RML mod and enable both the mod content and the Earthworks plugin in the RML playlist. Do not install or enable the plugin in both loaders for the same game session.

## First in-game check

Use a disposable save. Open **Terrain tools** and check for **Projects**, **New Site** and **Blueprint Library**. Open Projects with the excavator button. Check that the Depots menu contains all three facility sizes and that you can assign each facility to a Project. Report any loader or game log errors.
