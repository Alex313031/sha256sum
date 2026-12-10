# NMAKE Makefile for building sha256sum with MSVC.
#
# A thin wrapper around msbuild and sha256sum.sln. Run it with nmake from a
# "Native Tools Command Prompt for VS":
#
#     nmake                  Release build of sha256sum.exe
#     nmake debug            Debug build of sha256sum.exe
#     nmake test             build everything and run the unit tests
#     nmake clean
#
# CONFIG and PLATFORM can be overridden: nmake CONFIG=Debug test
#
# GNU make ignores this file in favor of GNUmakefile (the MinGW build).

CONFIG   = Release
PLATFORM = x64

SOLUTION = sha256sum.sln
MSBUILD  = msbuild /nologo /m /v:minimal
PROPS    = /p:Configuration=$(CONFIG) /p:Platform=$(PLATFORM)

# Where tests.vcxproj puts the test DLL (its OutDir). The Release
# sha256sum.exe lands in bin\$(PLATFORM)\Release.
TESTS    = tests\$(PLATFORM)\$(CONFIG)\tests.dll

all: sha256sum

# sha256sum.exe only
sha256sum:
	$(MSBUILD) $(SOLUTION) /t:sha256sum $(PROPS)

debug:
	$(MSBUILD) $(SOLUTION) /t:sha256sum /p:Configuration=Debug /p:Platform=$(PLATFORM)

release:
	$(MSBUILD) $(SOLUTION) /t:sha256sum /p:Configuration=Release /p:Platform=$(PLATFORM)

# sha256sum.exe and the CppUnitTest tests.dll
tests:
	$(MSBUILD) $(SOLUTION) $(PROPS)

test: tests
	vstest.console $(TESTS)

clean:
	$(MSBUILD) $(SOLUTION) /t:Clean /p:Configuration=Debug /p:Platform=$(PLATFORM)
	$(MSBUILD) $(SOLUTION) /t:Clean /p:Configuration=Release /p:Platform=$(PLATFORM)
