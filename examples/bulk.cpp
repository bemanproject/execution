// examples/bulk.cpp                                                  -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <iostream>
#include <string_view>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
#else
#include <beman/execution.hpp>
#endif

using namespace std::string_view_literals;
namespace ex = beman::execution;

// ----------------------------------------------------------------------------

namespace {
    struct backend: ex::parallel_scheduler_replacement::parallel_scheduler_backend {
        using receiver_proxy = ex::parallel_scheduler_replacement::receiver_proxy;
        using bulk_item_receiver_proxy = ex::parallel_scheduler_replacement::bulk_item_receiver_proxy;

        ~backend() override = default;

        auto schedule(receiver_proxy& rcvr, ::std::span<::std::byte>) noexcept -> void override {
            rcvr.set_value();
        }
        auto schedule_bulk_chunked(::std::size_t shape, bulk_item_receiver_proxy& rcvr, ::std::span<::std::byte>) noexcept -> void override
        {
            rcvr.execute(0, shape);
            rcvr.set_value();
        }
        auto schedule_bulk_unchunked(::std::size_t shape, bulk_item_receiver_proxy& rcvr, ::std::span<::std::byte>) noexcept -> void override {
            for (std::size_t i{}; i != shape; ++i)
                rcvr.execute(i, i + 1u);
            rcvr.set_value();
        }
    };
}

namespace beman::execution::parallel_scheduler_replacement {
    auto query_parallel_scheduler_backend()
    -> ::std::shared_ptr<::beman::execution::parallel_scheduler_replacement::parallel_scheduler_backend> {
    static auto rc = ::std::make_shared<backend>();
    return rc;
}
}

// ----------------------------------------------------------------------------

int main()
{
    ex::sync_wait(
        ex::starts_on(ex::get_parallel_scheduler(), ex::just("arg"sv, 2, 3))
        | ex::bulk(
            ex::par,
            10,
            [](auto... values) {
                ((std::cout << values << " "), ...) << "\n";
            }
          )
        | ex::then([](auto&&... values) { ((std::cout << values << " "), ...) << ": done\n"; })
    );
    ex::sync_wait(
        ex::starts_on(ex::get_parallel_scheduler(), ex::just("arg"sv, 2, 3))
        | ex::bulk_chunked(
            ex::par,
            10,
            [](auto... values) {
                ((std::cout << values << " "), ...) << "\n";
            }
          )
        | ex::then([](auto&&... values) { ((std::cout << values << " "), ...) << ": done\n"; })
    );
    ex::sync_wait(
        ex::starts_on(ex::get_parallel_scheduler(), ex::just("arg"sv, 2, 3))
        | ex::bulk_unchunked(
            ex::par,
            10,
            [](auto... values) {
                ((std::cout << values << " "), ...) << "\n";
            }
          )
        | ex::then([](auto&&... values) { ((std::cout << values << " "), ...) << ": done\n"; })
    );
}
