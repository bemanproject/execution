// src/beman/execution/default_parallel_scheduler_backend.cpp         -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <memory>
#endif
#include <beman/execution/detail/default_parallel_scheduler_backend.hpp>

// ----------------------------------------------------------------------------

#if BEMAN_EXECUTION_WITH_DEFAULT_PARALLEL_SCHEDULER_BACKEND
auto ::beman::execution::parallel_scheduler_replacement::query_parallel_scheduler_backend()
    -> ::std::shared_ptr<::beman::execution::parallel_scheduler_replacement::parallel_scheduler_backend> {
    static auto backend = ::std::make_shared<::beman::execution::detail::thread_pool_backend>();
    return backend;
}
#endif // BEMAN_EXECUTION_WITH_DEFAULT_PARALLEL_SCHEDULER_BACKEND
