/**
 * Reflector: A simple struct reflection framework for C++17.
 * @file Tests for member layout and reference semantics.
 * @author Rodrigo Siqueira <rodriados@gmail.com>
 * @copyright 2026-present Rodrigo Siqueira
 */
#include <cstddef>
#include <type_traits>

#include <reflector/api.h>
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

namespace
{
    /**
     * A reading with fields of different alignments and a matrix of samples.
     * @tparam B Whether to use an explicit provider for the reading.
     * @since 1.0
     */
    template <bool B>
    struct reading_t {
        char label;
        double value;
        int samples[2][2];
    };
}

/**
 * Specializes the reflection provider for the explicitly described reading.
 * @since 1.0
 */
template <>
struct reflector::provider_t<reading_t<true>> {
    using target_t = reading_t<true>;
    REFLECTOR_CONSTEXPR static auto provide() noexcept {
        return reflector::provide(
            &target_t::label
          , &target_t::value
          , &target_t::samples
        );
    }
};

/**
 * Test whether both reflection mechanisms account for the padding between the
 * label and the value when computing member offsets.
 * @since 1.0
 */
TEMPLATE_TEST_CASE(
    "member offsets account for implicit padding"
  , "[loophole][provider][layout]"
  , reading_t<false>, reading_t<true>
) {
    using view_t = reflector::reflection_t<TestType>;
    TestType reading {};
    auto view = view_t(reading);

    STATIC_REQUIRE(std::is_same_v<decltype(view.template get<0>()), char&>);
    STATIC_REQUIRE(std::is_same_v<decltype(view.template get<1>()), double&>);

    REQUIRE(&view.template get<0>() == &reading.label);
    REQUIRE(&view.template get<1>() == &reading.value);
    REQUIRE(view_t::template offset<1>() == offsetof(TestType, value));
    REQUIRE(view_t::template offset<2>() == offsetof(TestType, samples));
}

/**
 * Test whether both reflection mechanisms bind the samples by reference in
 * row-major order when decomposing a reading.
 * @since 1.0
 */
TEMPLATE_TEST_CASE(
    "multidimensional arrays flatten in row-major order"
  , "[loophole][provider][array]"
  , reading_t<false>, reading_t<true>
) {
    TestType reading {};
    auto view = reflector::reflection_t(reading);
    STATIC_REQUIRE(decltype(view)::count == 6);

    auto [label, value, a, b, c, d] = view;
    STATIC_REQUIRE(std::is_same_v<decltype(a), int&>);

    REQUIRE(&a == &reading.samples[0][0]);
    REQUIRE(&b == &reading.samples[0][1]);
    REQUIRE(&c == &reading.samples[1][0]);
    REQUIRE(&d == &reading.samples[1][1]);
}

/**
 * Test whether changes made through a copy of the reflection or through direct
 * member access update the original reading.
 * @since 1.0
 */
TEMPLATE_TEST_CASE(
    "copies of a reflection share the original fields"
  , "[loophole][provider][reference]"
  , reading_t<false>, reading_t<true>
) {
    TestType reading {};
    auto view = reflector::reflection_t(reading);
    auto copy = view;

    copy.template get<1>() = 3.5;
    REQUIRE(reading.value == 3.5);
    decltype(view)::template member<4>(reading) = 42;
    REQUIRE(reading.samples[1][0] == 42);
    REQUIRE(view.template get<4>() == 42);
}

/**
 * Checks the qualifiers of field references obtained from a reading.
 * @tparam T The qualified reading type.
 * @param reading The reading to reflect over.
 */
template <typename T>
static void check_qualifiers(T& reading)
{
    auto view = reflector::reflection_t(reading);
    auto [label, value, a, b, c, d] = view;
    using view_t = decltype(view);

    STATIC_REQUIRE(std::is_same_v<decltype(value), decltype((reading.value))>);
    STATIC_REQUIRE(std::is_same_v<decltype(view.template get<0>()), decltype((reading.label))>);
    STATIC_REQUIRE(std::is_same_v<decltype(view_t::template member<2>(reading)), decltype((reading.samples[0][0]))>);

    REQUIRE(&value == &reading.value);
    REQUIRE(&a == &reading.samples[0][0]);
}

/**
 * Test whether both reflection mechanisms preserve the qualifiers of the target.
 * @since 1.0
 */
TEMPLATE_TEST_CASE(
    "field references preserve target qualifiers"
  , "[loophole][provider][reference]"
  , reading_t<false>, reading_t<true>
) {
    const TestType immutable {};
    volatile TestType observed {};
    const volatile TestType readonly {};

    check_qualifiers(immutable);
    check_qualifiers(observed);
    check_qualifiers(readonly);
}

/**#@+
 * Detects whether direct member access accepts the given argument type.
 * @tparam V The reflection type.
 * @tparam T The argument type passed to the accessor.
 */
template <typename V, typename T, typename = void>
constexpr bool can_access_member = false;

template <typename V, typename T>
constexpr bool can_access_member<V, T, std::void_t<decltype(V::template member<0>(std::declval<T>()))>> = true;
/**#@-*/

/**
 * Test whether a reflection of a const target rejects temporary objects while
 * still accepting lvalues and copies of the reflection.
 * @since 1.0
 */
TEMPLATE_TEST_CASE(
    "reflections cannot bind to temporary objects"
  , "[loophole][provider][reference]"
  , reading_t<false>, reading_t<true>
) {
    using view_t = reflector::reflection_t<const TestType>;

    STATIC_REQUIRE(std::is_constructible_v<view_t, const TestType&>);
    STATIC_REQUIRE(std::is_move_constructible_v<view_t>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<view_t, TestType&&>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<view_t, const TestType&&>);

    STATIC_REQUIRE(can_access_member<view_t, const TestType&>);
    STATIC_REQUIRE_FALSE(can_access_member<view_t, TestType&&>);
    STATIC_REQUIRE_FALSE(can_access_member<view_t, const TestType&&>);
}
