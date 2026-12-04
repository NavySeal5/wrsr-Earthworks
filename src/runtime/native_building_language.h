#pragma once
struct TsmHost;
namespace ew {
// Candidate, independent of terrain and overlay settings. Install at plugin Start.
bool InstallNativeBuildingLanguage(const TsmHost* host);
}
