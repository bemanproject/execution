// examples/bulk.cpp                                                  -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <cstddef>
#include <iostream>
#include <memory>
#include <span>
#include <string_view>
#include <thread>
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
class backend : public ex::parallel_scheduler_replacement::parallel_scheduler_backend {
    using receiver_proxy           = ex::parallel_scheduler_replacement::receiver_proxy;
    using bulk_item_receiver_proxy = ex::parallel_scheduler_replacement::bulk_item_receiver_proxy;

  public:
    // This parallel scheduler isn't particularly parallel; it uses a single thread for scheduled
    // work. The std::span<std::byte> is a buffer used by scheduled work to store temporary data:
    // it could be used to hold an operation state and avoid the spawn.
    auto schedule(receiver_proxy& rcvr, std::span<std::byte>) noexcept -> void override {
        std::cout << "scheduling\n";
        ex::spawn(
            ex::starts_on(this->loop.get_scheduler(), ex::just() | ex::then([&]() noexcept { rcvr.set_value(); })) |
                ex::upon_stopped([&]() noexcept { rcvr.set_stopped(); }),
            scope.get_token());
        std::cout << "scheduling done\n";
    }
    auto schedule_bulk_chunked(std::size_t shape, bulk_item_receiver_proxy& rcvr, std::span<std::byte>) noexcept
        -> void override {
        rcvr.execute(0, shape);
        rcvr.set_value();
    }
    auto schedule_bulk_unchunked(std::size_t shape, bulk_item_receiver_proxy& rcvr, std::span<std::byte>) noexcept
        -> void override {
        for (std::size_t i{}; i != shape; ++i)
            rcvr.execute(i, i + 1u);
        rcvr.set_value();
    }
    ~backend() override {
        std::cout << "destroying backend\n";
        scope.request_stop();
        ex::sync_wait(scope.join());
        loop.finish();
        thread.join();
        std::cout << "backend destroyed\n";
    }

  private:
    void               run() { loop.run(); }
    ex::counting_scope scope;
    ex::run_loop       loop;
    std::thread        thread{[this] { run(); }};
};
} // namespace

namespace beman::execution::parallel_scheduler_replacement {
auto query_parallel_scheduler_backend() -> std::shared_ptr<parallel_scheduler_backend> {
    static auto rc = std::make_shared<backend>();
    return rc;
}
} // namespace beman::execution::parallel_scheduler_replacement

// ----------------------------------------------------------------------------

int main() {
    auto print{[](auto&&... values) {
        ((std::cout << " values=" << values), ...) << " thread=" << std::this_thread::get_id() << "\n";
    }};
    auto done{[](auto&&... values) {
        ((std::cout << " values=" << values), ...) << ": done thread=" << std::this_thread::get_id() << "\n";
    }};

    ex::sync_wait(ex::just("main"sv) | ex::then(done));
    ex::sync_wait(ex::starts_on(ex::get_parallel_scheduler(), ex::just("on backend"sv, 1) | ex::then(done)));

    ex::sync_wait(ex::starts_on(ex::get_parallel_scheduler(), ex::just("bulk"sv, 2)) | ex::bulk(ex::par, 10, print) |
                  ex::then(done));
    ex::sync_wait(ex::starts_on(ex::get_parallel_scheduler(), ex::just("bulk_chunked"sv, 3)) |
                  ex::bulk_chunked(ex::par, 10, print) | ex::then(done));
    ex::sync_wait(ex::starts_on(ex::get_parallel_scheduler(), ex::just("bulk_unchunked"sv, 4)) |
                  ex::bulk_unchunked(ex::par, 10, print) | ex::then(done));
}
