// include/beman/execution/detail/rcvr_proxy_base.hpp             -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_RCVR_PROXY_BASE
#define INCLUDED_BEMAN_EXECUTION_DETAIL_RCVR_PROXY_BASE

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <optional>
#include <type_traits>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.env_of_t;
import beman.execution.detail.get_env;
import beman.execution.detail.get_stop_token;
import beman.execution.detail.inplace_stop_source;
import beman.execution.detail.parallel_scheduler_replacement;
import beman.execution.detail.stop_propagator;
import beman.execution.detail.stop_token_of_t;
import beman.execution.detail.set_stopped;
import beman.execution.detail.unreachable;
import beman.execution.detail.unstoppable_token;
#else
#include <beman/execution/detail/env_of_t.hpp>
#include <beman/execution/detail/get_env.hpp>
#include <beman/execution/detail/get_stop_token.hpp>
#include <beman/execution/detail/inplace_stop_source.hpp>
#include <beman/execution/detail/parallel_scheduler_replacement.hpp>
#include <beman/execution/detail/stop_propagator.hpp>
#include <beman/execution/detail/stop_token_of_t.hpp>
#include <beman/execution/detail/set_stopped.hpp>
#include <beman/execution/detail/unreachable.hpp>
#include <beman/execution/detail/unstoppable_token.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <bool Bulk>
using select_rcvr_proxy_base =
    ::std::conditional_t<Bulk,
                         ::beman::execution::parallel_scheduler_replacement::bulk_item_receiver_proxy,
                         ::beman::execution::parallel_scheduler_replacement::receiver_proxy>;

template <typename Rcvr, bool Bulk>
struct rcvr_proxy_base : select_rcvr_proxy_base<Bulk> {
    using stop_token_t = ::beman::execution::stop_token_of_t<::beman::execution::env_of_t<Rcvr>>;

    explicit rcvr_proxy_base(Rcvr rcvr) noexcept
        : sp_(::beman::execution::get_stop_token(::beman::execution::get_env(rcvr))), rcvr_(::std::move(rcvr)) {}

    auto set_stopped() noexcept -> void final { ::beman::execution::set_stopped(::std::move(this->rcvr_)); }

  private:
    auto query_stop_token() const noexcept -> ::std::optional<::beman::execution::inplace_stop_token> final {
        return sp_.get_token();
    }

  protected:
    ::beman::execution::detail::stop_propagator<stop_token_t> sp_;
    Rcvr                                                      rcvr_;
};

template <typename Rcvr, bool Bulk>
    requires ::beman::execution::unstoppable_token<
        ::beman::execution::stop_token_of_t<::beman::execution::env_of_t<Rcvr>>>
struct rcvr_proxy_base<Rcvr, Bulk> : select_rcvr_proxy_base<Bulk> {
    using stop_token_t = ::beman::execution::stop_token_of_t<::beman::execution::env_of_t<Rcvr>>;

    explicit rcvr_proxy_base(Rcvr rcvr) noexcept : rcvr_(::std::move(rcvr)) {}

    auto set_stopped() noexcept -> void final { ::beman::execution::detail::unreachable(); }

  private:
    auto query_stop_token() const noexcept -> ::std::optional<::beman::execution::inplace_stop_token> final {
        return ::std::nullopt;
    }

  protected:
    Rcvr rcvr_;
};
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_RCVR_PROXY_BASE
