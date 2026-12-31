// include/beman/execution/detail/query_parallel_scheduler_backend.hpp            -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_QUERY_PARALLEL_SCHEDULER_BACKEND
#define INCLUDED_BEMAN_EXECUTION_DETAIL_QUERY_PARALLEL_SCHEDULER_BACKEND

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <memory>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.parallel_scheduler_replacement;
#else
#include <beman/execution/detail/parallel_scheduler_replacement.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::parallel_scheduler_replacement {
auto query_parallel_scheduler_backend() -> ::std::shared_ptr<parallel_scheduler_backend>;
} // namespace beman::execution::parallel_scheduler_replacement

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_DEFAULT_PARALLEL_SCHEDULER_BACKEND
