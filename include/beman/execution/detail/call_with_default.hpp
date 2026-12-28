// include/beman/execution/detail/call_with_default.hpp               -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_CALL_WITH_DEFAULT
#define INCLUDED_BEMAN_EXECUTION_DETAIL_CALL_WITH_DEFAULT

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <utility>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <typename Fn, typename Default, typename... Args>
consteval auto call_with_default_noexcept() -> bool {
    if constexpr (requires(Fn&& fn, Args&&... args) { ::std::forward<Fn>(fn)(::std::forward<Args>(args)...); }) {
        return noexcept(::std::declval<Fn>()(::std::declval<Args>()...));
    }
    else {
        return noexcept(static_cast<Default>(::std::declval<Default>()));
    }
}

template <typename Fn, typename Default, typename... Args>
constexpr auto call_with_default(Fn&& fn, Default&& value, Args&&... args) noexcept(
    ::beman::execution::detail::call_with_default_noexcept<Fn, Default, Args...>()) -> decltype(auto) {
    if constexpr (requires { ::std::forward<Fn>(fn)(::std::forward<Args>(args)...); })
        return ::std::forward<Fn>(fn)(::std::forward<Args>(args)...);
    else
        return static_cast<Default>(::std::forward<Default>(value));
}
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif
