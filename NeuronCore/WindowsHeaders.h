#pragma once

// The one header that owns the Windows macro family (AGENTS.md section 4). Nothing else in the tree,
// and no project file, defines any of these: two owners of one macro is C4005, and /WX makes that
// fatal. Include this header wherever <windows.h> is needed, and never <windows.h> directly.

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define NOMCX
#define NOSERVICE
#define NOHELP

#include <windows.h>
