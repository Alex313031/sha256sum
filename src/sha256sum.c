// Main app entry point

#include "sha256sum.h"

// Whether the program has a console window all to itself, which is what
// happens when it is started from Explorer (double click) instead of from a
// command prompt. Such a window closes the moment the program exits.
static BOOL HasOwnConsole(void)
{
    typedef DWORD (WINAPI *GetConsoleProcessListFn)(LPDWORD, DWORD);

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    GetConsoleProcessListFn getConsoleProcessList;
    CONSOLE_SCREEN_BUFFER_INFO info;

    // with redirected input or output there is nobody to show a window to
    if (!GetConsoleMode(hOut, &mode) || !GetConsoleMode(hIn, &mode))
    {
        return FALSE;
    }

    // Windows XP and later can tell how many processes share the console; a
    // shell that started us would be the second one. Looked up at runtime
    // since the function doesn't exist on NT 4.0 and 2000.
    getConsoleProcessList = (GetConsoleProcessListFn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetConsoleProcessList");
    if (getConsoleProcessList != NULL)
    {
        DWORD processes[2];
        DWORD count = getConsoleProcessList(processes, _countof(processes));
        if (count != 0)
        {
            return count == 1;
        }
    }

    // Otherwise: nothing has been written to a brand new console yet, so the
    // cursor is still in the top left corner. In a command prompt the prompt
    // and the typed command have already moved it.
    if (GetConsoleScreenBufferInfo(hOut, &info))
    {
        return info.dwCursorPosition.X == 0 && info.dwCursorPosition.Y == 0;
    }

    return FALSE;
}

static void WaitForAnyKey(void)
{
    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    INPUT_RECORD record;
    DWORD read;

    WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), L"\r\nPress any key to exit . . . ");

    // drop whatever was typed or clicked before the prompt appeared
    FlushConsoleInputBuffer(hIn);

    while (ReadConsoleInputW(hIn, &record, 1, &read) && read == 1)
    {
        WORD key;

        if (record.EventType != KEY_EVENT || !record.Event.KeyEvent.bKeyDown)
        {
            continue;
        }

        // Shift, Ctrl, Alt and the lock keys on their own don't count
        key = record.Event.KeyEvent.wVirtualKeyCode;
        if (key == VK_SHIFT || key == VK_CONTROL || key == VK_MENU || key == VK_CAPITAL ||
            key == VK_NUMLOCK || key == VK_SCROLL || key == VK_LWIN || key == VK_RWIN)
        {
            continue;
        }
        break;
    }

    WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), L"\r\n");
}

int run(int argc, LPWSTR argv[])
{
    Args args = { 0 };
    ErrorCode parse_result = ParseArgs(&args, argc, argv);

    // error handling from argument parsing
    switch (parse_result)
    {
    case PARSE_ARGS_MISSING_PARAMETER:
    case PARSE_ARGS_MISSING_SHASUMS_FILE:
    case PARSE_ARGS_ALLOCATE_ERROR:
        return parse_result;
    default:
        break;
    }

    // show help for all flags, including the application version
    if (args.showHelp)
    {
        PrintHelp();
        return SUCCESS;
    }

    // show application version
    if (args.showVersion)
    {
        wprintf(L"%ls version %d.%d.%d\n", argv[0], MAJOR_VERSION, MINOR_VERSION, PATCH_VERSION);
        return SUCCESS;
    }

    // since WinAPI only reads binary we don't support text mode
    if (args.textMode)
    {
        wprintf(L"%ls only supports binary mode\n", argv[0]);
        return SUCCESS;
    }

    // run check on checksum file
    if (args.sumFile != NULL)
    {
        return VerifyChecksums(&args);
    }

    // handle all FILE parameters
    if (args.files != NULL)
    {
        FileList* current = args.files;
        while (current != NULL)
        {
            WIN32_FIND_DATA findFileData;
            HANDLE hFind = FindFirstFile(current->file, &findFileData);

            if (hFind == INVALID_HANDLE_VALUE)
            {
                wchar_t msg[MAX_PATH + 100];
                wsprintfW(msg, L"failed to find files for argument '%ls' with error %lu\n", current->file, GetLastError());
                WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), msg);
                return MAIN_FAILED_TO_FIND_FILES;
            }

            do
            {
                ErrorCode printHashStatus = PrintHash(&args, current->file, findFileData.cFileName);
                if (printHashStatus != SUCCESS)
                {
                    FindClose(hFind);
                    return printHashStatus;
                }
            } while (FindNextFile(hFind, &findFileData) != 0);

            FindClose(hFind);

            current = current->next;
        }
        return SUCCESS;
    }

    return SUCCESS;
}

int wmain(int argc, LPWSTR argv[])
{
    // hash through the OS when it can (Vista+), with the built-in SHA-256 otherwise
    Sha256LoadBcrypt();

    // Started without arguments from Explorer (double click): the usage error
    // would vanish with the window, so show the help and keep it open instead.
    if (argc < 2 && HasOwnConsole())
    {
        PrintHelp();
        WaitForAnyKey();
        return PARSE_ARGS_MISSING_PARAMETER;
    }

    return run(argc, argv);
}
