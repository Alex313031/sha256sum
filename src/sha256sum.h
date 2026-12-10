#ifndef SHA256SUM_SHA256SUM_H_
#define SHA256SUM_SHA256SUM_H_

// Main header file

#include "sha256_core.h"

typedef enum errorCode
{
    SUCCESS = 0,

    // main
    MAIN_FAILED_TO_FIND_FILES = 1,

    // parse_args
    PARSE_ARGS_MISSING_PARAMETER = 2,
    PARSE_ARGS_MISSING_SHASUMS_FILE = 3,
    PARSE_ARGS_ALLOCATE_ERROR = 4,

    // calc_hash
    CALC_HASH_FAILED_TO_OPEN_FILE = 5,
    CALC_HASH_FAILED_TO_OPEN_ALG_HANDLE = 6,
    CALC_HASH_FAILED_TO_ALLOCATE_HASH_BUFFER_SIZE = 7,
    CALC_HASH_FAILED_TO_ALLOCATE_HASH_OBJECT = 8,
    CALC_HASH_FAILED_TO_CALC_HASH_LENGTH = 9,
    CALC_HASH_FAILED_TO_ALLOCATE_HASH_BUFFER = 10,
    CALC_HASH_FAILED_TO_CREATE_HASH = 11,
    CALC_HASH_FAILED_TO_READ = 12,
    CALC_HASH_FAILED_TO_HASH = 13,
    CALC_HASH_FAILED_TO_FINISH_HASH = 14,
    CALC_HASH_FAILED_TO_ALLOCATE_FILE_HASH = 15,

    // parse_line
    PARSE_LINE_INVALID_HASH_TOKEN = 16,
    PARSE_LINE_INVALID_HASH_LENGTH = 17,
    PARSE_LINE_INAVLID_FILE = 18,

    // check_sums
    CHECK_SUMS_FAILED_UNSUPPORTED_UTF_16 = 34,
    CHECK_SUMS_FAILED_TO_OPEN_SUM_FILE = 19,
    CHECK_SUMS_LINE_TOO_LONG = 20,
    CHECK_SUMS_FAILED_TO_ALLOCATE_WIDE_BUFFER1 = 21,
    CHECK_SUMS_FAILED_TO_ALLOCATE_FILE_HASH1 = 22,
    CHECK_SUMS_FAILED_TO_ALLOCATE_WIDE_BUFFER2 = 23,
    CHECK_SUMS_FAILED_TO_ALLOCATE_FILE_HASH2 = 24,
    CHECK_SUMS_FAILED_TO_READ = 25,
    CHECK_SUM_CHECKSUM_FAILED = 26,

    // print_hash
    PRINT_HASH_FAILED_GET_FULL_PATH_NAME = 27,
    PRINT_HASH_FAILED_STRING_LENGTH = 28,
    PRINT_HASH_FAILED_STRING_CAT1 = 29,
    PRINT_HASH_FAILED_STRING_CAT2 = 30,
    PRINT_HASH_FAILED_STRING_CAT3 = 31,
    PRINT_HASH_FAILED_STRING_CAT4 = 32,
    PRINT_HASH_FAILED_STRING_CAT5 = 33,
} ErrorCode;

typedef struct file_list
{
    LPWSTR file;
    struct file_list* next;
} FileList;

typedef struct prog_args
{
    FileList* files;
    LPWSTR sumFile;
    BOOL quiet;
    BOOL status;
    BOOL warn;
    BOOL showVersion;
    BOOL showHelp;
    BOOL textMode;
} Args;

// this is required for CppUnitTestFramework
#ifdef __cplusplus
extern "C" {
#endif

// SAL 2 spellings: MinGW leaves __in/__out undefined in C++, where they
// collide with identifiers used inside libstdc++.
ErrorCode ParseArgs(_Out_ Args*, _In_ int, _In_ LPWSTR[]);
void PrintHelp(void);

ErrorCode CalcHash(_In_ Args*, _Out_ LPWSTR*, _In_ LPWSTR);
ErrorCode PrintHash(_In_ Args*, _In_ LPWSTR, _In_ LPWSTR);
ErrorCode VerifyChecksums(_In_ Args*);

void WriteFileUTF8(_In_ HANDLE, _In_ LPWSTR);
void WriteMsg(_In_ HANDLE, _In_ LPWSTR);
WCHAR PathFindSeparator(_In_ LPWSTR, _In_ size_t);
BOOL PathRemoveFileName(_Out_writes_(MAX_PATH) LPWSTR, _In_ LPWSTR);

#ifdef __cplusplus
}
#endif

#endif // SHA256SUM_SHA256SUM_H_
