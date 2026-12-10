// Test runner for the CppUnitTest.h stand-in in this directory.
// Runs every registered TEST_METHOD and returns the number of failures.

#include <windows.h>
#include <stdio.h>

#include "CppUnitTest.h"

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

int wmain()
{
    ChangeToExeDir();

    const std::vector<TestCase>& tests = TestRegistry();
    int failed = 0;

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

    printf("\n%d tests, %d passed, %d failed\n", (int)tests.size(), (int)tests.size() - failed, failed);
    return failed;
}
