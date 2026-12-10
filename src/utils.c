// Utility functions

#include "sha256sum.h"

#define HASH_LENGTH 64
#define READ_BUFFER_SIZE 65536
#define LINE_BUFFER_SIZE 1024
#define MAX_PRINT_MSG_LENGTH 200

WCHAR msg[1024];

typedef struct file_hash_t
{
    LPWSTR file;
    LPWSTR hash;
    struct file_hash_t* next;
} FileHash;

void RemoveBinaryPrefix(LPWSTR str)
{
    if (str[0] == L'*')
    {
        // Shift all characters one position to the left
        for (int i = 0; str[i] != L'\0'; ++i)
        {
            str[i] = str[i + 1];
        }
    }
}

// Prints why hashing failed and maps the failure to the program's exit code.
// Only hashing through bcrypt.dll can fail.
static ErrorCode ReportHashError(__in Args* args, Sha256Status hashStatus, long osStatus)
{
    ErrorCode status;
    LPCWSTR format;

    if (hashStatus == SHA256_FAILED_TO_HASH)
    {
        status = CALC_HASH_FAILED_TO_HASH;
        format = L"data hashing failed: %ld\r\n";
    }
    else
    {
        status = CALC_HASH_FAILED_TO_FINISH_HASH;
        format = L"hash finalization failed: %ld\r\n";
    }

    if (!args->status)
    {
        HRESULT hr = StringCchPrintfW(msg, _countof(msg), format, osStatus);
        if (SUCCEEDED(hr))
        {
            WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
        }
    }

    return status;
}

ErrorCode CalcHash(__in Args* args, __out LPWSTR* file_hash, __in LPWSTR file)
{
    static BYTE buffer[READ_BUFFER_SIZE];

    ErrorCode status = SUCCESS;
    HANDLE hFile;
    DWORD dwBytesRead;
    Sha256Ctx ctx;
    Sha256Status hashStatus;
    BYTE digest[SHA256_DIGEST_SIZE];

    *file_hash = NULL;

    RemoveBinaryPrefix(file);

    // open file
    hFile = CreateFileW(file,
                        GENERIC_READ,
                        FILE_SHARE_READ,
                        NULL,                  // Default security
                        OPEN_EXISTING,
                        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
                        NULL);
    if (hFile == INVALID_HANDLE_VALUE)
    {
        if (!args->status)
        {
            HRESULT hr = StringCchPrintfW(msg,
                                          _countof(msg),  // Size of buffer in characters
                                          L"failed to open file '%ls' with error: %lu\r\n",
                                          file, GetLastError());
            if (SUCCEEDED(hr))
            {
                WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
            }
        }
        return CALC_HASH_FAILED_TO_OPEN_FILE;
    }

    Sha256Init(&ctx);

    while (TRUE)
    {
        if (!ReadFile(hFile, buffer, sizeof(buffer), &dwBytesRead, NULL))
        {
            if (!args->status)
            {
                HRESULT hr = StringCchPrintfW(msg,
                                              _countof(msg),
                                              L"read file failed: %lu\r\n",
                                              GetLastError());
                if (SUCCEEDED(hr))
                {
                    WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
                }
            }
            status = CALC_HASH_FAILED_TO_READ;
            goto Cleanup;
        }

        if (dwBytesRead == 0)
        {
            break;
        }

        hashStatus = Sha256Update(&ctx, buffer, dwBytesRead);
        if (hashStatus != SHA256_OK)
        {
            status = ReportHashError(args, hashStatus, ctx.osStatus);
            goto Cleanup;
        }
    }

    hashStatus = Sha256Final(&ctx, digest);
    if (hashStatus != SHA256_OK)
    {
        status = ReportHashError(args, hashStatus, ctx.osStatus);
        goto Cleanup;
    }

    // Output the hash
    *file_hash = malloc((SHA256_DIGEST_SIZE * 2 + 1) * sizeof(WCHAR));
    if (*file_hash == NULL)
    {
        if (!args->status)
        {
            HRESULT hr = StringCchPrintfW(msg,
                                          _countof(msg),
                                          L"memory allocation for file hash failed\r\n");
            if (SUCCEEDED(hr))
            {
                WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
            }
        }
        status = CALC_HASH_FAILED_TO_ALLOCATE_FILE_HASH;
        goto Cleanup;
    }

    for (DWORD i = 0; i < SHA256_DIGEST_SIZE; i++)
    {
        StringCchPrintfW((*file_hash) + i * 2, 3, L"%02x", digest[i]);
    }

Cleanup:
    Sha256Free(&ctx);
    CloseHandle(hFile);

    return status;
}

void WriteFileUTF8(__in HANDLE handle, __in LPWSTR msg)
{
    int utf8Size = WideCharToMultiByte(CP_UTF8, 0, msg, -1, NULL, 0, NULL, NULL);
    if (utf8Size > 0)
    {
        LPSTR utf8Msg = (LPSTR)malloc(utf8Size);
        if (utf8Msg)
        {
            // lpNumberOfBytesWritten must not be NULL before Windows 8
            DWORD written = 0;

            // convert UTF-16 to UTF-8
            WideCharToMultiByte(CP_UTF8, 0, msg, -1, utf8Msg, utf8Size, NULL, NULL);
            WriteFile(handle, utf8Msg, utf8Size - 1, &written, NULL); // -1 to not write the null terminator
            free(utf8Msg);
        }
    }
}

// writes UTF-16 to a console, or UTF-8 when the handle is redirected to a file or pipe
void WriteMsg(__in HANDLE handle, __in LPWSTR msg)
{
    DWORD mode;
    if (GetConsoleMode(handle, &mode))
    {
        DWORD written = 0;
        WriteConsoleW(handle, msg, lstrlenW(msg), &written, NULL);
    }
    else
    {
        WriteFileUTF8(handle, msg);
    }
}

ErrorCode PrintHash(__in Args* args, __in LPWSTR userInputFilePath, __in LPWSTR fileName)
{
    // get full path from user input path, remove the file and append fileName so we get
    // a clean absolute file path
    WCHAR absPath[MAX_PATH];
    if (GetFullPathNameW(userInputFilePath, MAX_PATH, absPath, NULL) == 0)
    {
        return PRINT_HASH_FAILED_GET_FULL_PATH_NAME;
    }

    PathRemoveFileSpecW(absPath);

    WCHAR absFilePath[MAX_PATH];
    PathCombineW(absFilePath, absPath, fileName);

    // now calculate the file hash using the absolute file path we just constructed
    LPWSTR hash = NULL;
    ErrorCode ok = CalcHash(args, &hash, absFilePath);
    if (hash != NULL && ok == SUCCESS)
    {
        // depending whether it is a relative or an absolute path the output needs to be different to
        // immitade the output of sha256sum from Linux
        BOOL isRel = PathIsRelativeW(userInputFilePath);
        if (isRel == TRUE)
        {
            size_t userInputFilePathLen;
            if (FAILED(StringCchLengthW(userInputFilePath, MAX_PATH, &userInputFilePathLen)))
            {
                return PRINT_HASH_FAILED_STRING_LENGTH;
            }
            WCHAR inputPath[MAX_PATH];
            BOOL containsPath = PathRemoveFileName(inputPath, userInputFilePath);

            // if the user passed a relative file without a .\ or ..\ and other prefixes
            if (containsPath == FALSE)
            {
                HRESULT hr = StringCchPrintfW(msg,
                                              _countof(msg),
                                              L"%ls *%ls\r\n",
                                              hash, fileName);
                if (FAILED(hr))
                {
                    return PRINT_HASH_FAILED_STRING_CAT3;
                }
                WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), msg);
            }
            // if the user passed a relative file with .\, ..\ and so on, we
            // need to concatenate the inputFilePath and the given fileName
            else
            {
                WCHAR inputFilePath[MAX_PATH] = { 0 };
                StringCchCopyW(inputFilePath, MAX_PATH, inputPath);

                WCHAR separator = PathFindSeparator(userInputFilePath, userInputFilePathLen);
                size_t len = lstrlenW(inputFilePath);
                if (len+1 > MAX_PATH)
                {
                    return PRINT_HASH_FAILED_STRING_CAT1;
                }
                inputFilePath[len] = separator;

                if (FAILED(StringCchCatW(inputFilePath, MAX_PATH, fileName)))
                {
                    return PRINT_HASH_FAILED_STRING_CAT2;
                }

                HRESULT hr = StringCchPrintfW(msg,
                                              _countof(msg),
                                              L"%ls *%ls\r\n",
                                              hash, inputFilePath);
                if (FAILED(hr))
                {
                    return PRINT_HASH_FAILED_STRING_CAT4;
                }
                WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), msg);
            }
        }
        // in case of an absolute path the absolute path shall be used
        else
        {
            HRESULT hr = StringCchPrintfW(msg,
                                          _countof(msg),
                                          L"%ls *%ls\r\n",
                                          hash, absFilePath);
            if (FAILED(hr))
            {
                return PRINT_HASH_FAILED_STRING_CAT5;
            }
            WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), msg);
        }
    }
    return SUCCESS;
}

ErrorCode ParseLine(__in Args* args, __out FileHash* fh, __in int line_num, __in LPWSTR line)
{
    LPWSTR tokContext = NULL;
    LPWSTR delim = L" ";

    fh->hash = wcstok_s(line, delim, &tokContext);
    if (fh->hash == NULL)
    {
        if (!args->status && args->warn)
        {
            HRESULT hr = StringCchPrintfW(msg,
                                          _countof(msg),
                                          L"invalid hash on line %d\r\n",
                                          line_num);
            if (SUCCEEDED(hr))
            {
                WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
            }
        }
        return PARSE_LINE_INVALID_HASH_TOKEN;
    }

    if (wcslen(fh->hash) != HASH_LENGTH)
    {
        if (!args->status && args->warn)
        {
            HRESULT hr = StringCchPrintfW(msg,
                                          _countof(msg),
                                          L"invalid hash on line %d\r\n",
                                          line_num);
            if (SUCCEEDED(hr))
            {
                WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
            }
        }
        return PARSE_LINE_INVALID_HASH_LENGTH;
    }

    fh->file = wcstok_s(NULL, delim, &tokContext);
    if (fh->file == NULL)
    {
        if (!args->status && args->warn)
        {
            HRESULT hr = StringCchPrintfW(msg,
                                          _countof(msg),
                                          L"invalid hash on line %d\r\n",
                                          line_num);
            if (SUCCEEDED(hr))
            {
                WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
            }
        }
        return PARSE_LINE_INAVLID_FILE;
    }

    return SUCCESS;
}

BOOL IsUTF16File(LPCWSTR filePath)
{
    BOOL isUTF16 = FALSE;
    HANDLE hFile = CreateFileW(filePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hFile != INVALID_HANDLE_VALUE)
    {
        BYTE bom[2];
        DWORD bytesRead;

        if (ReadFile(hFile, bom, sizeof(bom), &bytesRead, NULL))
        {
            // check for UTF-16 header
            if ((bom[0] == 0xFF && bom[1] == 0xFE) || (bom[0] == 0xFE && bom[1] == 0xFF))
            {
                isUTF16 = TRUE;
            }
        }

        CloseHandle(hFile);
    }

    return isUTF16;
}

ErrorCode VerifyChecksums(__in Args* args)
{
    ErrorCode status = SUCCESS;
    HANDLE hFile = NULL;
    CHAR buffer[LINE_BUFFER_SIZE] = { 0 };
    CHAR lineBuffer[LINE_BUFFER_SIZE] = { 0 };
    DWORD dwBytesRead;
    BOOL readFailed = FALSE;
    DWORD readError = 0;
    UINT lineIndex = 0;
    int lineNum = 1;
    FileHash* head = NULL;
    FileHash* current = NULL;

    BOOL isUTF16 = IsUTF16File(args->sumFile);
    if (isUTF16)
    {
        return CHECK_SUMS_FAILED_UNSUPPORTED_UTF_16;
    }

    // open file
    hFile = CreateFileW(args->sumFile,         // File name
                        GENERIC_READ,          // Open for reading
                        FILE_SHARE_READ,       // No sharing
                        NULL,                  // Default security
                        OPEN_EXISTING,         // Existing file only
                        FILE_ATTRIBUTE_NORMAL, // Normal file
                        NULL);
    if (hFile == INVALID_HANDLE_VALUE)
    {
        if (!args->status)
        {
            HRESULT hr = StringCchPrintfW(msg,
                                          _countof(msg),
                                          L"failed to open file: %lu\r\n",
                                          GetLastError());
            if (SUCCEEDED(hr))
            {
                WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
            }
        }
        status = CHECK_SUMS_FAILED_TO_OPEN_SUM_FILE;
        goto Cleanup;
    }

    while (TRUE)
    {
        if (!ReadFile(hFile, buffer, LINE_BUFFER_SIZE, &dwBytesRead, NULL))
        {
            readFailed = TRUE;
            readError = GetLastError();
            break;
        }
        if (dwBytesRead == 0)
        {
            break;
        }

        for (UINT i = 0; i < dwBytesRead; i++)
        {
            if (buffer[i] != '\n')
            {
                if (lineIndex < LINE_BUFFER_SIZE - 1)
                {
                    lineBuffer[lineIndex++] = buffer[i];
                }
                else
                {
                    if (!args->status)
                    {
                        HRESULT hr = StringCchPrintfW(msg,
                                                      _countof(msg),
                                                      L"line %d too long, max size: %du\r\n",
                                                      lineNum, LINE_BUFFER_SIZE);
                        if (SUCCEEDED(hr))
                        {
                            WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
                        }
                    }
                    status = CHECK_SUMS_LINE_TOO_LONG;
                    goto Cleanup;
                }
            }
            else
            {
                // check if \r is at the end and replace it with \0
                if (lineIndex > 0 && lineBuffer[lineIndex - 1] == '\r')
                {
                    lineBuffer[lineIndex - 1] = '\0';
                }
                // add \0 in case there was no \r
                lineBuffer[lineIndex] = '\0';

                int reqSize = MultiByteToWideChar(CP_UTF8, 0, lineBuffer, lineIndex, NULL, 0);
                LPWSTR wideBuffer = malloc(sizeof(WCHAR) * (reqSize + 1));
                if (wideBuffer == NULL)
                {
                    if (!args->status)
                    {
                        HRESULT hr = StringCchPrintfW(msg,
                                                      _countof(msg),
                                                      L"failed to allocate memory for wideBuffer1 for line %d\r\n",
                                                      lineNum);
                        if (SUCCEEDED(hr))
                        {
                            WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
                        }
                    }
                    status = CHECK_SUMS_FAILED_TO_ALLOCATE_WIDE_BUFFER1;
                    goto Cleanup;
                }
                MultiByteToWideChar(CP_UTF8, 0, lineBuffer, lineIndex, wideBuffer, reqSize);
                wideBuffer[reqSize] = L'\0';

                FileHash* fh = malloc(sizeof(FileHash));
                if (fh == NULL)
                {
                    if (!args->status)
                    {
                        HRESULT hr = StringCchPrintfW(msg,
                                                      _countof(msg),
                                                      L"failed to allocate memory for fh1 for line %d\r\n",
                                                      lineNum);
                        if (SUCCEEDED(hr))
                        {
                            WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
                        }
                    }
                    status = CHECK_SUMS_FAILED_TO_ALLOCATE_FILE_HASH1;
                    goto Cleanup;
                }
                fh->next = NULL;

                if (reqSize == 0 || wcslen(wideBuffer) == 0)
                {
                    if (!args->status)
                    {
                        HRESULT hr = StringCchPrintfW(msg,
                                                      _countof(msg),
                                                      L"skip empty line %d\r\n",
                                                      lineNum);
                        if (SUCCEEDED(hr))
                        {
                            WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
                        }
                    }
                    free(fh);
                }
                else
                {
                    ErrorCode parseResult = ParseLine(args, fh, lineNum, wideBuffer);
                    if (parseResult != SUCCESS)
                    {
                        free(fh);
                        status = parseResult;
                        goto Cleanup;
                    }
                    else
                    {
                        if (head == NULL)
                        {
                            head = fh;
                        }
                        else
                        {
                            current->next = fh;
                        }
                        current = fh;
                    }
                }

                lineIndex = 0;
                lineNum++;
            }
        }
    }

    // last line withtout trailing line break
    if (lineIndex > 0)
    {
        if (lineBuffer[lineIndex - 1] == '\r')
        {
            lineBuffer[lineIndex - 1] = '\0';
        }
        lineBuffer[lineIndex] = '\0';

        int reqSize = MultiByteToWideChar(CP_UTF8, 0, lineBuffer, lineIndex, NULL, 0);
        LPWSTR wideBuffer = malloc(sizeof(WCHAR) * (reqSize + 1));
        if (wideBuffer == NULL)
        {
            if (!args->status)
            {
                HRESULT hr = StringCchPrintfW(msg,
                                              _countof(msg),
                                              L"failed to allocate memory for wideBuffer2 for line %d\r\n",
                                              lineNum);
                if (SUCCEEDED(hr))
                {
                    WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
                }
            }
            status = CHECK_SUMS_FAILED_TO_ALLOCATE_WIDE_BUFFER2;
            goto Cleanup;
        }
        MultiByteToWideChar(CP_UTF8, 0, lineBuffer, lineIndex, wideBuffer, reqSize);
        wideBuffer[reqSize] = L'\0';

        FileHash* fh = malloc(sizeof(struct file_hash_t));
        if (fh == NULL)
        {
            if (!args->status)
            {
                HRESULT hr = StringCchPrintfW(msg,
                                              _countof(msg),
                                              L"failed to allocate memory for fh2 for line %d\r\n",
                                              lineNum);
                if (SUCCEEDED(hr))
                {
                    WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
                }
            }
            status = CHECK_SUMS_FAILED_TO_ALLOCATE_FILE_HASH2;
            goto Cleanup;
        }
        fh->next = NULL;

        if (reqSize == 0 || wcslen(wideBuffer) == 0)
        {
            if (!args->status)
            {
                HRESULT hr = StringCchPrintfW(msg,
                                              _countof(msg),
                                              L"skip empty line %d\r\n",
                                              lineNum);
                if (SUCCEEDED(hr))
                {
                    WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
                }
            }
        }
        else
        {
            ErrorCode parseResult = ParseLine(args, fh, lineNum, wideBuffer);
            if (parseResult != SUCCESS)
            {
                free(fh);
                status = parseResult;
                goto Cleanup;
            }
            else
            {
                if (head == NULL)
                {
                    head = fh;
                }
                else
                {
                    current->next = fh;
                }
                current = fh;
            }
        }
    }

    if (readFailed)
    {
        if (!args->status)
        {
            HRESULT hr = StringCchPrintfW(msg,
                                          _countof(msg),
                                          L"file read failed: %lu\r\n",
                                          readError);
            if (SUCCEEDED(hr))
            {
                WriteMsg(GetStdHandle(STD_ERROR_HANDLE), msg);
            }
        }
        status = CHECK_SUMS_FAILED_TO_READ;
        goto Cleanup;
    }

    current = head;
    while (current != NULL)
    {
        LPWSTR file_hash = NULL;
        ErrorCode calcResult = CalcHash(args, &file_hash, current->file);
        if (calcResult != SUCCESS)
        {
            status = calcResult;
            goto Cleanup;
        }

        if (wcscmp(current->hash, file_hash) == 0)
        {
            if (!args->status && !args->quiet)
            {
                HRESULT hr = StringCchPrintfW(msg,
                                              _countof(msg),
                                              L"%ls: OK\r\n",
                                              current->file);
                if (SUCCEEDED(hr))
                {
                    WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), msg);
                }
            }
        }
        else
        {
            if (!args->status)
            {
                HRESULT hr = StringCchPrintfW(msg,
                                              _countof(msg),
                                              L"%ls: FAILED\r\n", 
                                              current->file);
                if (SUCCEEDED(hr))
                {
                    WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), msg);
                }
            }
            status = CHECK_SUM_CHECKSUM_FAILED;
        }

        current = current->next;
    }

    if (!args->status && status == CHECK_SUM_CHECKSUM_FAILED)
    {
        HRESULT hr = StringCchPrintfW(msg,
                                      _countof(msg),
                                      L"checksum failed\r\n");
        if (SUCCEEDED(hr))
        {
            WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), msg);
        }
    }

Cleanup:
    if (hFile != NULL && hFile != INVALID_HANDLE_VALUE)
    {
        CloseHandle(hFile);
    }

    // clean file_hashes
    if (head != NULL)
    {
        current = head;
        FileHash* next = NULL;
        while (current != NULL)
        {
            next = current->next;
            free(current);
            current = next;
        }
    }

    return status;
}

WCHAR PathFindSeparator(__in LPWSTR filePath, __in size_t filePathLen)
{
    for (size_t i = 0; i < filePathLen; i++)
    {
        if (filePath[i] == L'/' || filePath[i] == L'\\')
        {
            return filePath[i];
        }
    }
    return L'\\'; // return windows default if none found
}

BOOL PathRemoveFileName(__out_ecount(MAX_PATH) LPWSTR dst, __in LPWSTR src)
{
    LPWSTR lastSlash = wcsrchr(src, L'/');
    LPWSTR lastBackslash = wcsrchr(src, L'\\');

    // If no path separator was found this function fails
    if (lastSlash == NULL && lastBackslash == NULL)
    {
        StringCchCopyW(dst, MAX_PATH, L"");
        return FALSE;
    }

    LPWSTR lastSeparator = (lastSlash > lastBackslash) ? lastSlash : lastBackslash;
    size_t length = lastSeparator - src;
    HRESULT hr = StringCchCopyNW(dst, length + 1, src, length);
    return SUCCEEDED(hr) ? TRUE : FALSE;
}
