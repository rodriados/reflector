/**
 * Reflector: A simple struct reflection framework for C++17.
 * @file Test cases for explicit reflection providers.
 * @author Rodrigo Siqueira <rodriados@gmail.com>
 * @copyright 2026-present Rodrigo Siqueira
 */
#include <type_traits>

#include <reflector/api.h>
#include <catch2/catch_test_macros.hpp>

namespace
{
    /**
     * A measurement that requires an initial value.
     * @since 1.0
     */
    struct measurement_t {
        int value;
        explicit measurement_t(int value) noexcept : value(value) {}
    };

    /**
     * A collection of measurements stored individually and in an array.
     * @since 1.0
     */
    struct record_t {
        measurement_t baseline;
        measurement_t samples[2];
    };
}

/**
 * Specializes the reflection provider for a record of measurements.
 * @since 1.0
 */
template <>
struct reflector::provider_t<record_t> {
    REFLECTOR_CONSTEXPR static auto provide() noexcept {
        return reflector::provide(
            &record_t::baseline
          , &record_t::samples
        );
    }
};

/**
 * Test whether an explicit provider can bind fields and array elements whose
 * type has no default constructor.
 * @since 1.0
 */
TEST_CASE("explicit providers accept fields without default constructors", "[provider][array]")
{
    record_t record {measurement_t(1), {measurement_t(2), measurement_t(3)}};
    auto [baseline, first, second] = reflector::reflection_t(record);

    STATIC_REQUIRE_FALSE(std::is_default_constructible_v<measurement_t>);
    STATIC_REQUIRE(std::is_same_v<decltype(baseline), measurement_t&>);
    STATIC_REQUIRE(std::is_same_v<decltype(first), measurement_t&>);

    REQUIRE(&baseline == &record.baseline);
    REQUIRE(&first == &record.samples[0]);
    REQUIRE(&second == &record.samples[1]);
}
