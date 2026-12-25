/**
 * Reflector: A simple struct reflection framework for C++17.
 * @file The reflectible-type description provider.
 * @author Rodrigo Siqueira <rodriados@gmail.com>
 * @copyright 2024-present Rodrigo Siqueira
 */
#pragma once

#include <utility>

#include <reflector/environment.h>
#include <reflector/detail/loophole.hpp>
#include <reflector/detail/descriptor.hpp>
#include <reflector/thirdparty/supertuple.h>

REFLECTOR_BEGIN_NAMESPACE

namespace supertuple = ::SUPERTUPLE_NAMESPACE;

/**
 * The reflection provider for a specified type. A custom, and possibly generic,
 * provider can be specified by specializing it to the reflected type.
 * @tparam T The type to have its reflection provided.
 * @since 1.0
 */
template <typename T>
struct provider_t;

#ifndef REFLECTOR_AVOID_LOOPHOLE

/**
 * Provides type reflection by using the automatic reflection loophole mechanism.
 * @tparam T The type to have a reflection provided for.
 * @since 1.0
 */
template <typename T>
struct provider_t
{
    static_assert(std::is_trivial_v<T>, "reflected type must be trivial");
    static_assert(!std::is_union_v<T>, "union types reflection must be explicitly provided");

    /**
     * Invokes the reflection loophole to describe the target type.
     * @return The type description provided by the automatic reflection mechanism.
     */
    REFLECTOR_CUDA_CONSTEXPR static auto provide() noexcept
    {
        return detail::descriptor_t<T, decltype(detail::loophole<T>())>();
    }
};

#endif

namespace detail
{
    /**
     * Describes a field as a tuple with one entry per array element.
     * @tparam T The declared field type.
     * @tparam E The element type after removing all array extents.
     * @tparam N The number of elements, or one for a non-array field.
     */
    template <
        typename T
      , typename E = std::remove_all_extents_t<T>
      , size_t N   = sizeof(T) / sizeof(E)>
    using flattened_tuple_t = typename supertuple::ntuple_t<E, N>::base_tuple_t;
}

/**
 * Provides the properties' description of a reflectible type.
 * @tparam T The type to be described and reflected over.
 * @tparam R The properties' types of the target reflection type.
 * @return The target type descriptor instance.
 */
template <typename T, typename ...R>
REFLECTOR_CUDA_CONSTEXPR auto provide(R T::*...) noexcept
{
    // When a type is reflected via the loophole mechanism, array fields present
    // in the type are flattened, effectivelly creating a different index for each
    // element of each array field. On the other hand, when the type's fields are
    // manually provided, these array fields become a single index in the reflection.
    // This behaviour difference is not useful. Therefore, we must flatten these
    // array fields to produce consistent behaviour between different mechanisms.
    using tuple_t = decltype(supertuple::concat(std::declval<detail::flattened_tuple_t<R>>()...));
    return detail::descriptor_t<T, std::decay_t<tuple_t>>();
}

REFLECTOR_END_NAMESPACE
