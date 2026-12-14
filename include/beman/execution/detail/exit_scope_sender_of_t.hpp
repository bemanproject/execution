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
import beman.execution.detail.exit_scope_sender;
import beman.execution.detail.gather_signatures;
import beman.execution.detail.set_value;
#else
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/enter_scope_sender.hpp>
#include <beman/execution/detail/exit_scope_sender.hpp>
#include <beman/execution/detail/gather_signatures.hpp>
#include <beman/execution/detail/set_value.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
/// Extracts the type of the single value produced by an enter scope sender `Sender`, preserving cv/ref qualifications.
///
/// The completion signatures of `Sender` in `Env...` must contain exactly one value completion signature, and that
/// signature must have exactly one argument. This alias does not check whether the extracted type models
/// `exit_scope_sender`.
template <typename Sender, typename... Env>
using extracted_exit_sender_t =
    ::beman::execution::detail::gather_signatures<::beman::execution::set_value_t,
                                                  ::beman::execution::completion_signatures_of_t<Sender, Env...>,
                                                  ::std::type_identity_t,
                                                  ::std::type_identity_t>;
} // namespace beman::execution::detail

namespace beman::execution {
/*!
 * \brief The type of the exit sender produced by `Sender`.
 * \headerfile beman/execution.hpp <beman/execution.hpp>
 *
 * \details
 * Omitting the environment requires non-dependent completion signatures.
 * The sole value completion must be unary and its argument type must model `exit_scope_sender`.
 * The algorithm that runs the exit sender checks it in the exit environment.
 */
template <::beman::execution::enter_scope_sender Sender, typename... Env>
    requires ::beman::execution::exit_scope_sender<::beman::execution::detail::extracted_exit_sender_t<Sender, Env...>>
using exit_scope_sender_of_t = ::beman::execution::detail::extracted_exit_sender_t<Sender, Env...>;
} // namespace beman::execution

// ----------------------------------------------------------------------------

#endif
