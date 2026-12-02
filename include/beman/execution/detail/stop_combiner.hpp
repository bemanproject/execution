// include/beman/execution/detail/stop_combiner.hpp              -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_STOP_COMBINER
#define INCLUDED_BEMAN_EXECUTION_DETAIL_STOP_COMBINER

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <atomic>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.stoppable_token;
import beman.execution.detail.stop_callback_for_t;
#else
#include <beman/execution/detail/stoppable_token.hpp>
#include <beman/execution/detail/stop_callback_for_t.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <typename Fn>
class stop_callback_once {
  public:
    stop_callback_once(Fn& fn, ::std::atomic<bool>& flag) noexcept : fn_(::std::addressof(fn)), flag_(&flag) {}

    auto operator()() const noexcept -> void {
        if (flag_->exchange(false, ::std::memory_order_relaxed)) {
            ::std::invoke(*fn_);
        }
    }

  private:
    Fn*                  fn_;
    ::std::atomic<bool>* flag_;
};

template <typename First, typename Second>
class stop_combiner {
    static_assert(::beman::execution::stoppable_token<First> && ::beman::execution::stoppable_token<Second>);

  public:
    template <typename Callback>
    class callback_type {
      private:
        using fn_once_t = ::beman::execution::detail::stop_callback_once<Callback>;

      public:
        template <typename Initializer>
        callback_type(const stop_combiner& combiner, Initializer&& init) noexcept(
            ::std::is_nothrow_constructible_v<Callback, Initializer> &&
            ::std::is_nothrow_constructible_v<::beman::execution::stop_callback_for_t<First, fn_once_t>,
                                              First,
                                              fn_once_t> &&
            ::std::is_nothrow_constructible_v<::beman::execution::stop_callback_for_t<Second, fn_once_t>,
                                              Second,
                                              fn_once_t>)
            : fn_(::std::forward<Initializer>(init)),
              first_cb_(combiner.first_, fn_once_t{fn_, flag_}),
              second_cb_(combiner.second_, fn_once_t{fn_, flag_}) {}

        callback_type(const callback_type&) = delete;

        ~callback_type() = default;

        auto operator=(const callback_type&) -> callback_type& = delete;

      private:
        Callback                                                   fn_;
        ::std::atomic<bool>                                        flag_{true};
        ::beman::execution::stop_callback_for_t<First, fn_once_t>  first_cb_;
        ::beman::execution::stop_callback_for_t<Second, fn_once_t> second_cb_;
    };

  public:
    stop_combiner(First first, Second second) noexcept(::std::is_nothrow_move_constructible_v<First> &&
                                                       ::std::is_nothrow_move_constructible_v<Second>)
        : first_(::std::move(first)), second_(::std::move(second)) {}

    [[nodiscard]] auto stop_possible() const noexcept -> bool {
        return first_.stop_possible() || second_.stop_possible();
    }

    [[nodiscard]] auto stop_requested() const noexcept -> bool {
        return first_.stop_requested() || second_.stop_requested();
    }

    friend auto operator==(const stop_combiner& lhs, const stop_combiner& rhs) -> bool = default;

  private:
    [[BEMAN_EXECUTION_NO_UNIQUE_ADDRESS]] First  first_;
    [[BEMAN_EXECUTION_NO_UNIQUE_ADDRESS]] Second second_;
};
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_STOP_COMBINER
