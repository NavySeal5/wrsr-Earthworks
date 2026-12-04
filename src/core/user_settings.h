#pragma once
#include "ui_layout.h"

namespace ew {

void LoadGlobalSettings();
void SaveGlobalSettings();
ui_layout::Layout GetUiLayout() noexcept;
void SetUiLayout(const ui_layout::Layout& layout);
bool BoundaryDebugEnabled() noexcept;
struct LauncherPosition { int x = -1, y = -1; };
LauncherPosition GetLauncherPosition() noexcept;
void SetLauncherPosition(LauncherPosition position) noexcept;
float ConstructionSpeedMultiplier() noexcept;
void SetConstructionSpeedMultiplier(float value) noexcept;
bool HighContrastColors() noexcept;
void SetHighContrastColors(bool enabled) noexcept;
bool DistanceBasedFacilityContribution() noexcept;
void SetDistanceBasedFacilityContribution(bool enabled) noexcept;
int CloseFacilityDistanceMeters() noexcept;
int MediumFacilityDistanceMeters() noexcept;
int FarFacilityDistanceMeters() noexcept;
void SetFacilityDistanceThresholds(int closeMeters,int mediumMeters,int farMeters) noexcept;
double FacilityDistanceContribution(double distanceMeters) noexcept;

}
