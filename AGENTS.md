# Working on Reflector

Reflector is a header-only C++17 library. A `reflector::reflection_t` holds references
to the fields of an existing object. The object must outlive the reflection. Consumers
include `<reflector/api.h>` and link the CMake interface target `Reflector::Reflector`.

## Reflection contracts

- In `src/reflector/provider.hpp`, prefer explicit `provider_t<T>` specializations
  for portable examples. Pass members to `reflector::provide` in declaration order.
  It uses their types to reconstruct the layout and discards the pointer values.
  See `test/resources/shapes.hpp` for examples.
- The default provider uses compiler-sensitive friend injection in `detail/loophole.hpp`.
  It requires trivial, non-union types. Defining `REFLECTOR_AVOID_LOOPHOLE` before
  including the API disables this provider. Keep explicit specializations usable
  in that configuration.
- Both paths flatten array members into one index per element. A nested struct occupies
  one index. Preserve this distinction for structured bindings and indexed access.
- `detail/descriptor.hpp` models field storage using SuperTuple. `reflector.hpp`
  uses that layout to compute offsets and bind references. Preserve the size and
  alignment checks. Matching overall size and alignment alone cannot prove that each
  reference points to the intended field.

## Making changes

- Keep changes focused and compatible with C++17. Follow the surrounding four-space
  indentation, `_t` type names and Doxygen comments. Use the namespace and CUDA annotation
  macros from `src/reflector/environment.h`.
- Add Catch2 regression coverage for fixes and new behavior. CMake discovers `*.cpp`
  files under `test/` except for the standalone project in `test/consumer/`. Follow
  `test/reflector.cpp` for paired automatic and explicit cases. Check reference types
  with `STATIC_REQUIRE` and compare addresses with `REQUIRE`, especially when changing
  padding, array handling or field order.
- Update `README.md` when public usage changes. CMake reads the release version from
  `src/reflector/version.h`.

## Build and test

Use CMake 3.24+, Python 3 and a C++17 compiler. CMake fetches SuperTuple and, for
tests, Catch2 using the revisions in `cmake/Find*.cmake`. A fresh build needs Git
and network access unless local sources are supplied.

Run from the repository root with testing explicitly enabled. The default header-only
build can succeed without compiling the tests.

```sh
cmake -S . -B build-gcc -DBUILD_TESTING=ON -DCMAKE_CXX_COMPILER=g++
cmake --build build-gcc --parallel
ctest --test-dir build-gcc --output-on-failure --no-tests=error
```

CI runs GCC and Clang with Ninja. For compiler-sensitive changes, repeat the commands
with `clang++` and a separate `build-clang` directory. Warnings are errors by default
in test builds.

## Single-header distribution

After changing headers or packaging, regenerate the release header with
`cmake --build build-gcc --target ReflectorPackSourceCode`. The target runs `support/pack.py`
with `.packconfig` starting at `src/reflector/api.h`. Edit the source headers and
keep new headers reachable from that entry point. The generated `build-gcc/reflector.h`
still requires SuperTuple on the include path. Its include selection lives in `src/reflector/thirdparty/supertuple.h`.
