// include/beman/execution/detail/is_decay_copyable_sigs.hpp         -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_IS_DECAY_COPYABLE_SIGS
#define INCLUDED_BEMAN_EXECUTION_DETAIL_IS_DECAY_COPYABLE_SIGS

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <type_traits>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.completion_signatures;
#else
#include <beman/execution/detail/completion_signatures.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <typename>
struct is_decay_copyable_sig;
template <typename Tag, typename... Args>
struct is_decay_copyable_sig<Tag(Args...)>
    : ::std::conjunction<::std::is_constructible<::std::decay_t<Args>, Args>...> {};

template <typename Sig>
inline constexpr bool is_decay_copyable_sig_v = ::beman::execution::detail::is_decay_copyable_sig<Sig>::value;

template <typename>
struct is_decay_copyable_sigs;
template <typename... Sigs>
struct is_decay_copyable_sigs<::beman::execution::completion_signatures<Sigs...>>
    : ::std::conjunction<::beman::execution::detail::is_decay_copyable_sig<Sigs>...> {};

template <typename Sigs>
inline constexpr bool is_decay_copyable_sigs_v = ::beman::execution::detail::is_decay_copyable_sigs<Sigs>::value;

template <typename>
struct is_nothrow_decay_copyable_sig;
template <typename Tag, typename... Args>
struct is_nothrow_decay_copyable_sig<Tag(Args...)>
    : ::std::conjunction<::std::is_nothrow_constructible<::std::decay_t<Args>, Args>...> {};

template <typename Sig>
inline constexpr bool is_nothrow_decay_copyable_sig_v =
    ::beman::execution::detail::is_nothrow_decay_copyable_sig<Sig>::value;

template <typename>
struct is_nothrow_decay_copyable_sigs;
template <typename... Sigs>
struct is_nothrow_decay_copyable_sigs<::beman::execution::completion_signatures<Sigs...>>
    : ::std::conjunction<::beman::execution::detail::is_nothrow_decay_copyable_sig<Sigs>...> {};

template <typename Sigs>
inline constexpr bool is_nothrow_decay_copyable_sigs_v =
    ::beman::execution::detail::is_nothrow_decay_copyable_sigs<Sigs>::value;
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_IS_DECAY_COPYABLE_SIGS
