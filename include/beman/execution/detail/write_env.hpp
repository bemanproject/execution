// include/beman/execution/detail/write_env.hpp                     -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_WRITE_ENV
#define INCLUDED_BEMAN_EXECUTION_DETAIL_WRITE_ENV

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <type_traits>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.basic_sender;
import beman.execution.detail.child_type;
import beman.execution.detail.completion_signatures;
import beman.execution.detail.completion_signatures_for;
import beman.execution.detail.data_type;
import beman.execution.detail.default_impls;
import beman.execution.detail.forward_like;
import beman.execution.detail.fwd_env;
import beman.execution.detail.get_env;
import beman.execution.detail.get_completion_signatures;
import beman.execution.detail.get_start_scheduler;
import beman.execution.detail.impls_for;
import beman.execution.detail.join_env;
import beman.execution.detail.make_sender;
import beman.execution.detail.nested_sender_has_affine;
import beman.execution.detail.queryable;
import beman.execution.detail.sender;
import beman.execution.detail.sender_in;
import beman.execution.detail.sender_adaptor_closure;
#else
#include <beman/execution/detail/basic_sender.hpp>
#include <beman/execution/detail/child_type.hpp>
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/completion_signatures_for.hpp>
#include <beman/execution/detail/data_type.hpp>
#include <beman/execution/detail/default_impls.hpp>
#include <beman/execution/detail/forward_like.hpp>
#include <beman/execution/detail/fwd_env.hpp>
#include <beman/execution/detail/get_completion_signatures.hpp>
#include <beman/execution/detail/get_env.hpp>
#include <beman/execution/detail/get_start_scheduler.hpp>
#include <beman/execution/detail/impls_for.hpp>
#include <beman/execution/detail/join_env.hpp>
#include <beman/execution/detail/make_sender.hpp>
#include <beman/execution/detail/nested_sender_has_affine.hpp>
#include <beman/execution/detail/queryable.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/sender_adaptor_closure.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {

template <typename NewEnv, typename... Env>
struct write_env_env_type;

template <typename NewEnv>
struct write_env_env_type<NewEnv> {
    using type = NewEnv;
};

template <typename NewEnv, typename Env>
struct write_env_env_type<NewEnv, Env> {
    using type = decltype(::beman::execution::detail::join_env(
        ::std::declval<NewEnv>(), ::beman::execution::detail::fwd_env(::std::declval<Env>())));
};

struct write_env_t {
    template <::beman::execution::sender Sender, ::beman::execution::detail::queryable Env>
    constexpr auto operator()(Sender&& sender, Env&& env) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Sender>, Sender> &&
                 ::std::is_nothrow_constructible_v<::std::remove_cvref_t<Env>, Env>) {
        return ::beman::execution::detail::make_sender(
            *this, ::std::forward<Env>(env), ::std::forward<Sender>(sender));
    }

    template <::beman::execution::detail::queryable Env>
    constexpr auto operator()(Env&& env) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Env>, Env>) {
        return ::beman::execution::detail::make_sender_adaptor(*this, ::std::forward<Env>(env));
    }

    // A replacement start scheduler can change where the child's affine sender completes.
    template <::beman::execution::sender Sender>
        requires(!::std::invocable<::beman::execution::get_start_scheduler_t,
                                   ::beman::execution::detail::data_type<Sender>>) &&
                ::beman::execution::detail::nested_sender_has_affine<Sender>
    static auto affine(Sender&& sndr) noexcept(
        noexcept(write_env_t{}(::std::declval<::beman::execution::detail::child_type<Sender>>().affine(),
                               ::std::declval<::beman::execution::detail::data_type<Sender>>()))) {
        auto& [_, data, child] = sndr;
        return write_env_t{}(::beman::execution::detail::forward_like<Sender>(child).affine(),
                             ::beman::execution::detail::forward_like<Sender>(data));
    }

  private:
    template <typename, typename...>
    struct get_signatures;
    template <typename NewEnv, typename Child, typename... Env>
        requires ::beman::execution::sender_in<Child, typename write_env_env_type<NewEnv, Env...>::type>
    struct get_signatures<
        ::beman::execution::detail::basic_sender<::beman::execution::detail::write_env_t, NewEnv, Child>,
        Env...> {
        static consteval auto get() {
            return ::beman::execution::get_completion_signatures<Child,
                                                                 typename write_env_env_type<NewEnv, Env...>::type>();
        }
    }; // namespace beman::execution::detail

  public:
    template <typename Sender, typename... Env>
        requires requires { get_signatures<::std::remove_cvref_t<Sender>, Env...>{}; }
    static consteval auto get_completion_signatures() {
        return get_signatures<::std::remove_cvref_t<Sender>, Env...>::get();
    }

    struct impls_for : ::beman::execution::detail::default_impls {
        struct get_env_impl {
            auto operator()(auto, const auto& state, const auto& receiver) const noexcept {
                return ::beman::execution::detail::join_env(
                    state, ::beman::execution::detail::fwd_env(::beman::execution::get_env(receiver)));
            }
        };
        static constexpr auto get_env = get_env_impl{};
        template <typename Self, typename... E>
        static consteval auto check_types() -> void {
            (void)::beman::execution::get_completion_signatures<
                ::beman::execution::detail::child_type<Self>,
                decltype(::beman::execution::detail::join_env(
                    ::std::declval<::beman::execution::detail::data_type<Self>>(),
                    ::beman::execution::detail::fwd_env(::std::declval<E>())))...>();
        }
    };
};
} // namespace beman::execution::detail

namespace beman::execution {
using write_env_t = ::beman::execution::detail::write_env_t;
inline constexpr write_env_t write_env{};
} // namespace beman::execution

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_WRITE_ENV
