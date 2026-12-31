// include/beman/execution/detail/is_dependent_sender_helper.hpp      -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_IS_DEPENDENT_SENDER_HELPER
#define INCLUDED_BEMAN_EXECUTION_DETAIL_IS_DEPENDENT_SENDER_HELPER

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.dependent_sender_error;
import beman.execution.detail.get_completion_signatures;
#else
#include <beman/execution/detail/dependent_sender_error.hpp>
#include <beman/execution/detail/get_completion_signatures.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <typename Sndr>
consteval bool is_dependent_sender_helper() BEMAN_EXECUTION_FUNCTION_TRY {
    ::beman::execution::get_completion_signatures<Sndr>();
    return false;
}
BEMAN_EXECUTION_FUNCTION_CATCH((::beman::execution::dependent_sender_error&) { return true; })
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif
