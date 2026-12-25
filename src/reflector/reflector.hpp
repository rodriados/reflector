/**
 * Reflector: A simple struct reflection framework for C++17.
 * @file The reflection framework implementation.
 * @author Rodrigo Siqueira <rodriados@gmail.com>
 * @copyright 2024-present Rodrigo Siqueira
 */
#pragma once

#include <utility>

#include <reflector/environment.h>
#include <reflector/detail/utility.hpp>
#include <reflector/provider.hpp>

REFLECTOR_BEGIN_NAMESPACE

/**
 * Extracts and manages references to each member property of the target type, thus
 * enumerating each of the target type's property members and allowing them to be
 * directly accessed or updated.
 * @tparam T The target data type to be introspected.
 * @since 1.0
 */
template <typename T>
class reflection_t
  : public decltype(provider_t<std::remove_cv_t<T>>::provide())::template qualified_reference_tuple_t<T>
{
    public:
        typedef T target_t;

    private:
        typedef decltype(provider_t<std::remove_cv_t<T>>::provide()) provider_t;
        typedef typename provider_t::template qualified_reference_tuple_t<T> super_t;

    static_assert(
        sizeof (typename provider_t::target_t) == sizeof (T) &&
        alignof(typename provider_t::target_t) == alignof(T) &&
        ((std::is_union_v<T> && std::is_same_v<typename provider_t::target_t, std::remove_cv_t<T>>) ||
            std::is_base_of_v<typename provider_t::target_t, T>)
      , "the produced reflection type is incompatible with the target type");

    public:
        using reference_tuple_t = super_t;
        using reflection_tuple_t = typename provider_t::reflection_tuple_t;

    public:
        REFLECTOR_INLINE reflection_t() noexcept = delete;
        REFLECTOR_INLINE reflection_t(T&&) noexcept = delete;
        REFLECTOR_INLINE reflection_t(const reflection_t&) noexcept = default;
        REFLECTOR_INLINE reflection_t(reflection_t&&) noexcept = default;

        /**
         * Reflects over an instance and gathers references to its members.
         * @param target The target instance to get references from.
         */
        REFLECTOR_CUDA_INLINE reflection_t(T& target) noexcept
          : reflection_t (target, std::make_index_sequence<super_t::count>())
        {}

        REFLECTOR_INLINE reflection_t& operator=(const reflection_t&) = default;
        REFLECTOR_INLINE reflection_t& operator=(reflection_t&&) = default;

    public:
        /**
         * Retrieves the offset of a member of the reflected type by its index.
         * @tparam N The index of required member.
         * @return The member offset.
         */
        template <size_t N>
        REFLECTOR_CUDA_CONSTEXPR static auto offset() noexcept -> ptrdiff_t
        {
            constexpr typename provider_t::storage_tuple_t s {};
            return reinterpret_cast<size_t>(&s.template get<N>())
                -  reinterpret_cast<size_t>(&s.template get<0>());
        }

        /**
         * Retrieves a property member reference from an instance by its index.
         * @tparam N The requested property member index.
         * @param target The target instance to retrieve member reference from.
         * @return The extracted member reference.
         */
        template <size_t N>
        REFLECTOR_CUDA_CONSTEXPR static auto member(T& target) noexcept
        -> typename reference_tuple_t::template element_t<N> {
            using E = std::remove_reference_t<typename reference_tuple_t::template element_t<N>>;
            using byte_t = detail::copy_qualifiers_t<T, unsigned char>;
            return *reinterpret_cast<E*>(reinterpret_cast<byte_t*>(&target) + offset<N>());
        }

        /**
         * Rejects rvalues to prevent a member reference from outliving a temporary.
         * @tparam N The requested member index.
         */
        template <size_t N>
        REFLECTOR_CUDA_CONSTEXPR static auto member(T&&) noexcept -> void = delete;

    private:
        /**
         * Retrieves references to the properties of a reflected instance.
         * @tparam I The member types index sequence.
         * @param target The reflected type instance to gather references from.
         * @return The new reference tuple instance.
         */
        template <size_t ...I>
        REFLECTOR_CUDA_INLINE reflection_t(T& target, std::index_sequence<I...>) noexcept
          : super_t(member<I>(target)...)
        {}
};

REFLECTOR_END_NAMESPACE

/**
 * Informs the size of a generic reflection tuple, allowing it to be deconstructed.
 * @tparam T The target type for reflection.
 * @since 1.0
 */
template <typename T>
struct std::tuple_size<REFLECTOR_NAMESPACE::reflection_t<T>>
  : std::integral_constant<size_t, REFLECTOR_NAMESPACE::reflection_t<T>::count> {};

/**
 * Retrieves the deconstruction type of a reflection tuple's element.
 * @tparam I The index of the requested tuple element.
 * @tparam T The target type for reflection.
 * @since 1.0
 */
template <size_t I, typename T>
struct std::tuple_element<I, REFLECTOR_NAMESPACE::reflection_t<T>> {
    using type = typename REFLECTOR_NAMESPACE::reflection_t<T>::template element_t<I>;
};
