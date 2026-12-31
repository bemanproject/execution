// src/beman/execution/tests/exec-utils-cmplsigs.test.cpp           -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <cstddef>
#include <exception>
#include <variant>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail;
#else
#include <beman/execution/detail/sends_stopped.hpp>
#include <beman/execution/detail/error_types_of_t.hpp>
#include <beman/execution/detail/value_types_of_t.hpp>
#include <beman/execution/detail/gather_signatures.hpp>
#include <beman/execution/detail/indirect_meta_apply.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
struct env {};
struct none_env {};
struct error {};
template <int>
struct arg {};

template <typename...>
struct type_list {};
template <typename...>
struct variant {};
template <typename...>
struct tuple {};
template <typename, typename>
struct two_types {};

struct sender {
    using sender_concept = test_std::sender_tag;
    using empty_signatures =
        test_std::completion_signatures<test_std::set_error_t(error&&),
                                        test_std::set_error_t(const error&),
                                        test_std::set_value_t(),
                                        test_std::set_value_t(arg<0>, arg<1>&, arg<2>&&, const arg<3>&),
                                        test_std::set_stopped_t()>;
    using env_signatures =
        test_std::completion_signatures<test_std::set_error_t(const error&),
                                        test_std::set_error_t(std::exception_ptr),
                                        test_std::set_value_t(arg<0>),
                                        test_std::set_value_t(arg<1>&),
                                        test_std::set_value_t(const arg<1>&),
                                        test_std::set_value_t(arg<0>, arg<1>&, arg<2>&&, const arg<3>&),
                                        test_std::set_stopped_t()>;
    using none_signatures = test_std::completion_signatures<>;

    template <typename S, typename... E>
    static consteval auto get_completion_signatures() noexcept {
        if constexpr (sizeof...(E) == 0)
            return empty_signatures();
        else if constexpr ((std::same_as<test_std::env<>, E> && ... && true))
            return empty_signatures();
        else if constexpr ((std::same_as<env, E> && ... && true))
            return env_signatures();
        else if constexpr ((std::same_as<none_env, E> && ... && true))
            return none_signatures();
    }
};

auto test_completion_signature() {
    static_assert(not test_detail::completion_signature<int>);
    static_assert(not test_detail::completion_signature<int()>);

    static_assert(not test_detail::completion_signature<test_std::set_error_t()>);
    static_assert(test_detail::completion_signature<test_std::set_error_t(error)>);
    static_assert(not test_detail::completion_signature<test_std::set_error_t(int, int)>);

    static_assert(test_detail::completion_signature<test_std::set_stopped_t()>);
    static_assert(not test_detail::completion_signature<test_std::set_stopped_t(int)>);

    static_assert(test_detail::completion_signature<test_std::set_value_t()>);
    static_assert(test_detail::completion_signature<test_std::set_value_t(arg<0>)>);
    static_assert(test_detail::completion_signature<test_std::set_value_t(arg<0>, arg<1>)>);
    static_assert(test_detail::completion_signature<test_std::set_value_t(arg<0>, arg<1>, arg<2>)>);
}

template <bool Expect, typename... S>
auto test_use_completion_signatures() -> void {
    static_assert(Expect == requires { typename test_std::completion_signatures<S...>; });
}

auto test_completion_signatures() -> void {
    static_assert(std::same_as<decltype(sender::env_signatures::count_of(test_std::set_value)), std::size_t>);
    static_assert(sender::env_signatures::count_of(test_std::set_value) == 4);
    static_assert(sender::env_signatures::count_of(test_std::set_error) == 2);
    static_assert(sender::env_signatures::count_of(test_std::set_stopped) == 1);
    static_assert(sender::none_signatures::count_of(test_std::set_value) == 0);

    test_std::completion_signatures<>();
    test_std::completion_signatures<test_std::set_error_t(error)>();
    test_use_completion_signatures<true, test_std::set_error_t(int)>();
    test_use_completion_signatures<false, test_std::set_error_t()>();
    test_use_completion_signatures<false, test_std::set_error_t(error, error)>();

    test_std::completion_signatures<test_std::set_stopped_t()>();
    test_use_completion_signatures<false, test_std::set_stopped_t(int)>();

    test_std::completion_signatures<test_std::set_value_t()>();
    test_std::completion_signatures<test_std::set_value_t(arg<0>)>();
    test_std::completion_signatures<test_std::set_value_t(arg<0>, arg<1>)>();
    test_std::completion_signatures<test_std::set_value_t(arg<0>, arg<1>, arg<2>)>();

    test_std::completion_signatures<test_std::set_value_t(),
                                    test_std::set_value_t(arg<0>),
                                    test_std::set_value_t(arg<0>, arg<1>),
                                    test_std::set_value_t(arg<0>, arg<1>, arg<2>),
                                    test_std::set_error_t(error),
                                    test_std::set_error_t(error),
                                    test_std::set_stopped_t(),
                                    test_std::set_stopped_t()>();
}

auto test_valid_completion_signatures() -> void {
    static_assert(not test_detail::valid_completion_signatures<int>);
    static_assert(test_detail::valid_completion_signatures<test_std::completion_signatures<>>);
    static_assert(test_detail::valid_completion_signatures<test_std::completion_signatures<test_std::set_value_t()>>);
}

auto test_indirect_meta_apply() -> void {
    static_assert(std::same_as<type_list<bool, char, double>,
                               test_detail::indirect_meta_apply<true>::meta_apply<type_list, bool, char, double>>);

    static_assert(std::same_as<two_types<bool, char>,
                               test_detail::indirect_meta_apply<true>::meta_apply<two_types, bool, char>>);
}

auto test_always_true() -> void {
    static_assert(test_detail::always_true<>);
    static_assert(test_detail::always_true<arg<0>>);
    static_assert(test_detail::always_true<arg<0>, bool, char, double>);
}

auto test_gather_signatures() -> void {
    static_assert(
        std::same_as<variant<>,
                     test_detail::gather_signatures<test_std::set_error_t,
                                                    test_std::completion_signatures<test_std::set_stopped_t()>,
                                                    tuple,
                                                    variant>>);

    static_assert(
        std::same_as<variant<>,
                     test_detail::gather_signatures<test_std::set_error_t,
                                                    test_std::completion_signatures<test_std::set_stopped_t()>,
                                                    std::type_identity_t,
                                                    variant>>);

    static_assert(
        std::same_as<variant<tuple<>>,
                     test_detail::gather_signatures<test_std::set_stopped_t,
                                                    test_std::completion_signatures<test_std::set_stopped_t()>,
                                                    tuple,
                                                    variant>>);

    static_assert(
        std::same_as<tuple<>,
                     test_detail::gather_signatures<test_std::set_stopped_t,
                                                    test_std::completion_signatures<test_std::set_stopped_t()>,
                                                    tuple,
                                                    std::type_identity_t>>);

    static_assert(
        std::same_as<variant<tuple<int>, tuple<arg<0>>>,
                     test_detail::gather_signatures<test_std::set_error_t,
                                                    test_std::completion_signatures<test_std::set_value_t(),
                                                                                    test_std::set_value_t(int, arg<0>),
                                                                                    test_std::set_error_t(int),
                                                                                    test_std::set_error_t(arg<0>),
                                                                                    test_std::set_stopped_t()>,
                                                    tuple,
                                                    variant>>);

    static_assert(
        std::same_as<variant<int, arg<0>>,
                     test_detail::gather_signatures<test_std::set_error_t,
                                                    test_std::completion_signatures<test_std::set_value_t(),
                                                                                    test_std::set_value_t(int, arg<0>),
                                                                                    test_std::set_error_t(int),
                                                                                    test_std::set_error_t(arg<0>),
                                                                                    test_std::set_stopped_t()>,
                                                    std::type_identity_t,
                                                    variant>>);

    static_assert(
        std::same_as<
            variant<tuple<>, tuple<int, arg<0>, arg<1>>>,
            test_detail::gather_signatures<test_std::set_value_t,
                                           test_std::completion_signatures<test_std::set_value_t(),
                                                                           test_std::set_value_t(int, arg<0>, arg<1>),
                                                                           test_std::set_error_t(int),
                                                                           test_std::set_error_t(arg<0>),
                                                                           test_std::set_stopped_t()>,
                                           tuple,
                                           variant>>);
}

auto test_value_types_of_t() -> void {
    static_assert(test_std::sender_in<sender>);
    static_assert(std::same_as<sender::empty_signatures, test_std::completion_signatures_of_t<sender>>);
    static_assert(test_std::sender_in<sender, env>);
    static_assert(std::same_as<sender::env_signatures, test_std::completion_signatures_of_t<sender, env>>);
    static_assert(test_std::sender_in<sender, none_env>);
    static_assert(std::same_as<sender::none_signatures, test_std::completion_signatures_of_t<sender, none_env>>);

    static_assert(std::same_as<std::variant<std::tuple<>, std::tuple<arg<0>, arg<1>, arg<2>, arg<3>>>,
                               test_std::value_types_of_t<sender>>);
    static_assert(std::same_as<std::variant<std::tuple<>, std::tuple<arg<0>, arg<1>, arg<2>, arg<3>>>,
                               test_std::value_types_of_t<sender, test_std::env<>>>);
    static_assert(
        std::same_as<std::variant<std::tuple<arg<0>>, std::tuple<arg<1>>, std::tuple<arg<0>, arg<1>, arg<2>, arg<3>>>,
                     test_std::value_types_of_t<sender, env>>);
    static_assert(std::same_as<test_detail::empty_variant, test_std::value_types_of_t<sender, none_env>>);

    static_assert(std::same_as<variant<tuple<>, tuple<arg<0>, arg<1>&, arg<2>&&, const arg<3>&>>,
                               test_std::value_types_of_t<sender, test_std::env<>, tuple, variant>>);
}

auto test_error_types_of_t() -> void {
    static_assert(test_std::sender_in<sender, test_std::env<>>);
    static_assert(
        std::same_as<sender::empty_signatures, test_std::completion_signatures_of_t<sender, test_std::env<>>>);
    static_assert(test_std::sender_in<sender, env>);
    static_assert(std::same_as<sender::env_signatures, test_std::completion_signatures_of_t<sender, env>>);
    static_assert(test_std::sender_in<sender, none_env>);
    static_assert(std::same_as<sender::none_signatures, test_std::completion_signatures_of_t<sender, none_env>>);

    static_assert(std::same_as<std::variant<error>, test_std::error_types_of_t<sender>>);
    static_assert(std::same_as<std::variant<error>, test_std::error_types_of_t<sender, test_std::env<>>>);
    static_assert(std::same_as<std::variant<error, std::exception_ptr>, test_std::error_types_of_t<sender, env>>);
    static_assert(std::same_as<test_detail::empty_variant, test_std::error_types_of_t<sender, none_env>>);
    static_assert(
        std::same_as<variant<const error&, std::exception_ptr>, test_std::error_types_of_t<sender, env, variant>>);
}

auto test_sends_stopped() -> void {
    static_assert(test_std::sender_in<sender, test_std::env<>>);
    static_assert(
        std::same_as<sender::empty_signatures, test_std::completion_signatures_of_t<sender, test_std::env<>>>);
    static_assert(test_std::sender_in<sender, env>);
    static_assert(std::same_as<sender::env_signatures, test_std::completion_signatures_of_t<sender, env>>);
    static_assert(test_std::sender_in<sender, none_env>);
    static_assert(std::same_as<sender::none_signatures, test_std::completion_signatures_of_t<sender, none_env>>);

    static_assert(test_std::sends_stopped<sender>);
    static_assert(test_std::sends_stopped<sender, test_std::env<>>);
    static_assert(test_std::sends_stopped<sender, env>);
    static_assert(not test_std::sends_stopped<sender, none_env>);
}
} // namespace

TEST(exec_utils_cmplsigs) {
    test_completion_signature();
    test_completion_signatures();
    test_valid_completion_signatures();
    test_indirect_meta_apply();
    //-dk:TODO add other components mentioned by [exec.utils.cmplsigs]:
    test_always_true();
    test_gather_signatures();
    test_value_types_of_t();
    test_error_types_of_t();
    test_sends_stopped();
}
