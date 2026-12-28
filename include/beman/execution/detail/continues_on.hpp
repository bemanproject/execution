// include/beman/execution/detail/continues_on.hpp                  -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_CONTINUES_ON
#define INCLUDED_BEMAN_EXECUTION_DETAIL_CONTINUES_ON

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <exception>
#include <functional>
#include <type_traits>
#include <tuple>
#include <utility>
#include <variant>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.as_tuple;
import beman.execution.detail.basic_sender;
import beman.execution.detail.child_type;
import beman.execution.detail.completion_signature;
import beman.execution.detail.completion_signatures;
import beman.execution.detail.completion_signatures_for;
import beman.execution.detail.completion_signatures_of_t;
import beman.execution.detail.connect;
import beman.execution.detail.connect_result_t;
import beman.execution.detail.data_type;
import beman.execution.detail.decay_copyable_result_datums;
import beman.execution.detail.decayed_tuple;
import beman.execution.detail.default_impls;
import beman.execution.detail.env;
import beman.execution.detail.env_of_t;
import beman.execution.detail.error_types_of_t;
import beman.execution.detail.fwd_env;
import beman.execution.detail.gather_signatures;
import beman.execution.detail.get_completion_domain;
import beman.execution.detail.get_completion_scheduler;
import beman.execution.detail.get_completion_signatures;
import beman.execution.detail.get_env;
import beman.execution.detail.hide_completion_queries;
import beman.execution.detail.hide_sched;
import beman.execution.detail.impls_for;
import beman.execution.detail.is_decay_copyable_sigs;
import beman.execution.detail.join_env;
import beman.execution.detail.make_sender;
import beman.execution.detail.meta.combine;
import beman.execution.detail.meta.filter;
import beman.execution.detail.meta.prepend;
import beman.execution.detail.meta.to;
import beman.execution.detail.meta.transform;
import beman.execution.detail.meta.unique;
import beman.execution.detail.receiver;
import beman.execution.detail.schedule;
import beman.execution.detail.schedule_from;
import beman.execution.detail.schedule_result_t;
import beman.execution.detail.scheduler;
import beman.execution.detail.sched_env;
import beman.execution.detail.sender;
import beman.execution.detail.sender_adaptor_closure;
import beman.execution.detail.sender_in;
import beman.execution.detail.set_error;
import beman.execution.detail.set_stopped;
import beman.execution.detail.set_value;
import beman.execution.detail.start;
#else
#include <beman/execution/detail/as_tuple.hpp>
#include <beman/execution/detail/basic_sender.hpp>
#include <beman/execution/detail/child_type.hpp>
#include <beman/execution/detail/completion_signature.hpp>
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/completion_signatures_for.hpp>
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/connect.hpp>
#include <beman/execution/detail/connect_result_t.hpp>
#include <beman/execution/detail/data_type.hpp>
#include <beman/execution/detail/decay_copyable_result_datums.hpp>
#include <beman/execution/detail/decayed_tuple.hpp>
#include <beman/execution/detail/default_impls.hpp>
#include <beman/execution/detail/env.hpp>
#include <beman/execution/detail/env_of_t.hpp>
#include <beman/execution/detail/error_types_of_t.hpp>
#include <beman/execution/detail/fwd_env.hpp>
#include <beman/execution/detail/gather_signatures.hpp>
#include <beman/execution/detail/get_completion_domain.hpp>
#include <beman/execution/detail/get_completion_scheduler.hpp>
#include <beman/execution/detail/get_completion_signatures.hpp>
#include <beman/execution/detail/get_env.hpp>
#include <beman/execution/detail/hide_completion_queries.hpp>
#include <beman/execution/detail/hide_sched.hpp>
#include <beman/execution/detail/impls_for.hpp>
#include <beman/execution/detail/is_decay_copyable_sigs.hpp>
#include <beman/execution/detail/join_env.hpp>
#include <beman/execution/detail/make_sender.hpp>
#include <beman/execution/detail/meta_combine.hpp>
#include <beman/execution/detail/meta_filter.hpp>
#include <beman/execution/detail/meta_prepend.hpp>
#include <beman/execution/detail/meta_to.hpp>
#include <beman/execution/detail/meta_transform.hpp>
#include <beman/execution/detail/meta_unique.hpp>
#include <beman/execution/detail/receiver.hpp>
#include <beman/execution/detail/schedule.hpp>
#include <beman/execution/detail/schedule_from.hpp>
#include <beman/execution/detail/schedule_result_t.hpp>
#include <beman/execution/detail/scheduler.hpp>
#include <beman/execution/detail/sched_env.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/sender_adaptor_closure.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/set_error.hpp>
#include <beman/execution/detail/set_stopped.hpp>
#include <beman/execution/detail/set_value.hpp>
#include <beman/execution/detail/start.hpp>
#endif

// ----------------------------------------------------------------------------

#include <beman/execution/detail/suppress_push.hpp>

namespace beman::execution::detail {

struct continues_on_t {
    template <::beman::execution::scheduler Scheduler>
    auto operator()(Scheduler&& scheduler) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Scheduler>, Scheduler>) {
        return ::beman::execution::detail::make_sender_adaptor(*this, ::std::forward<Scheduler>(scheduler));
    }

    template <::beman::execution::sender Sender, ::beman::execution::scheduler Scheduler>
    auto operator()(Sender&& sender, Scheduler&& scheduler) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Sender>, Sender> &&
                 ::std::is_nothrow_constructible_v<::std::remove_cvref_t<Scheduler>, Scheduler>) {
        return ::beman::execution::detail::make_sender(
            *this,
            ::std::forward<Scheduler>(scheduler),
            ::beman::execution::schedule_from(::std::forward<Sender>(sender)));
    }

  private:
    template <typename Tag>
    using is_not_set_value = ::std::negation<::beman::execution::detail::is_set_value<Tag>>;

    template <typename>
    struct decay_sig;

    template <typename Tag, typename... Args>
    struct decay_sig<Tag(Args...)> {
        using type = Tag(::std::decay_t<Args>...);
    };

    template <typename T>
    using decay_sig_t = typename decay_sig<T>::type;

    template <typename Child, typename Env>
    using variant_type = ::beman::execution::detail::meta::unique<::beman::execution::detail::meta::prepend<
        ::std::monostate,
        ::beman::execution::detail::meta::transform<
            ::beman::execution::detail::as_tuple_t,
            ::beman::execution::detail::meta::to<
                ::std::variant,
                ::beman::execution::detail::meta::combine<
                    ::beman::execution::completion_signatures_of_t<Child, Env>,
                    ::std::conditional_t<::beman::execution::detail::is_nothrow_decay_copyable_sigs_v<
                                             ::beman::execution::completion_signatures_of_t<Child, Env>>,
                                         ::beman::execution::completion_signatures<>,
                                         ::beman::execution::completion_signatures<::beman::execution::set_error_t(
                                             ::std::exception_ptr)>>>>>>>;

    template <typename, typename...>
    struct get_signatures;

    template <typename Scheduler, typename Sender, typename... Env>
        requires ::beman::execution::sender_in<::beman::execution::schedule_result_t<Scheduler>,
                                               ::beman::execution::detail::fwd_env_t<Env>...> &&
                 ::beman::execution::sender_in<Sender, ::beman::execution::detail::fwd_env_t<Env>...>
    struct get_signatures<
        ::beman::execution::detail::basic_sender<::beman::execution::detail::continues_on_t, Scheduler, Sender>,
        Env...> {
        static consteval auto get() {
            [[maybe_unused]] auto child_sigs =
                ::beman::execution::get_completion_signatures<Sender, ::beman::execution::detail::fwd_env_t<Env>...>();
            [[maybe_unused]] auto sched_sigs =
                ::beman::execution::get_completion_signatures<::beman::execution::schedule_result_t<Scheduler>,
                                                              ::beman::execution::detail::fwd_env_t<Env>...>();
            using child_sigs_t     = decltype(child_sigs);
            using extra_sigs_t     = ::beman::execution::detail::meta::filter<is_not_set_value, decltype(sched_sigs)>;
            using error_completion = ::std::conditional_t<
                ::beman::execution::detail::is_nothrow_decay_copyable_sigs_v<child_sigs_t>,
                ::beman::execution::completion_signatures<>,
                ::beman::execution::completion_signatures<::beman::execution::set_error_t(::std::exception_ptr)>>;
            using type = ::beman::execution::detail::meta::unique<::beman::execution::detail::meta::combine<
                ::beman::execution::detail::meta::transform<decay_sig_t, child_sigs_t>,
                error_completion,
                extra_sigs_t>>;
            return type{};
        }
    };

    template <typename Scheduler, typename ChildAttrs>
    struct attrs : ::beman::execution::detail::hide_completion_queries<ChildAttrs> {
        using base = ::beman::execution::detail::hide_completion_queries<ChildAttrs>;

        attrs(Scheduler sch, ChildAttrs child_attrs) noexcept
            : base(::std::move(child_attrs)), sch(::std::move(sch)) {}

        template <typename Tag, typename Env>
        auto wrap_env(const Env& env) const noexcept {
            using tag_t = ::std::conditional_t<::std::same_as<Tag, void>, ::beman::execution::set_value_t, Tag>;
            if constexpr (requires { ::beman::execution::get_completion_scheduler<tag_t>(this->child_attrs, env); }) {
                auto compl_sch = ::beman::execution::get_completion_scheduler<tag_t>(this->child_attrs, env);
                return ::beman::execution::detail::join_env(
                    ::beman::execution::detail::sched_env(::std::move(compl_sch)),
                    ::beman::execution::detail::hide_sched(env));
            } else {
                return ::beman::execution::detail::fwd_env(env);
            }
        }

        using base::query;

        template <typename Tag, typename... Env>
            requires requires(const attrs& self, const Scheduler& scheduler, const Env&... env) {
                ::beman::execution::get_completion_scheduler<Tag>(scheduler, self.template wrap_env<Tag>(env)...);
            }
        auto query(::beman::execution::get_completion_scheduler_t<Tag>, const Env&... env) const noexcept {
            return ::beman::execution::get_completion_scheduler<Tag>(this->sch, this->template wrap_env<Tag>(env)...);
        }

        template <typename Tag, typename... Env>
            requires requires(const attrs& self, const Scheduler& scheduler, const Env&... env) {
                ::beman::execution::get_completion_domain<Tag>(scheduler, self.template wrap_env<Tag>(env)...);
            }
        auto query(::beman::execution::get_completion_domain_t<Tag>, const Env&... env) const noexcept {
            return ::beman::execution::get_completion_domain<Tag>(this->sch, this->template wrap_env<Tag>(env)...);
        }

        Scheduler sch;
    };

  public:
    template <typename Sender, typename... Env>
        requires requires { get_signatures<::std::remove_cvref_t<Sender>, Env...>{}; }
    static consteval auto get_completion_signatures() {
        return get_signatures<::std::remove_cvref_t<Sender>, Env...>::get();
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

        template <typename State>
        struct upstream_receiver {
            using receiver_concept = ::beman::execution::receiver_tag;
            State* state;

            auto set_value() && noexcept -> void {
                ::std::visit(
                    [this]<typename Tuple>(Tuple& result) noexcept -> void {
                        if constexpr (!::std::same_as<::std::monostate, Tuple>) {
                            ::std::apply(
                                [this](auto&& tag, auto&&... args) {
                                    tag(::std::move(this->state->receiver), ::std::move(args)...);
                                },
                                result);
                        }
                    },
                    state->async_result);
            }

            template <typename Error>
            auto set_error(Error&& err) && noexcept -> void {
                ::beman::execution::set_error(std::move(state->receiver), std::forward<Error>(err));
            }

            auto set_stopped() && noexcept -> void { ::beman::execution::set_stopped(std::move(state->receiver)); }

            auto get_env() const noexcept -> decltype(auto) {
                return ::beman::execution::detail::fwd_env(::beman::execution::get_env(state->receiver));
            }
        };

        template <typename Receiver, typename Variant>
        struct state_base {
            Receiver& receiver;
            Variant   async_result{};
        };

        template <typename Receiver, typename Scheduler, typename Variant>
        struct state_type : state_base<Receiver, Variant> {
            using receiver_t = upstream_receiver<state_base<Receiver, Variant>>;
            using operation_t =
                ::beman::execution::connect_result_t<::beman::execution::schedule_result_t<Scheduler&>, receiver_t>;
            operation_t op_state;

            static constexpr bool nothrow() {
                return noexcept(::beman::execution::connect(::beman::execution::schedule(::std::declval<Scheduler&>()),
                                                            receiver_t{nullptr}));
            }
            explicit state_type(Scheduler& sch, Receiver& rcvr) noexcept(nothrow())
                : state_base<Receiver, Variant>{rcvr},
                  op_state(::beman::execution::connect(::beman::execution::schedule(sch), receiver_t{this})) {}
        };

        struct get_state_impl {
            template <typename Sender, typename Receiver>
                requires ::beman::execution::sender_in<
                    ::beman::execution::detail::child_type<Sender>,
                    ::beman::execution::detail::fwd_env_t<::beman::execution::env_of_t<Receiver>>>
            auto operator()(Sender&& sender, Receiver& receiver) const {
                auto& sch = sender.template get<1>();

                using sched_t = ::std::remove_reference_t<decltype(sch)>;
                using variant_t =
                    variant_type<::beman::execution::detail::child_type<Sender>,
                                 ::beman::execution::detail::fwd_env_t<::beman::execution::env_of_t<Receiver>>>;

                return state_type<Receiver, sched_t, variant_t>(sch, receiver);
            }
        };
        static constexpr auto get_state{get_state_impl{}};

        struct complete_impl {
            template <typename Tag, typename... Args>
            auto operator()(auto, auto& state, auto&, Tag, Args&&... args) const noexcept -> void {
                using result_t         = ::beman::execution::detail::decayed_tuple<Tag, Args...>;
                constexpr bool nothrow = (::std::is_nothrow_constructible_v<::std::decay_t<Args>, Args> && ...);

                BEMAN_EXECUTION_TRY {
                    ::std::invoke([&]() noexcept(nothrow) {
                        state.async_result.template emplace<result_t>(Tag(), ::std::forward<Args>(args)...);
                    });
                }
                BEMAN_EXECUTION_CATCH(...) {
                    if constexpr (!nothrow) {
                        state.async_result
                            .template emplace<::std::tuple<::beman::execution::set_error_t, ::std::exception_ptr>>(
                                ::beman::execution::set_error, ::std::current_exception());
                    }
                }

                ::beman::execution::start(state.op_state);
            }
        };
        static constexpr auto complete{complete_impl{}};
        template <typename Sender, typename... E>
        static consteval auto check_types() -> void {
            ::beman::execution::get_completion_signatures<
                ::beman::execution::schedule_result_t<::beman::execution::detail::data_type<Sender>>,
                ::beman::execution::detail::fwd_env_t<E>...>();
            auto cs = ::beman::execution::get_completion_signatures<::beman::execution::detail::child_type<Sender>,
                                                                    ::beman::execution::detail::fwd_env_t<E>...>();
            ::beman::execution::detail::decay_copyable_result_datums(cs);
        }
    };
};

} // namespace beman::execution::detail

#include <beman/execution/detail/suppress_pop.hpp>

namespace beman::execution {
using continues_on_t = ::beman::execution::detail::continues_on_t;
inline constexpr continues_on_t continues_on{};
} // namespace beman::execution

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_CONTINUES_ON
