#ifndef SHA256SUM_VERSION_H_
#define SHA256SUM_VERSION_H_

// Windows targeting defines and version constants

#ifndef UNICODE
 #define UNICODE
#endif

#ifndef _UNICODE
 #define _UNICODE
#endif

#if defined(__clang__) && defined(_UNICODE)
 #pragma code_page(65001) // UTF-8
#endif

/* Including SDKDDKVer.h defines the highest available Windows platform.
   If you wish to build your application for a previous Windows platform, include WinSDKVer.h and
   set the _WIN32_WINNT macro to the platform you wish to support before including SDKDDKVer.h. */

#include "winsdkver.h"

#ifndef _WIN32_WINNT
 #define _WIN32_WINNT 0x0400 // Windows NT 4.0
#endif

#ifndef WINVER
 #define WINVER 0x0400 // Same as _WIN32_WINNT above
#endif

#ifndef _WIN64_WINNT
 #define _WIN64_WINNT 0x0502 // Minimum version for 64 bit, Windows Server 2003
#endif

#ifndef _WIN32_IE
 #define _WIN32_IE 0x0400 // Minimum Internet Explorer version for common controls
#endif

#include "sdkddkver.h"

// Macro to convert to string
#if !defined(_STRINGIZER_)
 #define _STRINGIZER_
 #define _STRINGIZER(in) #in
 #define STRINGIZE(in)   _STRINGIZER(in)
  // Wide-string variant: L ## "x" -> L"x". Two levels so the argument expands
 // before the L## paste widens the resulting narrow literal.
 #define _WIDEN(in) L##in
 #define WIDEN(in)  _WIDEN(in)
#endif // !defined(_STRINGIZER_)

// Builds L"major.minor.patch" from a binary's own numbers; each version.h
// defines its VERSION_STRING with this.
#ifndef _VERSION
 // Run stringizer above
 #define _VERSION(major, minor, patch) WIDEN(STRINGIZE(major.minor.patch))
#endif // _VERSION

// Adhere to semver -> semver.org
#define MAJOR_VERSION 2
#define MINOR_VERSION 0
#define PATCH_VERSION 7

#define VERSION_STRING _VERSION(MAJOR_VERSION, MINOR_VERSION, PATCH_VERSION)

#define FILE_DESCRIPT L"SHA-256 Checksum Utility" // File description
#define INTERNAL_NAME L"sha256sum"                // Internal name
#define ORIG_FILENAME L"sha256sum.exe"            // Original file name
#define PRODUCT_NAME  L"SHA256Sum"                // Product name

#ifndef VS_FF_RELEASE
 #define VS_FF_RELEASE 0x00000000L
#endif

// Vendor strings shared by every binary's VERSIONINFO
#define COMMENTS        L"https://github.com/Alex313031/sha256sum" // Project GitHub URL
#define COMPANYNAME     L"Alex313031"                              // My developer name
#define TRADEMARKS      L"Unlicense"                               // License
#define LEGAL_COPYRIGHT L"\251 2026 apollo7321 and Alex313031"     // Copyright

#endif // SHA256SUM_VERSION_H_
