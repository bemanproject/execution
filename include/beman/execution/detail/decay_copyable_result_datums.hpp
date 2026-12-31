// include/beman/execution/detail/decay_copyable_result_datums.hpp    -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_DECAY_COPYABLE_RESULT_DATUMS
#define INCLUDED_BEMAN_EXECUTION_DETAIL_DECAY_COPYABLE_RESULT_DATUMS

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <exception>
#include <type_traits>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
constexpr auto decay_copyable_result_datums(auto cs) -> void {
    struct copyable_error : std::exception {};
    cs.for_each([]<typename Tag, typename... Args>(Tag (*)(Args...)) {
        if constexpr (!(std::is_constructible_v<std::decay_t<Args>, Args> && ...)) {
            BEMAN_EXECUTION_THROW(copyable_error{});
        }
    });
}
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif
