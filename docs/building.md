# Building and integrating Reflector

[Example](../README.md#example) · [Using Reflector](usage.md)

Reflector requires C++17 and [SuperTuple](https://github.com/rodriados/supertuple).
Both libraries are header-only. Choose the integration that matches how you build
your application.

## Embed a checkout with CMake

Place Reflector in `external/reflector` and save the [example](../README.md#example)
as `main.cpp`. Use this top-level `CMakeLists.txt`.

```cmake
cmake_minimum_required(VERSION 3.24)
project(Example LANGUAGES CXX)

add_subdirectory(external/reflector)
add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE Reflector::Reflector)
```

Run these commands from the application directory.

```sh
cmake -S . -B build
cmake --build build
./build/my_app
```

The interface target supplies the include paths and C++17 requirement. Use `PUBLIC`
instead of `PRIVATE` if your own library exposes Reflector in its public headers.
To disable automatic discovery for the application, add this after `add_executable`.

```cmake
target_compile_definitions(my_app PRIVATE REFLECTOR_AVOID_LOOPHOLE)
```

## Install a CMake package

From a Reflector checkout, configure and install into a local prefix. A top-level
build requires Python 3 for the packaging target.

```sh
cmake -S . -B build-install -DCMAKE_INSTALL_PREFIX="$PWD/build-install/prefix"
cmake --install build-install
```

In the application, replace `add_subdirectory(external/reflector)` with `find_package(Reflector CONFIG REQUIRED)`.
Keep the same link target. Set `CMAKE_PREFIX_PATH` to the absolute install prefix
when configuring the application. The installed package calls `find_dependency(SuperTuple REQUIRED)`,
so CMake must also be able to locate SuperTuple. The default install places both
packages in the same prefix.

## Use the packed header

Download `reflector.h` from the [releases](https://github.com/rodriados/reflector/releases)
or generate it from a checkout using the commands below. Replace the example's
`#include <reflector/api.h>` with `#include <reflector.h>`. Put `reflector.h` and
SuperTuple's packed `supertuple.h` in an `include/` directory beside `main.cpp`.

```sh
g++ -std=c++17 -Iinclude main.cpp -o my_app
./my_app
```

Reflector looks for `<rodriados/supertuple.h>`, `<supertuple/api.h>` and then `<supertuple.h>`,
in that order. To select another header, define `REFLECTOR_OVERRIDE_SUPERTUPLE` to
a quoted include path before including Reflector. Keep configuration macros consistent
across translation units.

## Test a checkout

Use CMake 3.24 or newer, Python 3 and a C++17 compiler. CMake uses Git to fetch SuperTuple
and, when testing is enabled, Catch2. The pinned versions live in [FindSuperTuple.cmake](../cmake/FindSuperTuple.cmake)
and [FindCatch2.cmake](../cmake/FindCatch2.cmake). For offline builds, pass absolute
source directories using `-DFETCHCONTENT_SOURCE_DIR_SUPERTUPLE=...` and `-DFETCHCONTENT_SOURCE_DIR_CATCH2=...`
at configure time.

```sh
cmake -S . -B build-gcc -G Ninja -DCMAKE_CXX_COMPILER=g++ -DBUILD_TESTING=ON
cmake --build build-gcc
ctest --test-dir build-gcc --output-on-failure --no-tests=error
```

Repeat with `clang++` and a separate `build-clang` directory to match the CI matrix.
Omit `-G Ninja` to use CMake's default generator in a fresh directory. Without `-DBUILD_TESTING=ON`,
the default build can finish without compiling any examples or tests.

## Generate the release header

From a top-level build, run the packaging target explicitly.

```sh
cmake --build build-gcc --target ReflectorPackSourceCode
```

The target runs [pack.py](../support/pack.py) using [.packconfig](../.packconfig).
It follows project includes from [api.h](../src/reflector/api.h) and writes `build-gcc/reflector.h`.
Regenerate it after changing source headers. SuperTuple remains an external dependency.

## Verify both distributions

Run the same downstream checks as CI from the repository root after building Reflector.
Use a separate build directory for each compiler.

```sh
CXX=g++ bash test/consumer/check.sh build-gcc
```

The script installs into `build-gcc/install` and builds two C++17 applications in
`build-gcc/test/consumer`. One uses `find_package(Reflector CONFIG REQUIRED)`. The other
includes the generated `reflector.h` with automatic discovery disabled and only
SuperTuple's source headers as a dependency. Both applications check that writes
through structured bindings reach the original object.

If you supplied `FETCHCONTENT_SOURCE_DIR_SUPERTUPLE` at configure time, pass that
source directory as the second argument to the script.
