// Test-only settings implementation for the original Windows synthetic
// inspector regression. Its LogWorkforce calls explicitly request diagnostics.
#include "../src/core/user_settings.h"
namespace ew { bool BoundaryDebugEnabled() noexcept { return true; } }
