/**
 * Reflector: A simple struct reflection framework for C++17.
 * @file Checks reflection from a downstream C++17 application.
 * @author Rodrigo Siqueira <rodriados@gmail.com>
 * @copyright 2026-present Rodrigo Siqueira
 */
#ifdef USE_PACKED_HEADER
  #include <reflector.h>
#else
  #include <reflector/api.h>
#endif

/**
 * A point with coordinates stored in a single array.
 * @since 1.0
 */
struct point_t { int coords[2]; };

/**
 * Provides the point's coordinates even when automatic reflection is disabled.
 * @since 1.0
 */
template <>
struct reflector::provider_t<point_t> {
    static constexpr auto provide() noexcept {
        return reflector::provide(&point_t::coords);
    }
};

int main()
{
    point_t point {{3, 4}};
    auto [x, y] = reflector::reflection_t(point);
    x += y;
    return point.coords[0] == 7 && &y == &point.coords[1] ? 0 : 1;
}
