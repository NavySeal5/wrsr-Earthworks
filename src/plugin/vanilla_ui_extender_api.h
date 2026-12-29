// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#define TSM_SERVICE_VANILLA_UI_EXTENDER "Tesmio.BuildMenu"
#define TSM_VANILLA_UI_EXTENDER_VERSION 1u
// Icon files. A mod puts no file into the game's own folders. It has its PNG files in the
// media_soviet folder of its Workshop item, for example <item>\media_soviet\editor\.
// All icon paths are relative to media_soviet, use forward slashes and have at most 127 bytes.
// Since 1.21 the extender searches: the subscribed Workshop items, then
// media_soviet\workshop_wip, then the icons of the game.
typedef struct TsmVanillaUIExtenderItem {
    unsigned structSize;
    const char *id, *category, *section;
    const wchar_t* sectionTitle;
    const char* icon;
    int sectionOrder, itemOrder;
    void (*onClick)(void*);
    void* userData;
} TsmVanillaUIExtenderItem;
typedef struct TsmSidebarAction {
    unsigned structSize;
    const char* id;          // editor/maintab_<id>.png, or the file from useIcon
    const wchar_t* title;    // hover text
    int order;
    void (*onClick)(void*);
    void* userData;
} TsmSidebarAction;
// Main menu uses the title as a row label. No icon is required.
typedef struct TsmMainMenuAction {
    unsigned structSize;
    const char* id;
    const wchar_t* title;
    int position; // VueMainPosition or a zero-based gap in the original list
    int order;
    void (*onClick)(void*);
    void* userData;
} TsmMainMenuAction;
enum VueMainPosition { VUE_MAIN_BEFORE_EXIT=-2, VUE_MAIN_END=-1, VUE_MAIN_TOP=0 };
typedef struct TsmVanillaUIExtenderChoice {
    const char* id;
    const char* icon;
    void (*onClick)(void*);
    void* userData;
} TsmVanillaUIExtenderChoice;
enum VuePlace {
    VUE_ECONOMY, VUE_VEHICLES, VUE_LINES, VUE_OVERLAYS, VUE_REPLACEMENT,
    VUE_MINIMAP, VUE_PLACE_COUNT,  // IDs 6 and 7 are retired. Do not reuse them.
    // Since 1.25. Buttons only (registerPlaceAction). The "Other" row on the first page of the
    // Settings panel in a game. Older versions return 0.
    VUE_SETTINGS=8
};
// Since 1.16. Drawing tools for one callback. Use the pointer only during that call.
// Positions and sizes are in the drawing coordinates of the frame. Colours are 0xAARRGGBB.
// Each function restores the panel state of the game. Invalid values draw nothing.
typedef struct TsmCanvas {
    unsigned structSize;
    float scale;
    void (*fillRect)(const struct TsmCanvas*,float x,float y,float width,float height,unsigned color);
    void (*line)(const struct TsmCanvas*,float x1,float y1,float x2,float y2,float thickness,unsigned color);
    // The texture is a handle from registerTexture. Use 0xffffffff for the original colours.
    void (*image)(const struct TsmCanvas*,int texture,float x,float y,float width,float height,unsigned color);
    // The input functions return 0 in a map layer.
    int (*hover)(const struct TsmCanvas*,float x,float y,float width,float height);
    // Return 1 for a new left press in the area. Uses up the press.
    int (*press)(const struct TsmCanvas*,float x,float y,float width,float height);
    // Draw a game style button. Return 1 when the player clicks it. Uses up the press.
    int (*button)(const struct TsmCanvas*,float x,float y,float width,float height,const wchar_t* label);
    // Show a game tooltip for this frame. Call it while hover returns 1.
    void (*tooltip)(const struct TsmCanvas*,const wchar_t* text);
} TsmCanvas;
// Valid only during draw. All dimensions are in screen pixels.
typedef struct TsmPlaceFrame {
    unsigned structSize;
    int place;
    float x,y,width,height,scale;
    void *manager,*font;
    void (*print)(void*,void*,float,float,unsigned,const wchar_t*,...);
    const TsmCanvas* canvas; // Since 1.16. Null if the drawing tools are unavailable.
} TsmPlaceFrame;
typedef struct TsmPlaceTab {
    unsigned structSize;
    const char* id;
    const wchar_t* title;
    int order;
    void (*draw)(const TsmPlaceFrame*,void*);
    void* userData;
} TsmPlaceTab;
// Borrowed for this call only. Coordinates and returned height are in scaled pixels.
typedef struct TsmBuildingFrame {
    unsigned structSize;
    const char* asset;
    unsigned buildingType;
    float mapX, mapZ, x, y, scale;
    void *context, *window;
    const void* building;
    void *manager, *font;
    void (*print)(void*,void*,float,float,unsigned,const wchar_t*,...);
    unsigned long long expansionId;
    // Since 1.15. Test the mouse against a rectangle in drawing coordinates. Includes
    // scroll, visible area and window input state. Does not consume the press.
    // Null if the pointer binding is unavailable.
    int (*inClickArea)(const struct TsmBuildingFrame*,float x,float y,float width,float height);
    const TsmCanvas* canvas; // Since 1.16. Null if the drawing tools are unavailable.
    float mapY; // Since 1.18. Height of the building origin.
} TsmBuildingFrame;
typedef struct TsmBuildingAction {
    unsigned structSize;
    const char* id; // Unique ASCII key. Supply editor/maintab_<id>.png, or call useIcon.
    const wchar_t* tooltip;
    int order;
    int (*visible)(const TsmBuildingFrame*,void*); // Optional. Completed buildings only.
    void (*click)(const TsmBuildingFrame*,void*);
    void* userData;
} TsmBuildingAction;
typedef struct TsmBuildingSection {
    unsigned structSize;
    const char* id;
    const wchar_t* title;
    int order;
    int (*visible)(const TsmBuildingFrame*,void*); // Optional. Null shows all completed buildings.
    float (*draw)(const TsmBuildingFrame*,void*); // Expanded body only. Return height used.
    void* userData;
} TsmBuildingSection;
enum VueSectionPlacement { VUE_BOTTOM, VUE_TOP, VUE_BEFORE, VUE_AFTER };
enum VueMissingAnchor { VUE_FALLBACK_BOTTOM, VUE_SKIP };
typedef struct TsmSpeedButton {
    unsigned structSize;
    const char* id;
    unsigned multiplier; // 1..99, displayed as Nx
    void (*onClick)(void*);
    int (*isActive)(void*); // Optional
    void* userData;
    const char* icon; // Optional PNG path relative to media_soviet.
} TsmSpeedButton;
// Since 1.17. Draw on the map. Below: the game interface covers the marks. Above: the marks cover it.
enum VueMapPhase { VUE_MAP_BELOW_UI, VUE_MAP_ABOVE_UI };
typedef struct TsmMapLine {
    float x1,y1,z1,x2,y2,z2; // Map positions. y is the height.
    float thickness;         // Screen pixels.
    unsigned color;          // 0xAARRGGBB
} TsmMapLine;
typedef struct TsmMapFrame {
    unsigned structSize;
    int phase;
    float width,height,scale; // Screen size in pixels and UI scale.
    void *manager,*font;
    // Text of a layer below the interface can appear above the interface.
    void (*print)(void*,void*,float,float,unsigned,const wchar_t*,...);
    const TsmCanvas* canvas;  // Screen coordinates. Never null.
    // Return 0 if the position is behind the camera. The result can be outside the screen.
    int (*toScreen)(const struct TsmMapFrame*,float x,float y,float z,float* screenX,float* screenY);
    // Draw many lines in one call. Cuts lines at the camera and at the screen edges.
    void (*lines)(const struct TsmMapFrame*,const TsmMapLine*,unsigned count);
} TsmMapFrame;
typedef struct TsmMapLayer {
    unsigned structSize;
    const char* id;
    int phase; // VueMapPhase
    int order; // Lower orders draw first. IDs break ties.
    int (*visible)(void*); // Optional. Null shows the layer in all frames.
    void (*draw)(const TsmMapFrame*,void*);
    void* userData;
} TsmMapLayer;
// Since 1.20. A problem that stops a mod or a part of a mod, for the player.
typedef struct TsmProblem {
    unsigned structSize;
    const wchar_t* mod;     // Player-visible mod name. Maximum 63 characters.
    // Player-visible text, maximum 255 characters. Example:
    // "The mod is off. Another mod uses a game function that it needs."
    const wchar_t* reason;
    const void* site;       // Optional. The changed game code. The extender finds the DLL that the jump goes to.
    const void* target;     // Optional. A function of the other mod, if known (for example from an import slot). Used before site.
} TsmProblem;
typedef struct TsmVanillaUIExtenderApi {
    unsigned structSize;
    // Since 1.26.4, construction buttons and choices run onClick after the
    // full menu draw in the same frame. A rebuild or exit cancels queued clicks.
    int (*registerItem)(const TsmVanillaUIExtenderItem*);
    // Since 1.1. Check structSize first. Position is a zero-based gap in
    // the original section. -1 appends. Only itemOrder orders ties.
    // The native title replaces section, sectionTitle and sectionOrder.
    int (*registerNative)(const TsmVanillaUIExtenderItem*,int titleId,int position);
    // Since 1.2. Declare the category and its item together, in any load order.
    // The game loads editor/bottomtab_<category>.png relative to media_soviet. Supply it in
    // the folder of your Workshop item, or select a file with useIcon.
    int (*registerCategoryItem)(const TsmVanillaUIExtenderItem*,const wchar_t* categoryTitle);
    // Since 1.3. Check structSize before use.
    int (*registerSidebarAction)(const TsmSidebarAction*);
    // Since 1.4. Attach once after registering the level 2 button.
    // The array specifies display order. A successful call replaces the
    // direct action with a group. The parent is absent from level 3.
    int (*registerChoices)(const char* parentId,const TsmVanillaUIExtenderChoice* choices,unsigned count);
    // Since 1.5. Check structSize. Actions keep the native tab selected.
    int (*registerPlaceAction)(int place,const TsmSidebarAction*);
    // Since 1.6. Append a collapsible section after the native sections.
    int (*registerBuildingSection)(const TsmBuildingSection*);
    // Since 1.7. Anchor is a native name or another section ID, null for top/bottom.
    int (*registerBuildingSectionAt)(const TsmBuildingSection*,int placement,const char* anchor,int missing);
    // Since 1.8. Economy, vehicles, replacement and overlays. Lines since 1.10.1.
    int (*registerPlaceTab)(int place,const TsmPlaceTab*);
    // Since 1.10. Title screen only. Check structSize first.
    int (*registerMainMenuAction)(const TsmMainMenuAction*);
    // Since 1.11. Register one or two buttons together. All or none.
    int (*registerSpeedButtons)(const TsmSpeedButton*,unsigned count);
    // Deprecated in 1.26. The panel is unavailable. Returns 0.
    int (*registerSatietyPanel)(const wchar_t* (*value)(double,void*),void* data);
    // Since 1.13. Register before the game loads UI textures.
    int (*registerBuildingAction)(const TsmBuildingAction*);
    unsigned speedButtonSize; // Check the array stride before registration.
    // Since 1.16. PNG path relative to media_soviet. Call it during startup.
    // Return a handle for TsmCanvas::image, or 0. Limit for all plugins: 256, before 1.22: 64.
    int (*registerTexture)(const char* path);
    // Since 1.17. Call it during startup.
    int (*registerMapLayer)(const TsmMapLayer*);
    // Since 1.20. Call it from TsmPluginStart or later, on any thread. The strings are
    // copied, so the mod can return an error and be unloaded.
    // Returns 1 if the player will see it in the main menu. Always writes to the loader log
    // if the data is valid.
    int (*reportProblem)(const TsmProblem*);
    // Since 1.21. A sidebar, panel or building button, or a new construction category, with
    // this id uses the PNG at path, not editor/maintab_<id>.png or editor/bottomtab_<id>.png.
    // path is relative to media_soviet, for example "editor/speed_fast.png" (an icon of the game).
    // Call it in TsmPluginStart before the registration of the id. A second call replaces the file.
    // Returns 1 if the choice was recorded. Returns 0 for an invalid id or path, a missing
    // file, a full table (256 shared IDs) or a late call.
    int (*useIcon)(const char* id,const char* path);
    // Since 1.23. Set the number of columns (2..12) of the choices of one button. The number
    // of choices must be a multiple of it, with at most 12 rows. Call it after registerChoices,
    // before the game builds the menu. The first row of the array is always the top row.
    // A second call replaces the value. Without a call the game layout stays.
    int (*setChoiceColumns)(const char* parentId,unsigned columns);
    // Since 1.23. Remove one native button, with its choices, from a native category when the
    // game builds the menu. The button name has 1..63 characters. Maximum 32 requests.
    // Register the replacements first. Missing replacement icons keep the native buttons.
    int (*hideNative)(const char* category,const char* button);
    // Since 1.24. The button shows the choice that the player used last, as native groups do.
    // A click on the button then uses this choice again. A second click while its tool is
    // active opens the group. Call it after registerChoices, before the game builds the menu.
    // The first icon is the icon of the button. A new world load resets it.
    int (*rememberChoice)(const char* parentId);
    // Since 1.26. After registration, before menu creation, set an alternate PNG
    // for a construction button without choices. On each draw, isActive receives
    // the item's userData. Return nonzero for the alternate icon. Do not block.
    int (*setActiveIcon)(const char* id,const char* path,int (*isActive)(void*));
    // Since 1.26.1. Register during startup. The game calls reset on a construction
    // menu rebuild and on return to the main menu. Clear transient data only.
    // Use a unique id (1..63 bytes). Limit 32. Returns 0 on failure.
    int (*registerRepublicReset)(const char* id,void (*reset)(void*),void* data);
} TsmVanillaUIExtenderApi;
