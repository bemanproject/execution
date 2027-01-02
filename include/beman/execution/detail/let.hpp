// include/beman/execution/detail/let.hpp                           -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_LET
#define INCLUDED_BEMAN_EXECUTION_DETAIL_LET

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <exception>
#include <functional>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.allocator_aware_forward;
import beman.execution.detail.child_type;
import beman.execution.detail.basic_sender;
import beman.execution.detail.call_result_t;
import beman.execution.detail.completion_signatures;
import beman.execution.detail.completion_signatures_of_t;
import beman.execution.detail.connect;
import beman.execution.detail.data_type;
import beman.execution.detail.decayed_tuple;
import beman.execution.detail.default_impls;
import beman.execution.detail.dependent_sender;
import beman.execution.detail.emplace_from;
import beman.execution.detail.env;
import beman.execution.detail.env_of_t;
import beman.execution.detail.forward_like;
import beman.execution.detail.fwd_env;
import beman.execution.detail.gather_signatures;
import beman.execution.detail.get_env;
import beman.execution.detail.get_completion_domain;
import beman.execution.detail.get_completion_scheduler;
import beman.execution.detail.get_completion_signatures;
import beman.execution.detail.get_domain;
import beman.execution.detail.hide_completion_queries;
import beman.execution.detail.impls_for;
import beman.execution.detail.join_env;
import beman.execution.detail.make_env;
import beman.execution.detail.make_sender;
import beman.execution.detail.meta.combine;
import beman.execution.detail.meta.filter;
import beman.execution.detail.meta.prepend;
import beman.execution.detail.meta.to;
import beman.execution.detail.meta.transform;
import beman.execution.detail.meta.unique;
import beman.execution.detail.movable_value;
import beman.execution.detail.overload_set;
import beman.execution.detail.receiver;
import beman.execution.detail.sched_env;
import beman.execution.detail.sender;
import beman.execution.detail.sender_adaptor_closure;
import beman.execution.detail.sender_in;
import beman.execution.detail.set_error;
import beman.execution.detail.set_stopped;
import beman.execution.detail.set_value;
import beman.execution.detail.start;
import beman.execution.detail.type_list;
#else
#include <beman/execution/detail/allocator_aware_forward.hpp>
#include <beman/execution/detail/basic_sender.hpp>
#include <beman/execution/detail/call_result_t.hpp>
#include <beman/execution/detail/child_type.hpp>
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/connect.hpp>
#include <beman/execution/detail/data_type.hpp>
#include <beman/execution/detail/decayed_tuple.hpp>
#include <beman/execution/detail/default_impls.hpp>
#include <beman/execution/detail/dependent_sender.hpp>
#include <beman/execution/detail/emplace_from.hpp>
#include <beman/execution/detail/env.hpp>
#include <beman/execution/detail/env_of_t.hpp>
#include <beman/execution/detail/forward_like.hpp>
#include <beman/execution/detail/fwd_env.hpp>
#include <beman/execution/detail/gather_signatures.hpp>
#include <beman/execution/detail/get_completion_domain.hpp>
#include <beman/execution/detail/get_completion_scheduler.hpp>
#include <beman/execution/detail/get_completion_signatures.hpp>
#include <beman/execution/detail/get_domain.hpp>
#include <beman/execution/detail/get_env.hpp>
#include <beman/execution/detail/hide_completion_queries.hpp>
#include <beman/execution/detail/impls_for.hpp>
#include <beman/execution/detail/join_env.hpp>
#include <beman/execution/detail/make_env.hpp>
#include <beman/execution/detail/make_sender.hpp>
#include <beman/execution/detail/meta_combine.hpp>
#include <beman/execution/detail/meta_filter.hpp>
#include <beman/execution/detail/meta_prepend.hpp>
#include <beman/execution/detail/meta_to.hpp>
#include <beman/execution/detail/meta_transform.hpp>
#include <beman/execution/detail/meta_unique.hpp>
#include <beman/execution/detail/movable_value.hpp>
#include <beman/execution/detail/overload_set.hpp>
#include <beman/execution/detail/receiver.hpp>
#include <beman/execution/detail/sched_env.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/sender_adaptor_closure.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/set_error.hpp>
#include <beman/execution/detail/set_stopped.hpp>
#include <beman/execution/detail/set_value.hpp>
#include <beman/execution/detail/start.hpp>
#include <beman/execution/detail/type_list.hpp>
#endif

// ----------------------------------------------------------------------------

#include <beman/execution/detail/suppress_push.hpp>

namespace beman::execution::detail {
template <typename LetFn, typename... Ts>
concept let_valid_function =
    (::std::constructible_from<::std::decay_t<Ts>, Ts> && ...) && ::std::invocable<LetFn, ::std::decay_t<Ts>&...> &&
    ::beman::execution::sender<::std::invoke_result_t<LetFn, ::std::decay_t<Ts>&...>>;
template <typename Tag, typename>
struct let_other_completion : ::std::true_type {};
template <typename Tag, typename... A>
struct let_other_completion<Tag, Tag(A...)> : ::std::false_type {};
template <typename Tag, typename>
struct let_matching_completion : ::std::false_type {};
template <typename Tag, typename... A>
struct let_matching_completion<Tag, Tag(A...)> : ::std::true_type {};

template <typename, typename>
struct get_successor_senders;

template <typename Fun, typename... Args>
struct get_successor_senders<Fun, ::beman::execution::detail::type_list<Args...>> {
    using type = std::invoke_result_t<Fun, ::std::decay_t<Args>&...>;
};

template <typename, typename>
struct non_dependent_successor_helper;

template <typename Fun, typename... TypeLists>
struct non_dependent_successor_helper<Fun, ::beman::execution::detail::type_list<TypeLists...>>
    : std::bool_constant<(... &&
                          !::beman::execution::dependent_sender<
                              typename ::beman::execution::detail::get_successor_senders<Fun, TypeLists>::type>)> {};

template <typename Completion, typename Child, typename Fun>
using non_dependent_successor = ::beman::execution::detail::non_dependent_successor_helper<
    Fun,
    ::beman::execution::detail::gather_signatures<Completion,
                                                  ::beman::execution::completion_signatures_of_t<Child>,
                                                  ::beman::execution::detail::type_list,
                                                  ::beman::execution::detail::type_list>>;

template <typename, typename, typename>
struct successor_in_helper;

template <typename Env, typename Fun, typename... TypeLists>
struct successor_in_helper<Env, Fun, ::beman::execution::detail::type_list<TypeLists...>>
    : std::bool_constant<(... && ::beman::execution::sender_in<
                                     typename ::beman::execution::detail::get_successor_senders<Fun, TypeLists>::type,
                                     Env>)> {};

template <typename Completion, typename Child, typename Fun, typename Env>
using successor_in = ::beman::execution::detail::successor_in_helper<
    Env,
    Fun,
    ::beman::execution::detail::gather_signatures<Completion,
                                                  ::beman::execution::completion_signatures_of_t<Child, Env>,
                                                  ::beman::execution::detail::type_list,
                                                  ::beman::execution::detail::type_list>>;

template <typename Completion>
struct let_t {
    template <::beman::execution::detail::movable_value Fun>
    auto operator()(Fun&& fun) const noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Fun>, Fun>) {
        return ::beman::execution::detail::make_sender_adaptor(*this, ::std::forward<Fun>(fun));
    }
    template <::beman::execution::sender Sender, ::beman::execution::detail::movable_value Fun>
    auto operator()(Sender&& sender, Fun&& fun) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Sender>, Sender> &&
                 ::std::is_nothrow_constructible_v<::std::remove_cvref_t<Fun>, Fun>) {
        return ::beman::execution::detail::make_sender(*this, ::std::forward<Fun>(fun), std::forward<Sender>(sender));
    }

    template <typename Sender, typename Env>
    static auto let_env(const Sender& sender, const Env& e) noexcept {
        if constexpr (requires {
                          ::beman::execution::detail::sched_env(
                              ::beman::execution::get_completion_scheduler<Completion>(
                                  ::beman::execution::get_env(sender), ::beman::execution::detail::fwd_env(e)));
                      }) {
            return ::beman::execution::detail::sched_env(::beman::execution::get_completion_scheduler<Completion>(
                ::beman::execution::get_env(sender), ::beman::execution::detail::fwd_env(e)));
        } else if constexpr (requires {
                                 ::beman::execution::detail::make_env(
                                     ::beman::execution::get_domain,
                                     ::beman::execution::get_completion_domain<Completion>(
                                         ::beman::execution::get_env(sender), ::beman::execution::detail::fwd_env(e)));
                             })
            return ::beman::execution::detail::make_env(
                ::beman::execution::get_domain,
                ::beman::execution::get_completion_domain<Completion>(::beman::execution::get_env(sender),
                                                                      ::beman::execution::detail::fwd_env(e)));
        else {
            return ::beman::execution::env<>{};
        }
    }

    template <typename Sndr, typename Env>
    using let_env_t = decltype(let_env(::std::declval<Sndr>(), ::std::declval<Env>()));

  private:
    template <typename, typename>
    struct apply_decayed;
    template <typename Fun, typename... Args>
    struct apply_decayed<Fun, Completion(Args...)> {
        static_assert(::std::invocable<Fun, ::std::decay_t<Args>&...>,
                      "The callback function object of the `let` adapter shall be invocable with `Args&...`");
        using sender_type = ::beman::execution::detail::call_result_t<Fun, ::std::decay_t<Args>&...>;
        static_assert(::beman::execution::sender<sender_type>, "`Fun` shall return a sender");
        using completions = ::std::conditional_t<
            noexcept(::std::declval<Fun>()(::std::declval<::std::decay_t<Args>&>()...)),
            ::beman::execution::completion_signatures<>,
            ::beman::execution::completion_signatures<::beman::execution::set_error_t(::std::exception_ptr)>>;
    };

    template <typename T>
    using other_completion = let_other_completion<Completion, T>;

    template <typename T>
    using matching_completion = let_matching_completion<Completion, T>;

    template <typename Child, typename Env>
    using successor_env =
        ::beman::execution::detail::join_env<let_env_t<Child, Env>, ::beman::execution::detail::fwd_env<Env>>;

    template <typename, typename...>
    struct get_signatures;

    template <typename Fun, typename Child>
        requires ::beman::execution::detail::non_dependent_successor<Completion, Child, Fun>::value
    struct get_signatures<::beman::execution::detail::basic_sender<let_t, Fun, Child>>
        : get_signatures<::beman::execution::detail::basic_sender<let_t, Fun, Child>, ::beman::execution::env<>> {};

    template <typename Fun, typename Child, typename Env>
        requires ::beman::execution::sender_in<Child, ::beman::execution::detail::fwd_env_t<Env>> &&
                 ::beman::execution::detail::successor_in<Completion, Child, Fun, successor_env<Child, Env>>::value
    struct get_signatures<
        ::beman::execution::detail::basic_sender<::beman::execution::detail::let_t<Completion>, Fun, Child>,
        Env> {
        template <typename>
        struct get_completions;
        template <typename... Sigs>
        struct get_completions<::beman::execution::completion_signatures<Sigs...>> {
            using type = ::beman::execution::detail::meta::unique<::beman::execution::detail::meta::combine<
                ::beman::execution::completion_signatures<>,
                ::beman::execution::completion_signatures_of_t<typename apply_decayed<Fun, Sigs>::sender_type,
                                                               successor_env<Child, Env>>...,
                typename apply_decayed<Fun, Sigs>::completions...>>;
        };

        using upstream_completions =
            ::beman::execution::completion_signatures_of_t<Child, ::beman::execution::detail::fwd_env<Env>>;
        using other_completions = ::beman::execution::detail::meta::filter<other_completion, upstream_completions>;
        using matching_completions =
            ::beman::execution::detail::meta::filter<matching_completion, upstream_completions>;
        using type = ::beman::execution::detail::meta::unique<
            ::beman::execution::detail::meta::combine<typename get_completions<matching_completions>::type,
                                                      other_completions>>;

        static consteval auto get() noexcept { return type{}; }
    };

  public:
    template <typename Sender, typename... Env>
        requires requires { get_signatures<::std::remove_cvref_t<Sender>, Env...>{}; }
    static consteval auto get_completion_signatures() {
        return get_signatures<::std::remove_cvref_t<Sender>, Env...>::get();
    }

    struct impls_for : ::beman::execution::detail::default_impls {
        template <typename Receiver, typename Env>
        struct let_receiver {
            using receiver_concept = ::beman::execution::receiver_tag;

            Receiver&             receiver;
            ::std::optional<Env>& env;

            auto get_env() const noexcept -> decltype(auto) {
                using fwd_t =
                    decltype(::beman::execution::detail::fwd_env(::beman::execution::get_env(this->receiver)));
                return ::beman::execution::detail::join_env<const Env&, fwd_t>(
                    *this->env, ::beman::execution::detail::fwd_env(::beman::execution::get_env(this->receiver)));
            }
            template <typename Error>
            auto set_error(Error&& error) && noexcept -> void {
                this->env.reset();
                ::beman::execution::set_error(::std::move(this->receiver), ::std::forward<Error>(error));
            }
            auto set_stopped() && noexcept -> void {
                this->env.reset();
                ::beman::execution::set_stopped(::std::move(this->receiver));
            }
            template <typename... Args>
            auto set_value(Args&&... args) && noexcept -> void {
                this->env.reset();
                ::beman::execution::set_value(::std::move(this->receiver), ::std::forward<Args>(args)...);
            }
        };

        template <typename>
        struct filter_pred : ::std::false_type {};
        template <typename... A>
        struct filter_pred<Completion(A...)> : ::std::true_type {};
        template <typename>
        struct to_tuple;
        template <typename C, typename... A>
        struct to_tuple<C(A...)> {
            using type = ::beman::execution::detail::decayed_tuple<A...>;
        };
        template <typename T>
        using to_tuple_t = typename to_tuple<T>::type;
        template <typename Fun, typename Receiver, typename Env>
        struct to_state {
            template <typename Tuple>
            using trans =
                decltype(::beman::execution::connect(::std::apply(::std::declval<Fun>(), ::std::declval<Tuple&>()),
                                                     ::std::declval<let_receiver<Receiver, Env>>()));
        };

        static constexpr auto get_state{
            []<typename Sender, typename Receiver>(Sender&& sender, Receiver&& receiver) noexcept(
                noexcept(::beman::execution::detail::allocator_aware_forward(
                    ::std::declval<::beman::execution::detail::child_type<Sender>>, receiver))) {
                auto& fun{sender.template get<1>()};
                auto& child{sender.template get<2>()};

                using fun_t   = ::std::remove_cvref_t<decltype(fun)>;
                using child_t = ::std::remove_cvref_t<decltype(child)>;
                using env_t   = let_env_t<child_t, ::beman::execution::env_of_t<Receiver>>;
                using sigs_t =
                    ::beman::execution::completion_signatures_of_t<child_t, ::beman::execution::env_of_t<Receiver>>;
                using comp_sigs_t = ::beman::execution::detail::meta::filter<filter_pred, sigs_t>;
                using type_list_t = ::beman::execution::detail::meta::to<::std::variant, comp_sigs_t>;
                using tuples_t    = ::beman::execution::detail::meta::transform<to_tuple_t, type_list_t>;
                using unique_t    = ::beman::execution::detail::meta::unique<tuples_t>;
                using args_t      = ::beman::execution::detail::meta::prepend<std::monostate, unique_t>;
                using ops_t       = ::beman::execution::detail::meta::prepend<
                    ::std::monostate,
                    ::beman::execution::detail::meta::unique<::beman::execution::detail::meta::transform<
                        to_state<fun_t, ::std::remove_cvref_t<Receiver>, env_t>::template trans,
                        tuples_t>>>;

                struct state_t {
                    fun_t                  fun;
                    ::std::optional<env_t> env;
                    args_t                 args;
                    ops_t                  ops2;
                };
                return state_t{beman::execution::detail::allocator_aware_forward(
                                   ::beman::execution::detail::forward_like<Sender>(fun), receiver),
                               ::beman::execution::detail::let_t<Completion>::let_env(
                                   child, ::beman::execution::get_env(receiver)),
                               {},
                               {}};
            }};

        struct get_attrs_impl {
            auto operator()(const auto&, const auto& child) const noexcept {
                using ChildAttrs = ::std::remove_cvref_t<decltype(::beman::execution::get_env(child))>;
                return ::beman::execution::detail::hide_completion_queries<ChildAttrs>{
                    ::beman::execution::get_env(child)};
            }
        };
        static constexpr auto get_attrs{get_attrs_impl{}};

        template <typename Receiver, typename Env, typename Fun, typename... Args>
        static constexpr bool nothrow =
            ::std::is_nothrow_constructible_v<::beman::execution::detail::decayed_tuple<Args...>, Args...> &&
            noexcept(::beman::execution::connect(
                ::std::invoke(::std::move(::std::declval<Fun>()), ::std::declval<::std::decay_t<Args>&>()...),
                ::std::declval<let_receiver<Receiver, Env>>()));

        template <typename Receiver, typename... Args>
        static auto let_bind(auto& state, Receiver& receiver, Args&&... args) {
            using args_t = ::beman::execution::detail::decayed_tuple<Args...>;
            auto mkop{[&] {
                auto& tpl = state.args.template emplace<args_t>(::std::forward<Args>(args)...);
                return ::beman::execution::connect(
                    ::std::apply(::std::move(state.fun), tpl),
                    let_receiver<Receiver, ::std::remove_cvref_t<decltype(*state.env)>>{receiver, state.env});
            }};
            ::beman::execution::start(
                state.ops2.template emplace<decltype(mkop())>(beman::execution::detail::emplace_from{mkop}));
        }
        struct complete_impl {
            template <typename Tag, typename Receiver, typename... Args>
            auto operator()(auto, auto& state, Receiver& receiver, Tag, Args&&... args) const {
                if constexpr (::std::same_as<Tag, Completion>) {
                    BEMAN_EXECUTION_TRY { (let_bind)(state, receiver, ::std::forward<Args>(args)...); }
                    BEMAN_EXECUTION_CATCH(...) {
                        if constexpr (not nothrow<Receiver,
                                                  typename decltype(state.env)::value_type,
                                                  decltype(state.fun),
                                                  Args...>) {
                            state.env.reset();
                            ::beman::execution::set_error(::std::move(receiver), ::std::current_exception());
                        }
                    }
                } else {
                    state.env.reset();
                    Tag()(::std::move(receiver), ::std::forward<Args>(args)...);
                }
            }
        };
        static constexpr auto complete{complete_impl{}};

        struct let_exception : ::std::exception {
            const char* msg;
            explicit let_exception(const char* msg) noexcept : msg(msg) {}
            const char* what() const noexcept override { return this->msg; }
        };

        template <typename Sender, typename... Env>
        static consteval auto check_types() -> void {
            using let_fn = ::std::remove_cvref_t<::beman::execution::detail::data_type<Sender>>;
            auto cs = ::beman::execution::get_completion_signatures<::beman::execution::detail::child_type<Sender>,
                                                                    ::beman::execution::detail::fwd_env_t<Env>...>();
            auto fn = []<class... Ts>(Completion (*)(Ts...)) {
                if constexpr (!::beman::execution::detail::let_valid_function<let_fn, Ts...>) {
                    BEMAN_EXECUTION_THROW(let_exception{"let_valid_function failed"});
                } else if constexpr (0u < sizeof...(Env) &&
                                     !(::beman::execution::sender_in<
                                           ::std::invoke_result_t<let_fn, ::std::decay_t<Ts>&...>,
                                           decltype(::beman::execution::detail::join_env(
                                               let_env(
                                                   ::std::declval<::beman::execution::detail::child_type<Sender>>(),
                                                   ::std::declval<Env>()),
                                               ::beman::execution::detail::fwd_env(::std::declval<Env>())))> &&
                                       ...)) {
                    BEMAN_EXECUTION_THROW(let_exception{"sender_in check failed"});
                }
            };
            cs.for_each(::beman::execution::detail::overload_set(fn, [](auto) {}));
        }
    };
};

} // namespace beman::execution::detail

#include <beman/execution/detail/suppress_pop.hpp>

namespace beman::execution {
using let_error_t   = ::beman::execution::detail::let_t<::beman::execution::set_error_t>;
using let_stopped_t = ::beman::execution::detail::let_t<::beman::execution::set_stopped_t>;
using let_value_t   = ::beman::execution::detail::let_t<::beman::execution::set_value_t>;

inline constexpr ::beman::execution::let_error_t   let_error{};
inline constexpr ::beman::execution::let_stopped_t let_stopped{};
inline constexpr ::beman::execution::let_value_t   let_value{};
} // namespace beman::execution

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_LET
