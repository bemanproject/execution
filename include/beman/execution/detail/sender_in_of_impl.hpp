// include/beman/execution/detail/sender_in_of_impl.hpp               -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_SENDER_IN_OF_IMPL
#define INCLUDED_BEMAN_EXECUTION_DETAIL_SENDER_IN_OF_IMPL

#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <type_traits>
#endif
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.completion_signatures_of_t;
import beman.execution.detail.gather_signatures;
import beman.execution.detail.matching_sig;
import beman.execution.detail.sender_in;
import beman.execution.detail.set_value;
import beman.execution.detail.value_signature;

#else
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/gather_signatures.hpp>
#include <beman/execution/detail/matching_sig.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/set_value.hpp>
#include <beman/execution/detail/value_signature.hpp>

#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <typename Sender, typename Completion, typename... Env>
concept sender_in_of_impl =
    ::beman::execution::sender_in<Sender, Env...> &&
    ::beman::execution::detail::matching_sig<
        Completion,
        ::beman::execution::detail::gather_signatures<::beman::execution::set_value_t,
                                                      ::beman::execution::completion_signatures_of_t<Sender, Env...>,
                                                      ::beman::execution::detail::value_signature_t,
                                                      ::std::type_identity_t>>;
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif
