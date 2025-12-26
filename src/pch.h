// pch.h: This is a precompiled header file.
// Files listed below are compiled only once, improving build performance for future builds.
// This also affects IntelliSense performance, including code completion and many code browsing features.
// However, files listed here are ALL re-compiled if any one of them is updated between builds.
// Do not add files here that you will be updating frequently as this negates the performance advantage.

#ifndef PCH_H
#define PCH_H

// Add headers that you want to pre-compile here
#include "framework.h"

// Windows Headers
#include <windows.h>
#include <winhttp.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

// Standard C++ Headers
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <exception>
#include <memory>

// Third-party Headers
#include <nlohmann/json.hpp>

// EuroScope SDK
#include "EuroScopePlugIn.h"

#endif //PCH_Hwindows.h>