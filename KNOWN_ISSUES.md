# Known issues

Applies to Earthworks Planning `0.16.118-r8-5b-launcher-fallback`. See [Compatibility](COMPATIBILITY.md) for supported configurations. Player instructions are in `README.md` in the Workshop package and `docs/PLAYER_INSTALLATION.md` in the source repository.

If the separate Earthworks button stays visible with Vanilla UI Extender enabled, check `tesmioloader.log` for a failed registration or Terrain tools check. You can still open Projects with **Ctrl+comma**. After you update a plugin or restore a missing icon, restart the game.

## Native building localization

With WRSR 1.2.0.9 and TesmioLoader 0.4.6, the game log can report three failed `*_native_en.txt\building.ini` lookups during building initialization. These concern the language registrations for the three Earthworks facilities. Native German names and text registration were observed to work with the registrations intact. No functional impairment was observed in those sessions; the exact internal parser cause remains unresolved.

Do not remove the three `$ADD_CUSTOM_TEXT_UTF8` entries to silence these messages: removing them also removes the localized facility names. The required entries are retained and the messages are not suppressed.

