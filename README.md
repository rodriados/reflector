# Reflector
[![MIT license](https://img.shields.io/badge/license-MIT-lightgrey.svg)](LICENSE)
[![Release](https://img.shields.io/github/v/release/rodriados/reflector)](https://github.com/rodriados/reflector/releases/latest)
[![CI](https://img.shields.io/github/check-suites/rodriados/reflector/master?logo=github)](https://github.com/rodriados/reflector/actions)

Reflector is a header-only C++17 library that exposes a struct's fields as a tuple
of references. Use compile-time indices or structured bindings to read and update
the original object. You can write generic code that works with fields without knowing
their names.

## Motivation
Several programming languages provide tools and features for a type to be introspected
within the code itself, which might be useful in many diverse ways. Unfortunately,
C++17 provides very limited interfaces to explore or iterate over the properties
of a struct. This library comes in handy to widen the possibilities up when introspecting
a type in compile-time.

Please, keep in mind that the "features" exploited by this library to automatically
extract the types of a struct may not be well-defined and vary a lot between different
compilers versions. Therefore, it is prefereable to use the manually-provided reflection
interface.

## Features

- **Header-only**: Include a single header and you are ready to go.
- **Automatic Field Registration**: No extra boilerplate code for POD structs.
- **Template Metaprogramming**: Leverages compile-time evaluation for efficiency.
- **Compile-time Reflection**: All field values and offsets are mapped at compile time.

## Example

Include `<reflector/api.h>` and specialize `reflector::provider_t` for your type.
List every field in declaration order. This example updates a point through indexed
access and structured bindings.

```cpp
#include <cassert>
#include <reflector/api.h>

struct point_t { int x, y; };

template <>
struct reflector::provider_t<point_t> {
    static constexpr auto provide() noexcept {
        return reflector::provide(&point_t::x, &point_t::y);
    }
};

int main()
{
    point_t point {3, 4};
    auto [x, y] = reflector::reflection_t(point);
    assert(x == 3 && y == 4);
}
```

Keep the object alive while using the reflection or any references obtained from
it. For simple trivial aggregates, you can try omitting the specialization. Automatic
discovery depends on compiler behavior. Prefer an explicit provider for portable
code.

## Installation

With a Reflector checkout in `external/reflector`, add these lines after creating
your CMake target. CMake fetches [SuperTuple](https://github.com/rodriados/supertuple)
and makes its headers available to your target.

```cmake
add_subdirectory(external/reflector)
target_link_libraries(my_app PRIVATE Reflector::Reflector)
```

For a single-header distribution, download `reflector.h` from the
[latest release](https://github.com/rodriados/reflector/releases/latest) and include
`<reflector.h>`. You still need SuperTuple on the include path.

## Documentation

- [Using Reflector](docs/usage.md) covers providers, field indices, arrays, nested
  structs and generic iteration.
- [Building and integration](docs/building.md) covers CMake, header selection, testing
  and generating the release header.

## Contributing

Issues and pull requests are welcome on [GitHub](https://github.com/rodriados/reflector).
Keep changes compatible with C++17 and include tests for new behavior.

## License

Reflector is available under the [MIT License](LICENSE).
