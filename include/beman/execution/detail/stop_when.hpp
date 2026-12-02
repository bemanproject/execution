// include/beman/execution/detail/stop_when.hpp                       -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_STOP_WHEN
#define INCLUDED_BEMAN_EXECUTION_DETAIL_STOP_WHEN

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <optional>
#include <type_traits>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.connect;
import beman.execution.detail.fwd_env;
import beman.execution.detail.get_completion_signatures;
import beman.execution.detail.get_env;
import beman.execution.detail.get_stop_token;
import beman.execution.detail.join_env;
import beman.execution.detail.operation_state;
import beman.execution.detail.prop;
import beman.execution.detail.receiver;
import beman.execution.detail.sender;
import beman.execution.detail.sender_in;
import beman.execution.detail.set_error;
import beman.execution.detail.set_stopped;
import beman.execution.detail.set_value;
import beman.execution.detail.start;
import beman.execution.detail.stop_combiner;
import beman.execution.detail.stoppable_token;
import beman.execution.detail.unstoppable_token;
#else
#include <beman/execution/detail/connect.hpp>
#include <beman/execution/detail/fwd_env.hpp>
#include <beman/execution/detail/get_completion_signatures.hpp>
#include <beman/execution/detail/get_env.hpp>
#include <beman/execution/detail/get_stop_token.hpp>
#include <beman/execution/detail/join_env.hpp>
#include <beman/execution/detail/operation_state.hpp>
#include <beman/execution/detail/prop.hpp>
#include <beman/execution/detail/receiver.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/set_error.hpp>
#include <beman/execution/detail/set_stopped.hpp>
#include <beman/execution/detail/set_value.hpp>
#include <beman/execution/detail/start.hpp>
#include <beman/execution/detail/stop_combiner.hpp>
#include <beman/execution/detail/stoppable_token.hpp>
#include <beman/execution/detail/unstoppable_token.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
inline constexpr struct stop_when_t {
    template <::beman::execution::sender Sndr, ::beman::execution::stoppable_token Tok>
    struct sender;

    template <::beman::execution::sender Sndr, ::beman::execution::stoppable_token Tok>
    auto operator()(Sndr&& sndr, Tok&& tok) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Sndr>, Sndr> &&
                 ::std::is_nothrow_constructible_v<::std::remove_cvref_t<Tok>, Tok>);
} stop_when{};
} // namespace beman::execution::detail

template <::beman::execution::sender Sndr, ::beman::execution::stoppable_token Tok>
struct beman::execution::detail::stop_when_t::sender {
    using sender_concept = ::beman::execution::sender_tag;

    stop_when_t               stop_when{};
    std::remove_cvref_t<Tok>  tok;
    std::remove_cvref_t<Sndr> sndr;

    template <::beman::execution::receiver Rcvr>
    struct state {
        using operation_state_concept = ::beman::execution::operation_state_tag;
        using rcvr_t                  = ::std::remove_cvref_t<Rcvr>;
        using token1_t                = ::std::remove_cvref_t<Tok>;
        using token2_t =
            decltype(::beman::execution::get_stop_token(::beman::execution::get_env(::std::declval<rcvr_t>())));

        struct data_t {
            token1_t tok;
            rcvr_t   rcvr;
        };

        struct receiver {
            using receiver_concept = ::beman::execution::receiver_tag;

            auto get_env() const noexcept {
                auto                                      rcvr_env = ::beman::execution::get_env(data->rcvr);
                ::beman::execution::detail::stop_combiner token{data->tok,
                                                                ::beman::execution::get_stop_token(rcvr_env)};
                return ::beman::execution::detail::join_env(
                    ::beman::execution::prop{::beman::execution::get_stop_token, ::std::move(token)},
                    ::std::move(rcvr_env));
            }
            template <typename... A>
            auto set_value(A&&... a) const noexcept -> void {
                ::beman::execution::set_value(::std::move(this->data->rcvr), ::std::forward<A>(a)...);
            }
            template <typename E>
            auto set_error(E&& e) const noexcept -> void {
                ::beman::execution::set_error(::std::move(this->data->rcvr), ::std::forward<E>(e));
            }
            auto set_stopped() const noexcept -> void {
                ::beman::execution::set_stopped(::std::move(this->data->rcvr));
            }

            data_t* data;
        };

        using inner_state_t =
            decltype(::beman::execution::connect(::std::declval<Sndr>(), ::std::declval<receiver>()));

        template <::beman::execution::sender S, ::beman::execution::stoppable_token T, ::beman::execution::receiver R>
        state(S&& s, T&& t, R&& r)
            : data(::std::forward<T>(t), ::std::forward<R>(r)),
              inner_state(::beman::execution::connect(::std::forward<S>(s), receiver{&data})) {}

        state(const state&) = delete;

        ~state() = default;

        auto operator=(const state&) -> state& = delete;

        auto start() & noexcept { ::beman::execution::start(this->inner_state); }

        data_t        data;
        inner_state_t inner_state;
    };

    template <typename, typename... E>
        requires ::beman::execution::sender_in<::std::remove_cvref_t<Sndr>, E...>
    static consteval auto get_completion_signatures() {
        return ::beman::execution::get_completion_signatures<::std::remove_cvref_t<Sndr>, E...>();
    }

    auto get_env() const noexcept {
        return ::beman::execution::detail::fwd_env(::beman::execution::get_env(this->sndr));
    }

    template <::beman::execution::receiver Rcvr>
    auto connect(Rcvr&& rcvr) && -> state<Rcvr> {
        return state<Rcvr>{std::move(this->sndr), ::std::move(this->tok), ::std::forward<Rcvr>(rcvr)};
    }
};

template <::beman::execution::sender Sndr, ::beman::execution::stoppable_token Tok>
inline auto beman::execution::detail::stop_when_t::operator()(Sndr&& sndr, Tok&& tok) const
    noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Sndr>, Sndr> &&
             ::std::is_nothrow_constructible_v<::std::remove_cvref_t<Tok>, Tok>) {
    if constexpr (::beman::execution::unstoppable_token<Tok>) {
        return ::std::forward<Sndr>(sndr);
    } else {
        return sender<Sndr, Tok>{*this, ::std::forward<Tok>(tok), ::std::forward<Sndr>(sndr)};
    }
}

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_STOP_WHEN
