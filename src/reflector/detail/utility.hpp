/**
 * Reflector: A simple struct reflection framework for C++17.
 * @file Type traits for reflecting qualified objects.
 * @author Rodrigo Siqueira <rodriados@gmail.com>
 * @copyright 2026-present Rodrigo Siqueira
 */
#pragma once

#include <type_traits>
#include <reflector/environment.h>

REFLECTOR_BEGIN_NAMESPACE

namespace detail
{
    /**
     * Adds const to a field when the target is const.
     * @tparam T The target type.
     * @tparam U The field type.
     */
    template <typename T, typename U>
    using copy_const_t = std::conditional_t<std::is_const_v<T>, const U, U>;

    /**
     * Applies the target's qualifiers without removing those of the field.
     * @tparam T The target type.
     * @tparam U The field type.
     */
    template <typename T, typename U>
    using copy_qualifiers_t = copy_const_t<T, std::conditional_t<std::is_volatile_v<T>, volatile U, U>>;
}

REFLECTOR_END_NAMESPACE
