#pragma once

#include "../runtime/runtime.h"

namespace ew {
// Draws site wireframes through the game's 2D panel immediately before its
// native interface, so native windows cover the terrain preview.
bool InstallGameUnderlay(const TsmHost* host);
// Consume the native main menu draw signal once per game frame.
bool TakeMainMenuDraw();
// True when the screen point lies inside a native game UI sprite/panel drawn
// in the most recent interface pass. Used to keep map tools from claiming UI clicks.
struct NativeUiOcclusionInfo { unsigned rectCount=0,cursorDrawsIgnored=0; int hitIndex=-1; float left=0,top=0,right=0,bottom=0; };
bool NativeUiOccludes(float x,float y,NativeUiOcclusionInfo* info=nullptr);
// Supplies a frame-to-frame Site geometry preview while the user drags a point.
// A null Plan clears the temporary override; it never changes runtime state.
void SetInteractiveSitePreview(uint64_t siteId, const Plan* plan);
// Fixed Blueprint reference preview; value-only, scoped to the current world.
void SetFixedBlueprintPreview(uint64_t generation,std::shared_ptr<const blueprints::Blueprint> value,blueprints::Placement at);
// Highlights the Site point whose row is hovered in the Site editor panel.
void SetHoveredSitePoint(uint64_t siteId, unsigned pointIndex);
// Changes the terrain-preview palette for bright, snow-covered terrain.
void SetWinterWireframeMode(bool enabled);
}
