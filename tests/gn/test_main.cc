// Test runner for the CppUnitTest.h stand-in in this directory.
// Runs every registered TEST_METHOD, once per available SHA-256 backend, and
// returns the number of failures.

#include <windows.h>
#include <stdio.h>

#include "CppUnitTest.h"
#include "sha256_core.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

// The tests open their data files relative to the working directory, and the
// build copies those files next to the executable.
static void ChangeToExeDir()
{
    WCHAR path[MAX_PATH];
    DWORD len = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (len == 0 || len >= MAX_PATH)
    {
        return;
    }
    while (len > 0 && path[len - 1] != L'\\' && path[len - 1] != L'/')
    {
        --len;
    }
    if (len > 0)
    {
        path[len] = L'\0';
        SetCurrentDirectoryW(path);
    }
}

// Runs every test, returns the number that failed.
static int RunTests(const char* backend)
{
    const std::vector<TestCase>& tests = TestRegistry();
    int failed = 0;

    printf("== SHA-256 backend: %s\n", backend);

    for (size_t i = 0; i < tests.size(); ++i)
    {
        const TestCase& test = tests[i];
        try
        {
            test.run();
            printf("[  PASS  ] %s::%s\n", test.className, test.methodName);
        }
        catch (const TestFailure& failure)
        {
            ++failed;
            printf("[  FAIL  ] %s::%s: %ls\n", test.className, test.methodName, failure.message.c_str());
        }
        catch (...)
        {
            ++failed;
            printf("[  FAIL  ] %s::%s: unexpected exception\n", test.className, test.methodName);
        }
        fflush(stdout);
    }

    printf("\n%d tests, %d passed, %d failed (%s)\n\n", (int)tests.size(), (int)tests.size() - failed, failed, backend);
    return failed;
}

int wmain()
{
    ChangeToExeDir();

    // The built-in SHA-256 always runs. The suite runs a second time through
    // bcrypt.dll when this OS (and this build) has it.
    g_useBcrypt = FALSE;
    int failed = RunTests("built-in");

    if (Sha256LoadBcrypt())
    {
        failed += RunTests("bcrypt.dll");
    }
    else
    {
        printf("== SHA-256 backend: bcrypt.dll not available, skipped\n\n");
    }

    printf("%d failed in total\n", failed);
    return failed;
}
