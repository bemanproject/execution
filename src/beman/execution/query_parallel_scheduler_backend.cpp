// src/beman/execution/query_parallel_scheduler_backend.cpp         -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <beman/execution/detail/query_parallel_scheduler_backend.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <memory>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.thread_pool_backend;
#else
#include <beman/execution/detail/thread_pool_backend.hpp>
#endif

// ----------------------------------------------------------------------------

#if BEMAN_EXECUTION_WITH_DEFAULT_PARALLEL_SCHEDULER_BACKEND
auto ::beman::execution::parallel_scheduler_replacement::query_parallel_scheduler_backend()
    -> ::std::shared_ptr<::beman::execution::parallel_scheduler_replacement::parallel_scheduler_backend> {
    static auto backend = ::std::make_shared<::beman::execution::detail::thread_pool_backend>();
    return backend;
}
#endif // BEMAN_EXECUTION_WITH_DEFAULT_PARALLEL_SCHEDULER_BACKEND
