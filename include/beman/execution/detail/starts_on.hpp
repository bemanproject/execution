// include/beman/execution/detail/starts_on.hpp                     -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_STARTS_ON
#define INCLUDED_BEMAN_EXECUTION_DETAIL_STARTS_ON

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <type_traits>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.basic_sender;
import beman.execution.detail.child_type;
import beman.execution.detail.completion_signatures;
import beman.execution.detail.completion_signatures_of_t;
import beman.execution.detail.continues_on;
import beman.execution.detail.data_type;
import beman.execution.detail.default_impls;
import beman.execution.detail.dependent_sender;
import beman.execution.detail.env;
import beman.execution.detail.error_types_of_t;
import beman.execution.detail.forward_like;
import beman.execution.detail.fwd_env;
import beman.execution.detail.get_completion_domain;
import beman.execution.detail.get_completion_scheduler;
import beman.execution.detail.get_completion_signatures;
import beman.execution.detail.get_env;
import beman.execution.detail.hide_completion_queries;
import beman.execution.detail.join_env;
import beman.execution.detail.just;
import beman.execution.detail.let;
import beman.execution.detail.make_sender;
import beman.execution.detail.meta.combine;
import beman.execution.detail.meta.unique;
import beman.execution.detail.query_with_default;
import beman.execution.detail.sched_env;
import beman.execution.detail.schedule_result_t;
import beman.execution.detail.scheduler;
import beman.execution.detail.sender;
import beman.execution.detail.sender_for;
import beman.execution.detail.sender_in;
import beman.execution.detail.sends_stopped;
import beman.execution.detail.set_error;
import beman.execution.detail.set_stopped;
import beman.execution.detail.set_value;
#else
#include <beman/execution/detail/basic_sender.hpp>
#include <beman/execution/detail/child_type.hpp>
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/continues_on.hpp>
#include <beman/execution/detail/data_type.hpp>
#include <beman/execution/detail/default_impls.hpp>
#include <beman/execution/detail/dependent_sender.hpp>
#include <beman/execution/detail/env.hpp>
#include <beman/execution/detail/error_types_of_t.hpp>
#include <beman/execution/detail/forward_like.hpp>
#include <beman/execution/detail/fwd_env.hpp>
#include <beman/execution/detail/get_completion_domain.hpp>
#include <beman/execution/detail/get_completion_scheduler.hpp>
#include <beman/execution/detail/get_completion_signatures.hpp>
#include <beman/execution/detail/get_env.hpp>
#include <beman/execution/detail/hide_completion_queries.hpp>
#include <beman/execution/detail/join_env.hpp>
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/let.hpp>
#include <beman/execution/detail/make_sender.hpp>
#include <beman/execution/detail/meta_combine.hpp>
#include <beman/execution/detail/meta_unique.hpp>
#include <beman/execution/detail/query_with_default.hpp>
#include <beman/execution/detail/sched_env.hpp>
#include <beman/execution/detail/schedule_result_t.hpp>
#include <beman/execution/detail/scheduler.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/sender_for.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/sends_stopped.hpp>
#include <beman/execution/detail/set_error.hpp>
#include <beman/execution/detail/set_stopped.hpp>
#include <beman/execution/detail/set_value.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
struct starts_on_t {
    template <::beman::execution::detail::sender_for<::beman::execution::detail::starts_on_t> Sender, typename Env>
        requires ::beman::execution::sender_in<::beman::execution::detail::child_type<Sender>,
                                               ::beman::execution::detail::fwd_env_t<Env>>
    static auto transform_sender(::beman::execution::set_value_t, Sender&& sender, const Env&) {
        auto&&         sched{sender.template get<1>()};
        auto&&         child{sender.template get<2>()};
        constexpr bool is_nothrow = ::std::is_nothrow_move_constructible_v<::std::remove_cvref_t<decltype(child)>>;
        return ::beman::execution::let_value(
            ::beman::execution::continues_on(::beman::execution::just(), sched),
            [child_ = ::beman::execution::detail::forward_like<Sender>(child)]() mutable noexcept(is_nothrow) {
                return ::std::move(child_);
            });
    }

  private:
    template <typename Scheduler, typename ChildAttrs>
    struct attrs : ::beman::execution::detail::hide_completion_queries<ChildAttrs> {
        using base = ::beman::execution::detail::hide_completion_queries<ChildAttrs>;

        attrs(Scheduler sch, ChildAttrs child_attrs) noexcept
            : base(::std::move(child_attrs)), sch(::std::move(sch)) {}

        template <typename Env>
        auto wrap_env(const Env& env) const noexcept {
            return ::beman::execution::detail::join_env(::beman::execution::detail::sched_env(this->sch), env);
        }

        using base::query;

        template <typename Tag, typename... Env>
            requires requires(const attrs& self, const ChildAttrs& child_attrs, const Env&... env) {
                ::beman::execution::get_completion_scheduler<Tag>(child_attrs, self.wrap_env(env)...);
            }
        auto query(::beman::execution::get_completion_scheduler_t<Tag>, const Env&... env) const noexcept {
            return ::beman::execution::get_completion_scheduler<Tag>(this->child_attrs, this->wrap_env(env)...);
        }

        template <typename Tag, typename... Env>
        static auto query(::beman::execution::get_completion_domain_t<Tag>, const Env&...) noexcept
            -> decltype(::beman::execution::get_completion_domain<Tag>(
                ::std::declval<ChildAttrs>(), std::declval<attrs>().wrap_env(::std::declval<Env>())...)) {
            return {};
        }

        Scheduler sch;
    };

    template <typename Sender>
    using transformed_sender = decltype(starts_on_t::transform_sender(
        ::beman::execution::set_value, ::std::declval<Sender>(), ::std::declval<::beman::execution::env<>>()));

  public:
    template <::beman::execution::sender Sender>
        requires(!::beman::execution::dependent_sender<
                    ::beman::execution::schedule_result_t<::beman::execution::detail::data_type<Sender>>>) &&
                ::beman::execution::sender_in<transformed_sender<Sender>>
    static consteval auto get_completion_signatures() {
        return ::beman::execution::get_completion_signatures<transformed_sender<Sender>>();
    }

    struct impls_for : ::beman::execution::detail::default_impls {
        struct get_attrs_impl {
            auto operator()(const auto& sch, const auto& child) const noexcept {
                using Sch        = ::std::remove_cvref_t<decltype(sch)>;
                using ChildAttrs = ::std::remove_cvref_t<decltype(::beman::execution::get_env(child))>;
                return attrs<Sch, ChildAttrs>{sch, ::beman::execution::get_env(child)};
            }
        };
        static constexpr auto get_attrs{get_attrs_impl{}};
    };

    template <::beman::execution::scheduler Scheduler, ::beman::execution::sender Sender>
    auto operator()(Scheduler&& scheduler, Sender&& sender) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Scheduler>, Scheduler> &&
                 ::std::is_nothrow_constructible_v<::std::remove_cvref_t<Sender>, Sender>) {
        return ::beman::execution::detail::make_sender(
            *this, ::std::forward<Scheduler>(scheduler), ::std::forward<Sender>(sender));
    }
};
} // namespace beman::execution::detail

namespace beman::execution {
using starts_on_t = ::beman::execution::detail::starts_on_t;
inline constexpr ::beman::execution::detail::starts_on_t starts_on{};
} // namespace beman::execution

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_STARTS_ON
