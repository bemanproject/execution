// include/beman/execution/detail/overload_set.hpp                    -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_OVERLOAD_SET
#define INCLUDED_BEMAN_EXECUTION_DETAIL_OVERLOAD_SET

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <typename... Fun>
struct overload_set : Fun... {
    using Fun::operator()...;
};
template <typename... Fun>
overload_set(Fun... fun) -> overload_set<Fun...>;
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif
