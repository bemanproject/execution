// include/beman/execution/detail/not_a_sender.hpp                    -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_INCLUDE_BEMAN_EXECUTION_DETAIL_NOT_A_SENDER
#define INCLUDED_INCLUDE_BEMAN_EXECUTION_DETAIL_NOT_A_SENDER

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <exception>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.completion_signatures;
import beman.execution.detail.sender;
#else
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/sender.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
struct not_a_sender {
    using sender_concept = ::beman::execution::sender_tag;

    struct not_a_sender_error : ::std::exception {};

    template <typename>
    static consteval auto get_completion_signatures() -> ::beman::execution::completion_signatures<> {
        BEMAN_EXECUTION_THROW(not_a_sender_error{});
        return {};
    }
};
static_assert(::beman::execution::sender<not_a_sender>);
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif
