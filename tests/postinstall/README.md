# Post-install tests

The purpose of these tests is to check if an installed GEOS library can be used
to configure and build other applications. It provides additional test coverage
for the CMake config files, `geos-config`, and with `geos.pc` used for
`pkg-config`.

## Applications

The two trivial applications `c_app` and `cpp_app` use C and C++ compilers,
respectively. They function similarly, taking only one flag `-l` for an example
geometry length calculation, and `-v` for the version of GEOS.

## Configure method

Each configure method is driven using a script with two arguments:

1. Path to a GEOS install prefix (containing `bin`, `lib`, etc.)
2. An optional build mode `shared` (default) or `static`

### CMake

Use `test_cmake.sh` for Unix-like or `test_cmake.bat` for Windows. This checks
that `find_package(GEOS)` can be used with (e.g.)
`target_link_libraries(mytarget PRIVATE GEOS::geos_c)`.

### pkg-config / GNU Makefile

`test_pkg-config.sh` uses a simple GNU Makefile named `pkgconfig.mak` that
calls `pkg-config` to get include and library paths. If static linking is
requested on Linux, `LDFLAGS` is modified to specify
`-Wl,-Bstatic -lgeos_c -Wl,-Bdynamic`.

### geos-config / GNU Makefile

`test_geos-config.sh` is similar to `test_pkg-config.sh`, except that
`geos-config` is used to configure the compile and link commands. This
command uses a GNU Makefile called `geosconfig.mak`.

## Build mode

Two build modes are tested with each configure method:

1. `shared` for dynamic linking with `libgeos` / `libgeos_c`
2. `static` for static linking with `libgeos` / `libgeos_c`

## Tests

All configure methods share the same suite of tests for `c_app` and `cpp_app`:

- `test_libpath` - examines the shared object dependencies to see if "libgeos"
  is found with the correct path (for `shared` build mode), or not listed as
  a dependency for builds with static libgeos.
- `test_length` - example geometry length calculation ensure basic functions
  work as expected.
- `test_version` - compares GEOS version components from `GEOS_VERSION` to the
  version from CMake, `geos-config`, or `pkg-config`.
