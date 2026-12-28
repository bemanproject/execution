// include/beman/execution/detail/not_a_scheduler.hpp                 -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_NOT_A_SCHEDULER
#define INCLUDED_BEMAN_EXECUTION_DETAIL_NOT_A_SCHEDULER

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <exception>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.get_forward_progress_guarantee;
import beman.execution.detail.not_a_sender;
import beman.execution.detail.scheduler;
import beman.execution.detail.scheduler_tag;
#else
#include <beman/execution/detail/get_forward_progress_guarantee.hpp>
#include <beman/execution/detail/not_a_sender.hpp>
#include <beman/execution/detail/scheduler.hpp>
#include <beman/execution/detail/scheduler_tag.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
struct not_a_scheduler {
    using scheduler_concept = ::beman::execution::scheduler_tag;

    constexpr bool operator==(const not_a_scheduler&) const noexcept = default;
    auto           schedule() const noexcept -> ::beman::execution::detail::not_a_sender { return {}; }
    auto           query(const ::beman::execution::get_forward_progress_guarantee_t&) const noexcept
        -> ::beman::execution::forward_progress_guarantee {
        return ::beman::execution::forward_progress_guarantee::concurrent;
    }
};
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif
