// include/beman/execution/detail/first_of.hpp                        -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_FIRST_OF
#define INCLUDED_BEMAN_EXECUTION_DETAIL_FIRST_OF

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <typename T, typename...>
struct first_of {
    using type = T;
};
template <typename... T>
using first_of_t = typename ::beman::execution::detail::first_of<T...>::type;
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif
