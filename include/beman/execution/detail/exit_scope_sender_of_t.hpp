// include/beman/execution/detail/exit_scope_sender_of_t.hpp                        -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_EXIT_SCOPE_SENDER_OF_T
#define INCLUDED_BEMAN_EXECUTION_DETAIL_EXIT_SCOPE_SENDER_OF_T

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <type_traits>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.completion_signatures_of_t;
import beman.execution.detail.enter_scope_sender;
import beman.execution.detail.exit_scope_sender_in;
import beman.execution.detail.gather_signatures;
import beman.execution.detail.set_value;
#else
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/enter_scope_sender.hpp>
#include <beman/execution/detail/exit_scope_sender_in.hpp>
#include <beman/execution/detail/gather_signatures.hpp>
#include <beman/execution/detail/set_value.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
/// Extracts the decayed type of the single value produced by an enter scope sender `Sender`.
///
/// This doesn't perform any validation on the extracted type; it simply decays the single value type.
template <typename Sender, typename... Env>
using extracted_exit_sender_t =
    ::beman::execution::detail::gather_signatures<::beman::execution::set_value_t,
                                                  ::beman::execution::completion_signatures_of_t<Sender, Env...>,
                                                  ::std::decay_t,
                                                  ::std::type_identity_t>;
} // namespace beman::execution::detail

namespace beman::execution {
/*!
 * \brief The decayed type of the exit sender produced by `Sender`.
 * \headerfile beman/execution.hpp <beman/execution.hpp>
 *
 * \details
 * Omitting the environment requires non-dependent completion signatures.
 * The alias requires exactly one unary value completion and its decayed argument type must model
 * `exit_scope_sender_in<Env...>`.
 */
template <::beman::execution::enter_scope_sender Sender, typename... Env>
    requires ::beman::execution::
                 exit_scope_sender_in<::beman::execution::detail::extracted_exit_sender_t<Sender, Env...>, Env...>
using exit_scope_sender_of_t = ::beman::execution::detail::extracted_exit_sender_t<Sender, Env...>;
} // namespace beman::execution

// ----------------------------------------------------------------------------

#endif
