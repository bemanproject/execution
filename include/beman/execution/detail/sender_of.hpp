// include/beman/execution/detail/sender_of.hpp                       -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_SENDER_OF
#define INCLUDED_BEMAN_EXECUTION_DETAIL_SENDER_OF

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.sender_in_of_impl;
import beman.execution.detail.set_value;
#else
#include <beman/execution/detail/sender_in_of_impl.hpp>
#include <beman/execution/detail/set_value.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <typename Sender, typename... Values>
concept sender_of = sender_in_of_impl<Sender, ::beman::execution::set_value_t(Values...)>;
}

// ----------------------------------------------------------------------------

#endif
