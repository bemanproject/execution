// src/beman/execution/default_parallel_scheduler_backend.cpp         -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <beman/execution/detail/default_parallel_scheduler_backend.hpp>
#include <iostream>

// ----------------------------------------------------------------------------

#if BEMAN_EXECUTION_WITH_DEFAULT_PARALLEL_SCHEDULER_BACKEND
auto ::beman::execution::parallel_scheduler_replacement::query_parallel_scheduler_backend()
    -> ::std::shared_ptr<::beman::execution::parallel_scheduler_replacement::parallel_scheduler_backend> {
    std::cout << "default query_parallel_scheduler_backend\n";
    static auto backend = ::std::make_shared<::beman::execution::detail::thread_pool_backend>();
    return backend;
}
#endif // BEMAN_EXECUTION_WITH_DEFAULT_PARALLEL_SCHEDULER_BACKEND
