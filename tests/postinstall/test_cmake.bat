@echo off

:: Post-install tests with CMake
::
:: First required argument is the installed prefix, which
:: is used to set CMAKE_PREFIX_PATH
:: Second optional argument is either 'shared' (default) or 'static'
:: Additionally, several environment variable are required
::  - CMAKE_GENERATOR - (e.g.) Ninja
::  - CMAKE_BUILD_TYPE - (e.g.) Release
::  - VCPKG_ROOT - (e.g.) C:\Tools\vcpkg
::  - platform - (e.g.) x64

If not defined CMAKE_GENERATOR (
  Echo CMAKE_GENERATOR must be set 1>&2
  Exit /B 1
)
If not defined CMAKE_BUILD_TYPE (
  Echo CMAKE_BUILD_TYPE must be set 1>&2
  Exit /B 1
)
If not defined VCPKG_ROOT (
  Echo VCPKG_ROOT not defined for Vcpkg 1>&2
  Exit /B 1
)
Set VCPKG_INSTALLED=%VCPKG_ROOT%\installed\%platform%-windows

Set CMAKE_PREFIX_PATH=%1
If not defined CMAKE_PREFIX_PATH (
  Echo First positional argument CMAKE_PREFIX_PATH required 1>&2
  Exit /B 1
)
Set library_type=%2
If not defined library_type (
  Set library_type=shared
)
Set _ValidBuildMode=0
If %library_type% EQU shared (
  Set _ValidBuildMode=1
  Setlocal EnableDelayedExpansion
  Set PATH=!CMAKE_PREFIX_PATH!\bin;!VCPKG_INSTALLED!\bin;!PATH!
  Setlocal DisableDelayedExpansion
)
If %library_type% EQU static Set _ValidBuildMode=1
If %_ValidBuildMode% NEQ 1 (
  Echo Second argument must be either shared ^(default^) or static 1>&2
  Exit /B 1
)

Echo Running post-install tests with CMake (%library_type%)
path
Set _InitDir=%~dp0
Cd %_InitDir%

Echo Testing C app
Cd c_app
If exist build Rd /s /q build || Exit /B 1

cmake ^
  -D CMAKE_BUILD_TYPE=%CMAKE_BUILD_TYPE% ^
  -D CMAKE_CONFIGURATION_TYPES=%CMAKE_BUILD_TYPE% ^
  -D CMAKE_COMPILE_WARNING_AS_ERROR=ON ^
  -D CMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" ^
  -D CMAKE_PREFIX_PATH="%CMAKE_PREFIX_PATH%" ^
  -S . -B build || Exit /B 1

cmake --build build --config %CMAKE_BUILD_TYPE%

ctest --test-dir build --output-on-failure --verbose --timeout 2 -C %CMAKE_BUILD_TYPE%

Cd ..

Echo Testing C++ app
Cd cpp_app
If exist build Rd /s /q build || Exit /B 1

cmake ^
  -D CMAKE_BUILD_TYPE=%CMAKE_BUILD_TYPE% ^
  -D CMAKE_CONFIGURATION_TYPES=%CMAKE_BUILD_TYPE% ^
  -D CMAKE_COMPILE_WARNING_AS_ERROR=ON ^
  -D CMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" ^
  -D CMAKE_PREFIX_PATH="%CMAKE_PREFIX_PATH%" ^
  -S . -B build || Exit /B 1

cmake --build build --config %CMAKE_BUILD_TYPE%

ctest --test-dir build --output-on-failure --verbose --timeout 2 -C %CMAKE_BUILD_TYPE%

Cd ..

Echo Finished running post-install tests CMake (%library_type%)
