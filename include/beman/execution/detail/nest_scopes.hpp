// include/beman/execution/detail/nest_scopes.hpp                     -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_NEST_SCOPES
#define INCLUDED_BEMAN_EXECUTION_DETAIL_NEST_SCOPES

#include <beman/execution/detail/common.hpp>
#include <beman/execution/detail/suppress_push.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <cstddef>
#include <exception>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.basic_sender;
import beman.execution.detail.completion_signatures_of_t;
import beman.execution.detail.completion_signature;
import beman.execution.detail.completion_signatures;
import beman.execution.detail.completion_storage;
import beman.execution.detail.connect;
import beman.execution.detail.connect_result_t;
import beman.execution.detail.default_impls;
import beman.execution.detail.elide;
import beman.execution.detail.enter_scope_sender;
import beman.execution.detail.enter_scope_sender_in;
import beman.execution.detail.env_of_t;
import beman.execution.detail.exit_scope_sender_in;
import beman.execution.detail.exit_scope_sender_of_t;
import beman.execution.detail.get_env;
import beman.execution.detail.just;
import beman.execution.detail.make_sender;
import beman.execution.detail.meta.combine;
import beman.execution.detail.meta.filter;
import beman.execution.detail.meta.unique;
import beman.execution.detail.nothrow_callable;
import beman.execution.detail.nothrow_connectable;
import beman.execution.detail.product_type;
import beman.execution.detail.operation_state;
import beman.execution.detail.receiver;
import beman.execution.detail.sender;
import beman.execution.detail.set_error;
import beman.execution.detail.set_stopped;
import beman.execution.detail.set_value;
import beman.execution.detail.start;
#else
#include <beman/execution/detail/basic_sender.hpp>
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/completion_signature.hpp>
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/completion_storage.hpp>
#include <beman/execution/detail/connect.hpp>
#include <beman/execution/detail/connect_result_t.hpp>
#include <beman/execution/detail/default_impls.hpp>
#include <beman/execution/detail/elide.hpp>
#include <beman/execution/detail/enter_scope_sender.hpp>
#include <beman/execution/detail/enter_scope_sender_in.hpp>
#include <beman/execution/detail/env_of_t.hpp>
#include <beman/execution/detail/exit_scope_sender_in.hpp>
#include <beman/execution/detail/exit_scope_sender_of_t.hpp>
#include <beman/execution/detail/get_env.hpp>
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/make_sender.hpp>
#include <beman/execution/detail/meta_combine.hpp>
#include <beman/execution/detail/meta_filter.hpp>
#include <beman/execution/detail/meta_unique.hpp>
#include <beman/execution/detail/nothrow_callable.hpp>
#include <beman/execution/detail/nothrow_connectable.hpp>
#include <beman/execution/detail/product_type.hpp>
#include <beman/execution/detail/operation_state.hpp>
#include <beman/execution/detail/receiver.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/set_error.hpp>
#include <beman/execution/detail/set_stopped.hpp>
#include <beman/execution/detail/set_value.hpp>
#include <beman/execution/detail/start.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {

/// Given the exit sender types `Exits...` in scope entry order, this sender runs the acquired exit senders in reverse
/// order.
template <typename... Exits>
struct nested_exit_sender {
    using sender_concept = ::beman::execution::sender_tag;
    using exits_t        = ::std::tuple<::std::optional<Exits>...>;

    /// Exit senders in scope entry order. Only successfully entered scopes have an exit sender.
    exits_t exits_;

    template <typename, typename... Env>
        requires(::beman::execution::exit_scope_sender_in<Exits, Env...> && ...)
    static consteval auto get_completion_signatures() noexcept {
        return ::beman::execution::completion_signatures<::beman::execution::set_value_t()>{};
    }

    /// The operation state for exiting the nested scopes.
    template <typename Receiver, typename Indices>
    struct state;

    template <typename Receiver, ::std::size_t... Is>
    struct state<Receiver, ::std::index_sequence<Is...>> {
        using operation_state_concept = ::beman::execution::operation_state_tag;
        using env_t                   = ::beman::execution::env_of_t<Receiver>;

        /// Receiver for the exit of scope `I`.
        template <::std::size_t I>
        struct exit_receiver {
            using receiver_concept = ::beman::execution::receiver_tag;

            /// The enclosing exit operation state, which outlives this receiver.
            state& owner_;

            auto get_env() const noexcept -> env_t { return ::beman::execution::get_env(owner_.receiver_); }
            void set_value() && noexcept { owner_.template exit_next<I>(); }
        };

        /// The receiver to complete once all entered scopes have exited.
        Receiver receiver_;
        /// The exit senders in scope entry order, each held until its scope is ready to exit.
        exits_t exits_;
        /// The operation state for the current scope exit, empty before the first exit starts.
        ::std::variant<::std::monostate, ::beman::execution::connect_result_t<Exits, exit_receiver<Is>>...> op_{};

        /// Exits the innermost remaining scope among the first `N` scopes, or completes if none remain.
        template <::std::size_t N>
        void exit_next() noexcept {
            if constexpr (N == 0) {
                ::beman::execution::set_value(::std::move(receiver_));
            } else {
                auto& exit = ::std::get<N - 1>(exits_);
                if (!exit) {
                    exit_next<N - 1>();
                    return;
                }
                auto& next = op_.template emplace<N>(::beman::execution::detail::elide([&]() noexcept {
                    return ::beman::execution::connect(::std::move(*exit), exit_receiver<N - 1>{*this});
                }));
                ::beman::execution::start(next);
            }
        }

        void start() & noexcept { exit_next<sizeof...(Exits)>(); }
    };

    /// Creates an exit operation that owns its receiver, copied from an lvalue or moved from an rvalue.
    template <::beman::execution::receiver Receiver>
        requires(
            ::beman::execution::exit_scope_sender_in<Exits,
                                                     ::beman::execution::env_of_t<::std::remove_cvref_t<Receiver>>> &&
            ...)
    auto connect(Receiver&& receiver) && noexcept(
        ::std::is_nothrow_constructible_v<::std::remove_cvref_t<Receiver>, Receiver>)
        -> state<::std::remove_cvref_t<Receiver>, ::std::index_sequence_for<Exits...>> {
        return {::std::remove_cvref_t<Receiver>(::std::forward<Receiver>(receiver)), ::std::move(exits_)};
    }
};

/// The type of the `nest_scopes` algorithm.
struct nest_scopes_t {
    /// Creates a scope whose entry and exit both complete immediately.
    auto operator()() const noexcept { return ::beman::execution::just(::beman::execution::just()); }

    /// Returns a decay-copy of `scope`.
    template <::beman::execution::enter_scope_sender Scope>
    auto operator()(Scope&& scope) const noexcept(::std::is_nothrow_constructible_v<::std::decay_t<Scope>, Scope>) {
        return ::std::decay_t<Scope>(::std::forward<Scope>(scope));
    }

    /// Creates a sender that enters `scopes` in order and yields a sender that exits them in reverse order.
    template <::beman::execution::enter_scope_sender... Scopes>
        requires(sizeof...(Scopes) > 1)
    auto operator()(Scopes&&... scopes) const noexcept(noexcept(::beman::execution::detail::make_sender(
        *this, ::beman::execution::detail::product_type{::std::forward<Scopes>(scopes)...}))) {
        return ::beman::execution::detail::make_sender(
            *this, ::beman::execution::detail::product_type{::std::forward<Scopes>(scopes)...});
    }

    /// The type of the exit sender owned by `nest_scopes`, even when `Scope` yields a reference.
    template <typename Scope, typename... Env>
    using owned_exit_t = ::std::remove_cvref_t<::beman::execution::exit_scope_sender_of_t<Scope, Env...>>;

    /// True if `Signature` is an error or stopped completion signature.
    template <typename Signature>
    using non_value = ::std::negation<::beman::execution::detail::is_set_value<Signature>>;

    /// The combined exit sender type and possible error or stopped signatures during entry for `Scopes` in `Env...`.
    template <typename Scopes, typename... Env>
    struct signatures;

    template <typename First, typename... Rest, typename... Env>
        requires ::beman::execution::enter_scope_sender_in<First, Env...> &&
                 (::beman::execution::enter_scope_sender_in<Rest, Env...> && ...) &&
                 ::beman::execution::exit_scope_sender_in<owned_exit_t<First, Env...>, Env...> &&
                 (::beman::execution::exit_scope_sender_in<owned_exit_t<Rest, Env...>, Env...> && ...)
    struct signatures<::beman::execution::detail::product_type<First, Rest...>, Env...> {
        using exit_t = nested_exit_sender<owned_exit_t<First, Env...>, owned_exit_t<Rest, Env...>...>;

        /// True if the supplied environment guarantees that all deferred connections are non-throwing.
        static consteval bool nothrow_setup() {
            // Using `requires { requires ...; }` here crashes Clang 22 in C++26 mode.
            if constexpr (sizeof...(Env) == 0)
                return false;
            else
                return (::beman::execution::detail::nothrow_connectable<Rest, Env...> && ...);
        }

        using setup_errors = ::std::conditional_t<
            nothrow_setup(),
            ::beman::execution::completion_signatures<>,
            ::beman::execution::completion_signatures<::beman::execution::set_error_t(::std::exception_ptr)>>;
        using non_value_sigs =
            meta::unique<meta::filter<non_value,
                                      meta::combine<::beman::execution::completion_signatures_of_t<First, Env...>,
                                                    ::beman::execution::completion_signatures_of_t<Rest, Env...>...,
                                                    setup_errors>>>;
    };

    /// The scope signatures for a `nest_scopes` sender in `Env...`.
    template <typename Sender, typename... Env>
    using traits = signatures<::std::remove_cvref_t<decltype(::std::declval<Sender>().template get<1>())>, Env...>;

    /// The completion signatures when all scope and storage requirements hold.
    template <typename Sender, typename... Env>
    using signatures_t = meta::combine<
        ::beman::execution::completion_signatures<::beman::execution::set_value_t(
            typename traits<Sender, Env...>::exit_t)>,
        typename completion_storage<typename traits<Sender, Env...>::non_value_sigs>::completion_signatures>;

    /// Returns the completion signatures of `Sender` in `Env...`, including errors from deferred connections and
    /// completion storage.
    template <typename Sender, typename... Env>
        requires(sizeof...(Env) != 0 || requires { typename signatures_t<Sender, Env...>; })
    static consteval auto get_completion_signatures() noexcept {
        // Deducing void makes get_completion_signatures reject this environment instead of falling back to the
        // environment-free query.
        if constexpr (requires { typename signatures_t<Sender, Env...>; })
            return signatures_t<Sender, Env...>{};
    }

    template <typename Scopes, typename Receiver, typename Indices>
    struct state;

    struct impls_for : ::beman::execution::detail::default_impls {
        struct get_state_impl {
            template <typename Sender>
            using data_t = ::std::remove_cvref_t<decltype(::std::declval<Sender>().template get<1>())>;

            template <typename Sender, typename Receiver>
            using state_t = state<data_t<Sender>, Receiver, ::std::make_index_sequence<data_t<Sender>::size()>>;

            template <typename Sender, typename Receiver>
            auto operator()(Sender&& sender, Receiver& receiver) const
                noexcept(noexcept(state_t<Sender, Receiver>(::std::forward<Sender>(sender).template get<1>(),
                                                            receiver))) {
                return state_t<Sender, Receiver>(::std::forward<Sender>(sender).template get<1>(), receiver);
            }
        };
        static constexpr auto get_state{get_state_impl{}};
        struct start_impl {
            void operator()(auto& s, auto&) const noexcept { s.start(); }
        };
        static constexpr auto start{start_impl{}};
    };
};

/// The operation state of a `nest_scopes` sender connected to `Receiver`.
template <typename... Scopes, typename Receiver, ::std::size_t... Is>
struct nest_scopes_t::state<product_type<Scopes...>, Receiver, ::std::index_sequence<Is...>> {
    using scopes_t = product_type<Scopes...>;
    using env_t    = ::beman::execution::env_of_t<Receiver>;
    using sigs     = signatures<scopes_t, env_t>;
    using exit_t   = typename sigs::exit_t;

    /// Receiver for entry into scope `I`.
    template <::std::size_t I>
    struct enter_receiver {
        using receiver_concept = ::beman::execution::receiver_tag;

        /// The enclosing `nest_scopes` operation state, which outlives this receiver.
        state& owner_;

        auto get_env() const noexcept -> env_t { return ::beman::execution::get_env(owner_.receiver_); }
        template <typename Exit>
        void set_value(Exit&& exit) && noexcept {
            owner_.template entered<I>(::std::forward<Exit>(exit));
        }
        template <typename Error>
        void set_error(Error&& error) && noexcept {
            owner_.rollback(::beman::execution::set_error_t{}, ::std::forward<Error>(error));
        }
        void set_stopped() && noexcept { owner_.rollback(::beman::execution::set_stopped_t{}); }
    };

    /// Forwards the error or stopped completion after all entered scopes have exited.
    struct rollback_receiver {
        using receiver_concept = ::beman::execution::receiver_tag;

        /// The `nest_scopes` operation state that holds the pending completion and outlives this receiver.
        state& owner_;

        auto get_env() const noexcept -> env_t { return ::beman::execution::get_env(owner_.receiver_); }
        void set_value() && noexcept {
            ::std::move(owner_.non_value_completion_).complete(::std::move(owner_.receiver_));
        }
    };

    /// The final receiver, owned by the enclosing `basic_state`.
    Receiver& receiver_;
    /// The enter scope senders in argument order, each held until it is connected.
    scopes_t scopes_;
    /// The combined exit sender for the scopes entered so far.
    exit_t acquired_{};
    /// The error or stopped completion to deliver after rollback.
    completion_storage<typename sigs::non_value_sigs> non_value_completion_;
    /// The operation state for the current scope entry or for rollback.
    ::std::variant<::beman::execution::connect_result_t<Scopes, enter_receiver<Is>>...,
                   ::beman::execution::connect_result_t<exit_t, rollback_receiver>>
        op_;

    template <typename Data>
    state(Data&& data, Receiver& r) noexcept(
        ::std::is_nothrow_constructible_v<scopes_t, Data> &&
        nothrow_callable<::beman::execution::connect_t, ::std::tuple_element_t<0, scopes_t>, enter_receiver<0>>)
        : receiver_(r),
          scopes_(::std::forward<Data>(data)),
          op_(::std::in_place_index<0>, elide([&] {
                  return ::beman::execution::connect(::std::move(scopes_).template get<0>(), enter_receiver<0>{*this});
              })) {}

    void start() noexcept { ::beman::execution::start(::std::get<0>(op_)); }

    /// Takes ownership of the sender `exit` yielded by scope `I`, then enters the next scope or delivers the combined
    /// exit sender if `I` is the last scope.
    template <::std::size_t I, typename Exit>
    void entered(Exit&& exit) noexcept {
        // The exit sender may refer to an object in the current entry operation.
        ::std::get<I>(acquired_.exits_).emplace(::std::forward<Exit>(exit));
        if constexpr (I + 1 == sizeof...(Scopes)) {
            ::beman::execution::set_value(::std::move(receiver_), ::std::move(acquired_));
        } else {
            auto connect_next = [&]() noexcept(nothrow_callable<::beman::execution::connect_t,
                                                                ::std::tuple_element_t<I + 1, scopes_t>,
                                                                enter_receiver<I + 1>>) {
                return ::beman::execution::connect(::std::move(scopes_).template get<I + 1>(),
                                                   enter_receiver<I + 1>{*this});
            };
            BEMAN_EXECUTION_TRY {
                auto& next = op_.template emplace<I + 1>(elide(::std::move(connect_next)));
                ::beman::execution::start(next);
            }
            BEMAN_EXECUTION_CATCH(...) {
                if constexpr (!noexcept(connect_next())) {
                    rollback(::beman::execution::set_error_t{}, ::std::current_exception());
                }
            }
        }
    }

    /// Exits all previously entered scopes in reverse order before reporting the error or stopped completion.
    template <typename Tag, typename... Args>
    void rollback(Tag tag, Args&&... args) noexcept {
        non_value_completion_.store(tag, ::std::forward<Args>(args)...);
        auto& next = op_.template emplace<sizeof...(Scopes)>(elide(
            [&]() noexcept { return ::beman::execution::connect(::std::move(acquired_), rollback_receiver{*this}); }));
        ::beman::execution::start(next);
    }
};
} // namespace beman::execution::detail

#include <beman/execution/detail/suppress_pop.hpp>

namespace beman::execution {
/*!
 * \brief `nest_scopes_t` is the type of `nest_scopes`.
 * \headerfile beman/execution.hpp <beman/execution.hpp>
 */
using nest_scopes_t = ::beman::execution::detail::nest_scopes_t;

/*!
 * \brief `nest_scopes` combines zero or more enter scope senders into a single enter scope sender.
 * \headerfile beman/execution.hpp <beman/execution.hpp>
 *
 * The returned sender enters the scopes one at a time in argument order. On success, it yields a sender that exits
 * them in reverse order.
 *
 * If entry fails or is stopped, `nest_scopes` exits the previously entered scopes in reverse order before forwarding
 * the error or stopped completion.
 *
 * With no arguments, `nest_scopes` returns a no-op scope. With one argument, it returns a decay-copy of the sender.
 */
inline constexpr ::beman::execution::nest_scopes_t nest_scopes{};
} // namespace beman::execution

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_NEST_SCOPES
