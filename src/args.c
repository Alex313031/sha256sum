// Command line args handling

#include "sha256sum.h"

void PrintUsage(__in LPWSTR prog, __in_opt LPWSTR message)
{
    if (NULL != message)
    {
        wprintf(L"%ls\n", message);
    } else {
        wprintf(L"\n");
    }

    wchar_t msg[MAX_PATH + 50];
    wsprintfW(msg, L"Usage: %ls [-c sha256sums_file] [file...]\n", prog);
    WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), msg);
    WriteMsg(GetStdHandle(STD_OUTPUT_HANDLE), L"Try '-h' or '--help' for more information.\n");
}

// -h, --help: program version and every available flag
void PrintHelp(void)
{
    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);

    WriteMsg(handle,
             L"sha256sum version " VERSION_STRING L"\r\n"
             L"Print or check SHA256 checksums.\r\n"
             L"\r\n"
             L"Usage: sha256sum [OPTION]... [FILE]...\r\n"
             L"       sha256sum -c SHA256SUMS.txt\r\n"
             L"\r\n");
    WriteMsg(handle,
             L"Options:\r\n"
             L"  -c, --check <FILE>  Read checksums from FILE and check them;\r\n"
             L"                      input must be UTF-8 encoded.\r\n"
             L"  -b, --binary        Read in binary mode, this is the default.\r\n"
             L"  -t, --text          Read in text mode - not supported: files are\r\n"
             L"                      always read in binary mode.\r\n"
             L"  -q, --quiet         Don't print OK, only FAILED if checks fail.\r\n"
             L"  -s, --status        Don't print anything, just return the status code.\r\n"
             L"  -w, --warn          Show SHA256SUMS errors.\r\n"
             L"  -v, --version       Show program version.\r\n"
             L"  -h, --help          Show this help.\r\n"
             L"\r\n");
    WriteMsg(handle,
             L"FILE may contain the wildcards * and ?. Each output line is the checksum,\r\n"
             L"a space, a '*' marking binary mode, and the file name.\r\n");
}

ErrorCode ParseArgs(__out Args* args, __in int argc, __in LPWSTR argv[])
{
    ErrorCode status = SUCCESS;
    FileList* current = NULL;

    // default values
    args->files = NULL;
    args->sumFile = NULL;
    args->quiet = FALSE;
    args->status = FALSE;
    args->warn = FALSE;
    args->showVersion = FALSE;
    args->showHelp = FALSE;
    args->textMode = FALSE;

    // check if there are any argments given
    if (argc < 2)
    {
        PrintUsage(argv[0], L"too few arguments");
        status = PARSE_ARGS_MISSING_PARAMETER;
        goto Cleanup;
    }

    for (int i = 1; i < argc; ++i)
    {
        // -h, --help
        if (wcscmp(argv[i], L"-h") == 0 || wcscmp(argv[i], L"--help") == 0)
        {
            args->showHelp = TRUE;
            goto Cleanup;
        }

        // -v, --version
        if (wcscmp(argv[i], L"-v") == 0 || wcscmp(argv[i], L"--version") == 0)
        {
            args->showVersion = TRUE;
            goto Cleanup;
        }

        // -t, --text
        if (wcscmp(argv[i], L"-t") == 0 || wcscmp(argv[i], L"--text") == 0)
        {
            args->textMode = TRUE;
            goto Cleanup;
        }

        // -b, --binary
        if (wcscmp(argv[i], L"-b") == 0 || wcscmp(argv[i], L"--binary") == 0)
        {
            // do nothing, since this only works with binary
            continue;
        }

        // -q, --quiet
        if (wcscmp(argv[i], L"-q") == 0 || wcscmp(argv[i], L"--quiet") == 0)
        {
            args->quiet = TRUE;
            continue;
        }

        // -s, --status
        if (wcscmp(argv[i], L"-s") == 0 || wcscmp(argv[i], L"--status") == 0)
        {
            args->status = TRUE;
            continue;
        }

        // -w, --warn
        if (wcscmp(argv[i], L"-w") == 0 || wcscmp(argv[i], L"--warn") == 0)
        {
            args->warn = TRUE;
            continue;
        }

        // -c, --check <file>
        // checks for -c or --check and checks the following argument
        // fails when there is no other argument after -c
        if (wcscmp(argv[i], L"-c") == 0 || wcscmp(argv[i], L"--check") == 0)
        {
            // check if there is another argument after -c
            if (i + 1 < argc)
            {
                args->sumFile = argv[i + 1];
                ++i; // skip next argument since we used it here
                continue;
            }
            else
            {
                PrintUsage(argv[0], L"missing SHA256SUMS file");
                status = PARSE_ARGS_MISSING_SHASUMS_FILE;
                goto Cleanup;
            }
        }
        // if there are no argument handling left, we assume the rest are files
        else
        {
            FileList* newFile = malloc(sizeof(FileList));
            if (newFile == NULL)
            {
                wprintf(L"allocation for new file list item failed\n");
                status = PARSE_ARGS_ALLOCATE_ERROR;
                goto Cleanup;
            }
            newFile->file = argv[i];
            newFile->next = NULL;



            if (args->files == NULL)
            {
                args->files = newFile;
                current = args->files;
            }
            else
            {
                current->next = newFile;
                current = newFile;
            }
        }
    }

Cleanup:
    return status;
}
