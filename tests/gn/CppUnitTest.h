#pragma once

// Minimal stand-in for Microsoft's CppUnitTest.h, so tests/*.cc can be built
// unmodified as a plain console program by toolchains that don't ship the
// Visual Studio test framework (MinGW GCC/Clang via GN-Legacy).
//
// Only what the tests in this repo use is implemented: TEST_CLASS, TEST_METHOD,
// Assert::AreEqual and Assert::Fail. The runner lives in test_main.cc.
// Requires C++17 (inline static data members).

#include <wchar.h>

#include <string>
#include <vector>

namespace Microsoft {
namespace VisualStudio {
namespace CppUnitTestFramework {

struct TestFailure
{
    std::wstring message;
};

struct TestCase
{
    const char* className;
    const char* methodName;
    void (*run)();
};

inline std::vector<TestCase>& TestRegistry()
{
    static std::vector<TestCase> tests;
    return tests;
}

struct TestRegistrar
{
    TestRegistrar(const char* className, const char* methodName, void (*run)())
    {
        TestCase test = { className, methodName, run };
        TestRegistry().push_back(test);
    }
};

template <class T>
class TestClass
{
public:
    typedef T ThisClass;
};

class Assert
{
public:
    static void AreEqual(int expected, int actual)
    {
        if (expected != actual)
        {
            Throw(L"expected <" + std::to_wstring(expected) + L"> actual <" + std::to_wstring(actual) + L">");
        }
    }

    static void AreEqual(wchar_t expected, wchar_t actual)
    {
        if (expected != actual)
        {
            Throw(std::wstring(L"expected <") + expected + L"> actual <" + actual + L">");
        }
    }

    // compares the strings, not the pointers, like the real framework does
    static void AreEqual(const wchar_t* expected, const wchar_t* actual)
    {
        if (expected == NULL || actual == NULL)
        {
            if (expected != actual)
            {
                Throw(L"expected <" + Printable(expected) + L"> actual <" + Printable(actual) + L">");
            }
            return;
        }
        if (wcscmp(expected, actual) != 0)
        {
            Throw(L"expected <" + Printable(expected) + L"> actual <" + Printable(actual) + L">");
        }
    }

    static void Fail(const wchar_t* message = NULL)
    {
        Throw(message ? message : L"Assert::Fail");
    }

private:
    static std::wstring Printable(const wchar_t* str)
    {
        return str ? std::wstring(str) : std::wstring(L"(NULL)");
    }

    static void Throw(const std::wstring& message)
    {
        TestFailure failure = { message };
        throw failure;
    }
};

} // namespace CppUnitTestFramework
} // namespace VisualStudio
} // namespace Microsoft

#define TEST_CLASS(className)                                    \
    class className;                                             \
    inline const char* TestClassName(className*) { return #className; } \
    class className : public ::Microsoft::VisualStudio::CppUnitTestFramework::TestClass<className>

#define TEST_METHOD(methodName)                                  \
    static void methodName##_Run()                               \
    {                                                            \
        ThisClass instance;                                      \
        instance.methodName();                                   \
    }                                                            \
    inline static ::Microsoft::VisualStudio::CppUnitTestFramework::TestRegistrar methodName##_Registrar{ \
        TestClassName(static_cast<ThisClass*>(NULL)), #methodName, &methodName##_Run }; \
    void methodName()
