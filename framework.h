// ═══════════════════════════════════════════════════════════════════
// framework.h  —  MFC Framework Header
// YOU DO NOT NEED TO MODIFY THIS FILE.
//
// Sets Windows version targets and includes core MFC headers.
// _WIN32_WINNT = 0x0A00 means Windows 10+.
// ═══════════════════════════════════════════════════════════════════

#pragma once

#define WIN32_LEAN_AND_MEAN   // Exclude rarely-used Windows headers
#define VC_EXTRA_LEAN         // Trim down even further

// Windows version targeting
#ifndef WINVER
#define WINVER 0x0A00         // Windows 10
#endif

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00   // Windows 10
#endif

#ifndef _WIN32_WINDOWS
#define _WIN32_WINDOWS 0x0410 // Windows 98 (minimum legacy)
#endif

#ifndef _WIN32_IE
#define _WIN32_IE 0x0700      // IE 7.0
#endif

#define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS  // Safer CString construction

#include <afxwin.h>           // MFC core and standard components
#include <afxext.h>           // MFC extensions
#include <afxdialogex.h>      // Extended dialog features
