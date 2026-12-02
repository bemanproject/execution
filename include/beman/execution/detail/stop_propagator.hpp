// include/beman/execution/detail/stop_propagator.hpp                -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_STOP_PROPAGATOR
#define INCLUDED_BEMAN_EXECUTION_DETAIL_STOP_PROPAGATOR

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <functional>
#include <type_traits>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.inplace_stop_source;
import beman.execution.detail.stoppable_source;
import beman.execution.detail.stoppable_token;
import beman.execution.detail.stop_callback_for_t;
import beman.execution.detail.unstoppable_token;
#else
#include <beman/execution/detail/inplace_stop_source.hpp>
#include <beman/execution/detail/stoppable_source.hpp>
#include <beman/execution/detail/stoppable_token.hpp>
#include <beman/execution/detail/stop_callback_for_t.hpp>
#include <beman/execution/detail/unstoppable_token.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <typename StopToken, typename StopSource = ::beman::execution::inplace_stop_source>
class stop_propagator {
    static_assert(::beman::execution::stoppable_token<StopToken> &&
                  ::beman::execution::detail::stoppable_source<StopSource>);

  private:
    auto propagate() noexcept(noexcept(::std::declval<StopSource&>().request_stop())) -> void {
        stop_source_.request_stop();
    }

    using propagate_fn = decltype(::std::bind_front(&stop_propagator::propagate, ::std::declval<stop_propagator*>()));
    using stop_callback_t = ::beman::execution::stop_callback_for_t<StopToken, propagate_fn>;

  public:
    template <typename... Args>
        requires ::std::constructible_from<StopSource, Args...>
    explicit stop_propagator(StopToken stop_token, Args&&... args) noexcept(
        ::std::is_nothrow_constructible_v<StopSource, Args...> &&
        ::std::is_nothrow_constructible_v<stop_callback_t, StopToken, propagate_fn>)
        : stop_source_(::std::forward<Args>(args)...),
          stop_callback_(::std::move(stop_token), ::std::bind_front(&stop_propagator::propagate, this)) {}

    auto get_token() const noexcept { return stop_source_.get_token(); }

  private:
    StopSource                                            stop_source_;
    [[BEMAN_EXECUTION_NO_UNIQUE_ADDRESS]] stop_callback_t stop_callback_;
};

template <typename StopToken, typename StopSource>
    requires ::std::same_as<::std::decay_t<decltype(::std::declval<StopSource>().get_token())>, StopToken>
class stop_propagator<StopToken, StopSource> {
    static_assert(::beman::execution::stoppable_token<StopToken> &&
                  ::beman::execution::detail::stoppable_source<StopSource>);

  public:
    explicit stop_propagator(StopToken stop_token) noexcept(::std::is_nothrow_move_constructible_v<StopToken>)
        : stop_token_(::std::move(stop_token)) {}

    auto get_token() const noexcept -> StopToken { return stop_token_; }

  private:
    [[BEMAN_EXECUTION_NO_UNIQUE_ADDRESS]] StopToken stop_token_;
};
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_STOP_PROPAGATOR
