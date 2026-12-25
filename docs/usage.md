# Using Reflector

[Example](../README.md#example) · [Build and installation](building.md)

## Choosing a provider

A provider describes the field types and their order. A reflection uses that description
to bind references to a particular object.

For an explicit provider, specialize `reflector::provider_t<T>` before the first
use of `reflection_t<T>`. Put the specialization in a header alongside the type so
every translation unit sees the same description. Its static `provide()` function
returns `reflector::provide(&T::first, &T::second, ...)`.

An explicit provider can describe fields and array elements without default constructors.
Reflector binds references to the elements you already initialized.

**List every non-static data member in declaration order.** Reflector uses the types
of the member pointers and discards their values. Reversing two members of the same
type will still give you the original physical order. You cannot use the provider
to select a subset of fields or rearrange them.

Without a specialization, Reflector tries aggregate initialization with increasing
numbers of arguments and uses friend injection to recover their types. The default
provider requires a trivial, non-union type. Even with those properties, discovery
can fail with a particular compiler or layout. Define `REFLECTOR_AVOID_LOOPHOLE`
before the first Reflector include to require explicit providers throughout your
build.

## Arrays and nested structs

Each element of a built-in array gets an index, including elements of multidimensional
arrays. A nested struct gets one index. In this example, the two samples occupy indices
0 and 1, and the entire point occupies index 2.

```cpp
#include <cassert>
#include <tuple>
#include <type_traits>
#include <reflector/api.h>

struct point_t { int x, y; };
struct reading_t { double samples[2]; point_t location; };

template <>
struct reflector::provider_t<reading_t> {
    static constexpr auto provide() noexcept {
        return reflector::provide(&reading_t::samples, &reading_t::location);
    }
};

int main()
{
    reading_t reading {{1.5, 2.5}, {3, 4}};
    using view_t = reflector::reflection_t<reading_t>;
    static_assert(std::tuple_size_v<view_t> == 3);
    static_assert(std::is_same_v<std::tuple_element_t<2, view_t>, point_t&>);

    auto [first, second, location] = view_t(reading);
    assert(&first == &reading.samples[0]);
    assert(&second == &reading.samples[1]);
    assert(&location == &reading.location);

    location.x = 7;
    assert(reading.location.x == 7);
}
```

The outer provider only needs the type of `location`. To reflect its coordinates
separately, give `point_t` its own provider or enable automatic discovery.

## Access by index

For `using view_t = reflector::reflection_t<T>`, all indices start at zero and must
be known at compile time.

| Expression | Result |
| --- | --- |
| `view_t::count` | Number of entries after flattening arrays |
| `view.get<I>()` | Reference to entry `I` in a bound view |
| `view_t::member<I>(object)` | Reference to entry `I` in `object` |
| `view_t::offset<I>()` | Byte offset computed from the modeled layout |
| `view_t::reflection_tuple_t` | SuperTuple of field types |
| `view_t::reference_tuple_t` | SuperTuple of references used by the view |

Use `auto& value = view.get<0>();` to keep a reference. Plain `auto value` copies
the field. Copying the view itself keeps references to the same object. Both the
view constructor and `member<I>()` require an lvalue. Keep the object alive for as
long as you use any of its field references.

One provider for `T` also handles `const T`, `volatile T` and `const volatile T`.
Indexed access, structured bindings and `member<I>()` preserve the target's qualifiers.
For example, an `int` field of a `const T` yields a `const int&`. Making the view
itself const still allows writes through mutable references.

## Visiting fields

Use an index sequence to call a function once per entry in order. A generic lambda
can accept fields of different types. This example uses automatic discovery.

```cpp
#include <cassert>
#include <utility>
#include <reflector/api.h>

template <typename View, typename F, std::size_t... I>
void visit(View& view, F function, std::index_sequence<I...>)
{
    (function(view.template get<I>()), ...);
}

int main()
{
    struct dimensions_t { int width; double scale; };
    dimensions_t size {4, 1.5};
    auto view = reflector::reflection_t(size);
    auto indices = std::make_index_sequence<decltype(view)::count>{};
    visit(view, [](auto& field) { field *= 2; }, indices);
    assert(size.width == 8 && size.scale == 3.0);
}
```

## Checking a layout

Use `offset<I>()` at runtime for portable C++17 code. Although the function is
declared `constexpr`, Clang rejects its pointer conversions in constant expressions.
See [issue #1](https://github.com/rodriados/reflector/issues/1) for a reproducer.

Reflector models each field using storage of the same size and alignment in a SuperTuple.
It checks the total size and alignment against the target and computes offsets from
that model. Those checks cannot detect every misplaced field. For example, packing
directives or extra alignment on a member can change its offset. Compare each reflected
address with the actual member address, as in the array example, on each supported
compiler.

Prefer ordinary structs with direct data members. Bit-fields cannot be passed as
member pointers. Overlapping union members do not follow the sequential storage model.
Treat offsets as specific to the current build and layout.
