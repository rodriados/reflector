/**
 * Reflector: A simple struct reflection framework for C++17.
 * @file The reflectible-type descriptor type and function.
 * @author Rodrigo Siqueira <rodriados@gmail.com>
 * @copyright 2024-present Rodrigo Siqueira
 */
#pragma once

#include <cstdint>

#include <reflector/environment.h>
#include <reflector/detail/utility.hpp>
#include <reflector/thirdparty/supertuple.h>

REFLECTOR_BEGIN_NAMESPACE

namespace supertuple = ::SUPERTUPLE_NAMESPACE;

namespace detail
{
    /**
     * The descriptor of a type, which aggregates a reflectible type with a tuple
     * of its corresponding internal properties' types.
     * @tparam T The type to be reflected.
     * @since 1.0
     */
    template <typename T, typename>
    class descriptor_t;

    /**
     * The description entry of a specific reflectible type.
     * @tparam T The type to be reflected.
     * @tparam R The internal property types of the reflected type.
     * @since 1.0
     */
    template <typename T, typename ...R>
    class descriptor_t<T, supertuple::tuple_t<R...>>
    {
        public:
            typedef T target_t;

        private:
            /**
             * A generic aligned memory storage container.
             * @tparam S The number of bytes in storage.
             * @tparam A The byte alignment the storage should use.
             * @since 1.0
             */
            template <size_t S, size_t A>
            struct alignas(A) storage_t {
                alignas(A) uint8_t storage[S];
            };

        public:
            /**
             * Binds each field with the qualifiers of the reflected instance.
             * @tparam U The qualified target type.
             */
            template <typename U>
            using qualified_reference_tuple_t = supertuple::tuple_t<copy_qualifiers_t<U, R>&...>;

        public:
            using reflection_tuple_t = supertuple::tuple_t<R...>;
            using reference_tuple_t = qualified_reference_tuple_t<T>;
            using storage_tuple_t = supertuple::tuple_t<storage_t<sizeof(R), alignof(R)>...>;

        static_assert(
            sizeof (target_t) == sizeof (storage_tuple_t) &&
            alignof(target_t) == alignof(storage_tuple_t)
          , "reflection tuple is not compatible with target type"
        );
    };
}

REFLECTOR_END_NAMESPACE
