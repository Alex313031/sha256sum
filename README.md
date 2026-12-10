# sha256sum for Windows

The built-in certutil utility in CMD is not ideal for use in a Dockerfile, primarily because it prints out multiple lines and lacks a -c option for file verification. To avoid relying on third-party solutions from unknown authors, I've created my own sha256sum.exe utility.

## Building sha256sum.exe

There are three ways to build the program. All of them compile the same sources in _src/_.

The same binary runs on everything from Windows NT 4.0 to current Windows: it hashes through the OS (`bcrypt.dll`) where that exists and with its own SHA-256 implementation where it doesn't. See [SHA-256 backend](#sha-256-backend). The MinGW builds target Windows NT 4.0 and later, see [Running on Windows NT 4.0](#running-on-windows-nt-40).

| Build                   | Toolchain                    | Files                       |
| ----------------------- | ---------------------------- | --------------------------- |
| [MSVC](#msvc)           | Visual Studio (MSBuild)      | _Makefile_, _sha256sum.sln_ |
| [MinGW](#mingw)         | i686 MinGW-w64 and GNU make  | _GNUmakefile_               |
| [GN-Legacy](#gn-legacy) | GN-Legacy (MinGW GCC/Clang)  | _BUILD.gn_                  |

### MSVC

The _Makefile_ is an NMAKE wrapper around `msbuild` and the Solution file. It was developed with VS 2022.

1. Open the _x64 Native Tools Command Prompt for VS 2022_.
2. Navigate to the folder containing the Makefile.
3. Run `nmake`.

| Command       | Result                                                          |
| ------------- | --------------------------------------------------------------- |
| `nmake`       | Release build, written to `bin\x64\Release\sha256sum.exe`       |
| `nmake debug` | Debug build                                                     |
| `nmake test`  | builds everything and runs the unit tests with `vstest.console` |
| `nmake clean` | removes the Debug and Release build output                      |

Alternatively, run `msbuild sha256sum.sln` yourself or open the Solution file in the Visual Studio IDE.

### MinGW

The _GNUmakefile_ builds a 32 bit executable for Windows NT 4.0 and later with i686 MinGW-w64, either cross compiled from Linux or natively on Windows. GNU make picks it over the NMAKE _Makefile_ automatically.

1. Make sure `i686-w64-mingw32-gcc`, `i686-w64-mingw32-g++` and `i686-w64-mingw32-windres` are in your `PATH`.
2. Navigate to the folder containing the GNUmakefile.
3. Run `make`.

| Command                | Result                                                              |
| ---------------------- | ------------------------------------------------------------------- |
| `make`                 | Release build, written to `out/mingw/Release/sha256sum.exe`         |
| `make BUILDTYPE=Debug` | Debug build, written to `out/mingw/Debug/sha256sum.exe`             |
| `make test`            | builds and runs the unit tests (through `wine` when not on Windows) |
| `make clean`           | removes `out/mingw`                                                 |

If your MinGW tools have no `i686-w64-mingw32-` prefix, run `make CROSS=`. To run the tests with something other than Wine, set `RUNNER`, e.g. `make test RUNNER=`.

### GN-Legacy

The _BUILD.gn_ file builds the program with [GN-Legacy](https://github.com/Alex313031/gn-legacy).

1. Check this repository out as `src/sha256sum` inside a GN-Legacy checkout and add `"sha256sum:sha256sum_all"` to `src/BUILD.gn`.
2. Set `winver = "NT4"` (or newer) in the _args.gn_ of your output directory.
3. Run `./ninja -C out/<dir> sha256sum_all`.

This produces `sha256sum.exe` and `sha256sum_test/sha256sum_test.exe`.

### SHA-256 backend

_src/sha256_core.c_ has two implementations of SHA-256, and the program picks one when it starts:

| Backend  | Used when                               | Description                                             |
| -------- | --------------------------------------- | ------------------------------------------------------- |
| bcrypt   | the OS has `bcrypt.dll` (Windows Vista+) | hashes through the OS with CNG, the original code path  |
| built-in | everywhere else                         | self-contained SHA-256, no extra DLLs                   |

Nothing links against `bcrypt.dll`. At startup the program tries to load it from the system directory and looks up the functions it needs with `GetProcAddress`; the module handle and function pointers are kept for the rest of the run. If the DLL or any of the functions is missing, or the OS implementation can't be set up for a file, the built-in implementation is used instead. Both produce the same hashes.

To leave the `bcrypt.dll` lookup out and always use the built-in implementation, define `SHA256_NO_BCRYPT` at build time:

| Build     | Always use the built-in implementation      |
| --------- | ------------------------------------------- |
| MSVC      | `set CL=/DSHA256_NO_BCRYPT` before `nmake`  |
| MinGW     | `make NO_BCRYPT=1`, written to `out/mingw/<BUILDTYPE>-nobcrypt` |
| GN-Legacy | `sha256_no_bcrypt = true` in _args.gn_      |

### Running on Windows NT 4.0

Windows NT 4.0 is expected to have Service Pack 6 and Internet Explorer 4.0 or later with the Windows Desktop Update installed. Among other things that provides `shlwapi.dll`, which the program needs and a bare Windows NT 4.0 install doesn't have.

### Unit tests

The tests in _tests/_ are written against Visual Studio's CppUnitTest framework, which the MSVC build uses directly. The MinGW and GN-Legacy builds compile the same tests into a console program, `sha256sum_test.exe`, using the small stand-in for that framework in _tests/gn/_. It runs the whole suite with the built-in SHA-256 and, when the OS has `bcrypt.dll`, a second time through that. Its exit code is the number of failed tests.

## Usage

```bash
sha256sum [OPTION]... [FILE]...
```

| Option             | Description                                                                             |
| ------------------ | --------------------------------------------------------------------------------------- |
| -c, --check <FILE> | read checksums from the FILE and check them, input must be UTF-8 encoded                |
| -b, --binary       | read in binary mode, this is default                                                    |
| -t, --text         | read in text mode, fails because WinAPI's ReadFile/CreateFile only reads in binary mode |
| -q, --quiet        | don't print OK, just FAILED if checks fail                                              |
| -s, --status       | don't print anything, just return status code                                           |
| -w, --warn         | shows SHA256SUMS errors                                                                 |
| -v, --version      | shows program's version                                                                 |
| -h, --help         | shows the program's version and help for all options                                    |

When the program is started without arguments from Explorer (for example by double clicking it), it shows the same help and waits for a key press before its console window closes. Started without arguments from a command prompt, it prints a short usage message and exits with code 2.

### Examples

Here's how to use the utility:

```bash
sha256sum.exe myText.txt
sha256sum.exe *.txt
sha256sum.exe hello.txt world.txt
sha256sum.exe *.txt > SHA256SUMS
sha256sum.exe -c SHA256SUMS
```

### Exit Codes

| Code | Name                                          | Description                                                                |
| ---- | --------------------------------------------- | -------------------------------------------------------------------------- |
| 1    | MAIN_FAILED_TO_FIND_FILES                     | WinAPI's FindFirstFile was not able to find files wth given FILE arguments |
| 2    | PARSE_ARGS_MISSING_PARAMETER                  | too few arguments, at least 1 is required                                  |
| 3    | PARSE_ARGS_MISSING_SHASUMS_FILE               | -c argument found but missing following sum file, `-c <FILE>`              |
| 4    | PARSE_ARGS_ALLOCATE_ERROR                     | memory allocation failed for file list, memory low?                        |
| 5    | CALC_HASH_FAILED_TO_OPEN_FILE                 | failed to open FILE, check permissions, if file exists                     |
| 6    | CALC_HASH_FAILED_TO_OPEN_ALG_HANDLE           | failed to open algorithm handle[1]                                         |
| 7    | CALC_HASH_FAILED_TO_ALLOCATE_HASH_BUFFER_SIZE | failed to calculate hash buffer size[1]                                    |
| 8    | CALC_HASH_FAILED_TO_ALLOCATE_HASH_OBJECT      | failed to allocate hash object[1]                                          |
| 9    | CALC_HASH_FAILED_TO_CALC_HASH_LENGTH          | failed to calculate hash length[1]                                         |
| 10   | CALC_HASH_FAILED_TO_ALLOCATE_HASH_BUFFER      | failed to allocate hash buffer[1]                                          |
| 11   | CALC_HASH_FAILED_TO_CREATE_HASH               | failed to create hash[1]                                                   |
| 12   | CALC_HASH_FAILED_TO_READ                      | failed to read from given FILE                                             |
| 13   | CALC_HASH_FAILED_TO_HASH                      | failed to hash[1]                                                          |
| 14   | CALC_HASH_FAILED_TO_FINISH_HASH               | failed to finish hash[1]                                                   |
| 15   | CALC_HASH_FAILED_TO_ALLOCATE_FILE_HASH        | failed to allocate memory for file hash, check your memory                 |
| 16   | PARSE_LINE_INVALID_HASH_TOKEN                 | invalid hash token may happen if the line does not contain spaces          |
| 17   | PARSE_LINE_INVALID_HASH_LENGTH                | fails when the token is not 64 characters long                             |
| 18   | PARSE_LINE_INAVLID_FILE                       | fails if the file does not have a second string after the space(s)         |
| 19   | CHECK_SUMS_FAILED_TO_OPEN_SUM_FILE            | failed to open -c FILE                                                     |
| 20   | CHECK_SUMS_LINE_TOO_LONG                      | line in sum file is longer exceeds internal buffer (1024)                  |
| 21   | CHECK_SUMS_FAILED_TO_ALLOCATE_WIDE_BUFFER1    | line buffer allocation for UTF-16 failed                                   |
| 22   | CHECK_SUMS_FAILED_TO_ALLOCATE_FILE_HASH1      | file hash object allocation failed                                         |
| 23   | CHECK_SUMS_FAILED_TO_ALLOCATE_WIDE_BUFFER2    | line buffer allocation for UTF-16 failed[2]                                |
| 24   | CHECK_SUMS_FAILED_TO_ALLOCATE_FILE_HASH2      | file hash object allocation failed[2]                                      |
| 25   | CHECK_SUMS_FAILED_TO_READ                     | failed to read from -c FILE                                                |
| 26   | CHECK_SUM_CHECKSUM_FAILED                     | checksum verification failed                                               |
| 27   | PRINT_HASH_FAILED_GET_FULL_PATH_NAME          | failed to determine absolute path of file                                  |
| 28   | PRINT_HASH_FAILED_STRING_LENGTH               | failed to determine string length for printing hashes                      |
| 29   | PRINT_HASH_FAILED_STRING_CAT1                 | failed to concatenate relative paths for printing hashes                   |
| 30   | PRINT_HASH_FAILED_STRING_CAT2                 | failed to concatenate relative paths for printing hashes                   |

[1] This should never occur. sha256sum.exe uses Microsoft's Cryptography API: Next Generation (CNG) with fixed values. If this happens the system is probably missing the CNG.

[2] There is a duplication for parsing the file when the end of file is not reached yet and for the remaining characters that are still in the read buffer.

## Design Decisions

I made several decisions regarding the APIs used in the code:

- **OpenSSL's EVP Functions**: My initial attempt involved using these, but I encountered issues with static linking.
- **Go Implementation**: Resulted in a larger file size than desired.
- **CNG and Windows API**: The current implementation uses these native APIs to minimize dependencies and file size.
