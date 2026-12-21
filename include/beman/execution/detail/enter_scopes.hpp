// include/beman/execution/detail/enter_scopes.hpp                     -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_ENTER_SCOPES
#define INCLUDED_BEMAN_EXECUTION_DETAIL_ENTER_SCOPES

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
import beman.execution.detail.fwd_env;
import beman.execution.detail.is_decay_copyable_sigs;
import beman.execution.detail.just;
import beman.execution.detail.make_sender;
import beman.execution.detail.meta.combine;
import beman.execution.detail.meta.unique;
import beman.execution.detail.nothrow_callable;
import beman.execution.detail.product_type;
import beman.execution.detail.operation_state;
import beman.execution.detail.receiver;
import beman.execution.detail.sender;
import beman.execution.detail.set_error;
import beman.execution.detail.set_stopped;
import beman.execution.detail.set_value;
import beman.execution.detail.start;
import beman.execution.detail.then;
import beman.execution.detail.when_all;
#else
#include <beman/execution/detail/basic_sender.hpp>
#include <beman/execution/detail/completion_signatures_of_t.hpp>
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
#include <beman/execution/detail/fwd_env.hpp>
#include <beman/execution/detail/is_decay_copyable_sigs.hpp>
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/make_sender.hpp>
#include <beman/execution/detail/meta_combine.hpp>
#include <beman/execution/detail/meta_unique.hpp>
#include <beman/execution/detail/nothrow_callable.hpp>
#include <beman/execution/detail/product_type.hpp>
#include <beman/execution/detail/operation_state.hpp>
#include <beman/execution/detail/receiver.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/set_error.hpp>
#include <beman/execution/detail/set_stopped.hpp>
#include <beman/execution/detail/set_value.hpp>
#include <beman/execution/detail/start.hpp>
#include <beman/execution/detail/then.hpp>
#include <beman/execution/detail/when_all.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {

/// An exit sender that exits a successfully entered scope or completes immediately if the scope was never entered.
template <typename Exit>
struct optional_exit_sender {
    using sender_concept = ::beman::execution::sender_tag;

    /// The exit sender yielded by the scope, if entry succeeded.
    ::std::optional<Exit> exit_;

    template <typename, typename... Env>
        requires ::beman::execution::exit_scope_sender_in<Exit, Env...>
    static consteval auto get_completion_signatures() noexcept {
        return ::beman::execution::completion_signatures<::beman::execution::set_value_t()>{};
    }

    /// The operation state for exiting a single scope during rollback.
    template <typename Receiver>
    struct state {
        using operation_state_concept = ::beman::execution::operation_state_tag;

        /// The exit operation for an entered scope, or the receiver to complete immediately otherwise.
        ::std::variant<Receiver, ::beman::execution::connect_result_t<Exit, Receiver>> op_;

        // MSVC 19.52 rejects aggregate initialization from a temporary non-movable variant.
        template <::std::size_t I, typename T>
        state(::std::in_place_index_t<I> index, T&& value) noexcept : op_(index, ::std::forward<T>(value)) {}

        void start() & noexcept {
            if (op_.index() == 0)
                ::beman::execution::set_value(::std::move(::std::get<0>(op_)));
            else
                ::beman::execution::start(::std::get<1>(op_));
        }
    };

    /// Creates an exit operation that owns its receiver. If present, the exit sender must be non-throwing to connect
    /// in the receiver's environment.
    template <::beman::execution::receiver Receiver>
    auto connect(Receiver receiver) && noexcept -> state<Receiver> {
        if (!exit_)
            return {::std::in_place_index<0>, ::std::move(receiver)};
        return {::std::in_place_index<1>, elide([&]() noexcept {
                    return ::beman::execution::connect(::std::move(*exit_), ::std::move(receiver));
                })};
    }
};

/// The type of the `enter_scopes` algorithm.
struct enter_scopes_t {
    /// Creates a scope whose entry and exit both complete immediately.
    auto operator()() const noexcept { return ::beman::execution::just(::beman::execution::just()); }

    /// Returns a decay-copy of `scope`.
    template <::beman::execution::enter_scope_sender Scope>
    auto operator()(Scope&& scope) const noexcept(::std::is_nothrow_constructible_v<::std::decay_t<Scope>, Scope>) {
        return ::std::decay_t<Scope>(::std::forward<Scope>(scope));
    }

    /// Creates a sender that enters `scopes` concurrently and yields a sender that exits them concurrently.
    template <::beman::execution::enter_scope_sender... Scopes>
        requires(sizeof...(Scopes) > 1)
    auto operator()(Scopes&&... scopes) const noexcept(noexcept(::beman::execution::detail::make_sender(
        *this, ::beman::execution::detail::product_type{::std::forward<Scopes>(scopes)...}))) {
        return ::beman::execution::detail::make_sender(
            *this, ::beman::execution::detail::product_type{::std::forward<Scopes>(scopes)...});
    }

    /// The environment of each entry when the combined sender runs in `Env`. All entries share a stop token.
    template <typename Env>
    using entry_env = fwd_env_t<when_all_env<Env>>;

    /// The type of the exit sender owned by `enter_scopes`, even when `Scope` yields a reference.
    template <typename Scope, typename... Env>
    using owned_exit_t = ::std::remove_cvref_t<::beman::execution::exit_scope_sender_of_t<Scope, entry_env<Env>...>>;

    /// The error or stopped signatures contributed by an entry completion `Signature`. Values contribute none. Errors
    /// are reported by value, with `std::exception_ptr` also possible if copying the error can throw.
    template <typename Signature>
    struct non_value_signatures {
        using type = ::beman::execution::completion_signatures<>;
    };
    template <typename Error>
    struct non_value_signatures<::beman::execution::set_error_t(Error)> {
        using type = ::std::conditional_t<
            ::std::is_nothrow_constructible_v<::std::decay_t<Error>, Error>,
            ::beman::execution::completion_signatures<::beman::execution::set_error_t(::std::decay_t<Error>)>,
            ::beman::execution::completion_signatures<::beman::execution::set_error_t(::std::decay_t<Error>),
                                                      ::beman::execution::set_error_t(::std::exception_ptr)>>;
    };
    template <typename... Args>
    struct non_value_signatures<::beman::execution::set_stopped_t(Args...)> {
        using type = ::beman::execution::completion_signatures<::beman::execution::set_stopped_t()>;
    };

    /// The distinct error or stopped signatures contributed by the entry completion signatures.
    template <typename>
    struct collect;
    template <typename... Sigs>
    struct collect<::beman::execution::completion_signatures<Sigs...>> {
        using type = meta::unique<meta::combine<typename non_value_signatures<Sigs>::type...>>;
    };

    /// The combined exit sender type and possible error or stopped signatures during entry for `Scopes` in `Env...`.
    template <typename Scopes, typename... Env>
    struct signatures;

    template <typename... Scopes, typename... Env>
        requires(::beman::execution::enter_scope_sender_in<Scopes, entry_env<Env>...> && ...) &&
                // when_all decay-copies entry errors. Exit senders are already required to be nothrow decay-copyable.
                (is_decay_copyable_sigs_v<::beman::execution::completion_signatures_of_t<Scopes, entry_env<Env>...>> &&
                 ...) &&
                (::beman::execution::exit_scope_sender_in<owned_exit_t<Scopes, Env...>, when_all_env<Env>...> && ...)
    struct signatures<product_type<Scopes...>, Env...> {
        /// Exit senders in argument order. Only successfully entered scopes have an exit sender.
        using exits_t = ::std::tuple<::std::optional<owned_exit_t<Scopes, Env...>>...>;

        /// Takes ownership of the exit sender yielded by a successful entry, even if another entry has already failed.
        template <typename Exit>
        struct store_exit {
            /// The destination for this scope's exit sender. It must remain valid until entry completes.
            ::std::optional<Exit>& slot_;

            template <typename Value>
            void operator()(Value&& value) const noexcept {
                slot_.emplace(::std::forward<Value>(value));
            }
        };

        /// Creates a sender that enters the scopes in `data` concurrently and completes once all entries have
        /// completed. `exits` must initially be empty for every scope and outlive the entry operation. On completion,
        /// it owns the exit sender for each successful entry.
        template <typename Data, ::std::size_t... Is>
        static auto enter(Data&& data, exits_t& exits, ::std::index_sequence<Is...>) noexcept(
            (::std::is_nothrow_constructible_v<Scopes, decltype(::std::forward<Data>(data).template get<Is>())> &&
             ...) &&
            (::std::is_nothrow_move_constructible_v<Scopes> && ...)) {
            return ::beman::execution::when_all(::beman::execution::then(::std::forward<Data>(data).template get<Is>(),
                                                                         store_exit{::std::get<Is>(exits)})...);
        }

        /// Creates a sender that takes ownership of all exit senders and exits the scopes concurrently. Requires every
        /// scope to have entered successfully.
        template <::std::size_t... Is>
        static auto exit(exits_t& exits, ::std::index_sequence<Is...>) noexcept {
            return ::beman::execution::when_all(::std::move(*::std::get<sizeof...(Is) - 1 - Is>(exits))...);
        }

        /// Creates a sender that exits only the successfully entered scopes, concurrently. It takes ownership of their
        /// exit senders and completes once all of them have exited.
        template <::std::size_t... Is>
        static auto rollback(exits_t& exits, ::std::index_sequence<Is...>) noexcept {
            return ::beman::execution::when_all(
                optional_exit_sender{::std::move(::std::get<sizeof...(Is) - 1 - Is>(exits))}...);
        }
        using exit_t         = decltype(exit(::std::declval<exits_t&>(), ::std::index_sequence_for<Scopes...>{}));
        using non_value_sigs = typename collect<
            meta::combine<::beman::execution::completion_signatures_of_t<Scopes, entry_env<Env>...>...>>::type;
    };

    /// The scope signatures for an `enter_scopes` sender in `Env...`.
    template <typename Sender, typename... Env>
    using traits = signatures<::std::remove_cvref_t<decltype(::std::declval<Sender>().template get<1>())>, Env...>;

    /// The completion signatures when all scope and storage requirements hold.
    template <typename Sender, typename... Env>
    using signatures_t = meta::combine<
        ::beman::execution::completion_signatures<::beman::execution::set_value_t(
            typename traits<Sender, Env...>::exit_t)>,
        typename completion_storage<typename traits<Sender, Env...>::non_value_sigs>::completion_signatures>;

    /// Returns the completion signatures of `Sender` in `Env...`, including possible errors.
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

/// The operation state of an `enter_scopes` sender connected to `Receiver`.
template <typename... Scopes, typename Receiver, ::std::size_t... Is>
struct enter_scopes_t::state<product_type<Scopes...>, Receiver, ::std::index_sequence<Is...>> {
    using indices = ::std::index_sequence<Is...>;
    using env_t   = ::beman::execution::env_of_t<Receiver>;
    using sigs    = signatures<product_type<Scopes...>, env_t>;

    /// Delivers the combined exit sender if all entries succeeded, or initiates rollback once all entries have
    /// completed.
    struct enter_receiver {
        using receiver_concept = ::beman::execution::receiver_tag;

        /// The enclosing `enter_scopes` operation state, which outlives this receiver.
        state& owner_;

        auto get_env() const noexcept -> env_t { return ::beman::execution::get_env(owner_.receiver_); }
        void set_value() && noexcept {
            ::beman::execution::set_value(::std::move(owner_.receiver_), sigs::exit(owner_.exits_, indices{}));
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

        /// The `enter_scopes` operation state that holds the pending completion and outlives this receiver.
        state& owner_;

        auto get_env() const noexcept -> env_t { return ::beman::execution::get_env(owner_.receiver_); }
        void set_value() && noexcept {
            ::std::move(owner_.non_value_completion_).complete(::std::move(owner_.receiver_));
        }
    };

    /// The final receiver, owned by the enclosing `basic_state`.
    Receiver& receiver_;
    /// The exit senders acquired so far, in argument order.
    typename sigs::exits_t exits_{};
    /// The error or stopped completion to deliver after rollback.
    completion_storage<typename sigs::non_value_sigs> non_value_completion_;

    /// The sender type for concurrent entry into all scopes.
    using enter_t = decltype(sigs::enter(
        ::std::declval<product_type<Scopes...>>(), ::std::declval<typename sigs::exits_t&>(), indices{}));
    /// The sender type for concurrent exit from the successfully entered scopes.
    using rollback_t = decltype(sigs::rollback(::std::declval<typename sigs::exits_t&>(), indices{}));

    /// The operation state for concurrent entry or for rollback.
    ::std::variant<::beman::execution::connect_result_t<enter_t, enter_receiver>,
                   ::beman::execution::connect_result_t<rollback_t, rollback_receiver>>
        op_;

    /// Connects all entries before any can start. If a connection throws, the exception propagates to the caller.
    template <typename Data>
    state(Data&& data, Receiver& r) noexcept(noexcept(sigs::enter(::std::forward<Data>(data), exits_, indices{})) &&
                                             nothrow_callable<::beman::execution::connect_t, enter_t, enter_receiver>)
        : receiver_(r), op_(::std::in_place_index<0>, elide([&] {
                                return ::beman::execution::connect(
                                    sigs::enter(::std::forward<Data>(data), exits_, indices{}), enter_receiver{*this});
                            })) {}

    void start() noexcept { ::beman::execution::start(::std::get<0>(op_)); }

    /// Exits all successfully entered scopes concurrently before reporting the error or stopped completion.
    template <typename Tag, typename... Args>
    void rollback(Tag tag, Args&&... args) noexcept {
        non_value_completion_.store(tag, ::std::forward<Args>(args)...);
        auto& next = op_.template emplace<1>(elide([&]() noexcept {
            return ::beman::execution::connect(sigs::rollback(exits_, indices{}), rollback_receiver{*this});
        }));
        ::beman::execution::start(next);
    }
};
} // namespace beman::execution::detail

#include <beman/execution/detail/suppress_pop.hpp>

namespace beman::execution {
/*!
 * \brief `enter_scopes_t` is the type of `enter_scopes`.
 * \headerfile beman/execution.hpp <beman/execution.hpp>
 */
using enter_scopes_t = ::beman::execution::detail::enter_scopes_t;

/*!
 * \brief `enter_scopes` combines zero or more enter scope senders into a single enter scope sender.
 * \headerfile beman/execution.hpp <beman/execution.hpp>
 *
 * The returned sender enters the scopes concurrently. On success, it yields a sender that exits
 * them concurrently.
 *
 * If an entry fails or is stopped, `enter_scopes` requests stop for the remaining entries and waits for all entries to
 * complete. It then exits all successfully entered scopes concurrently, including those that entered after the stop
 * request. It reports the error or stopped completion only after all exits have completed.
 *
 * With no arguments, `enter_scopes` returns a no-op scope. With one argument, it returns a decay-copy of the sender.
 */
inline constexpr ::beman::execution::enter_scopes_t enter_scopes{};
} // namespace beman::execution

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_ENTER_SCOPES
