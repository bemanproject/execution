// examples/bulk.cpp                                                  -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <cstddef>
#include <format>
#include <iostream>
#include <memory>
#include <span>
#include <string_view>
#include <thread>
#include <utility>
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
// println should be thread-safe but it seems TSAN doesn't understand that
// in all cases.
template <typename... Args>
auto trace(std::format_string<Args...> fmt, Args&&... args) noexcept -> void {
    BEMAN_EXECUTION_TRY {
        auto line(std::format(fmt, std::forward<Args>(args)...));
        line += '\n';
        std::cout.write(line.data(), std::streamsize(line.size())).flush();
    }
    BEMAN_EXECUTION_CATCH(...) { std::unreachable(); }
}

class backend final : public ex::parallel_scheduler_replacement::parallel_scheduler_backend {
    using receiver_proxy           = ex::parallel_scheduler_replacement::receiver_proxy;
    using bulk_item_receiver_proxy = ex::parallel_scheduler_replacement::bulk_item_receiver_proxy;

  public:
    // This parallel scheduler isn't particularly parallel; it uses a single thread for scheduled
    // work. The std::span<std::byte> is a buffer used by scheduled work to store temporary data:
    // it could be used to hold an operation state and avoid the spawn.
    auto schedule(receiver_proxy& rcvr, std::span<std::byte>) noexcept -> void override final {
        submit(rcvr, []() noexcept {});
    }
    auto schedule_bulk_chunked(std::size_t shape, bulk_item_receiver_proxy& rcvr, std::span<std::byte>) noexcept
        -> void override final {
        submit(rcvr, [&rcvr, shape]() noexcept {
            if (0u < shape) {
                rcvr.execute(0, shape);
            }
        });
    }
    auto schedule_bulk_unchunked(std::size_t shape, bulk_item_receiver_proxy& rcvr, std::span<std::byte>) noexcept
        -> void override final {
        submit(rcvr, [&rcvr, shape]() noexcept {
            for (std::size_t i{}; i != shape; ++i) {
                rcvr.execute(i, i + 1u);
            }
        });
    }
    ~backend() override final {
        trace("destroying backend");
        scope.request_stop();
        ex::sync_wait(scope.join());
        loop.finish();
        thread.join();
        trace("backend destroyed");
    }

  private:
    // NOLINTBEGIN(bugprone-exception-escape)
    auto submit(receiver_proxy& rcvr, auto work) noexcept -> void {
        ex::spawn(ex::starts_on(this->loop.get_scheduler(),
                                ex::just() | ex::then([&rcvr, work = std::move(work)]() noexcept {
                                    work();
                                    rcvr.set_value();
                                })) |
                      ex::upon_stopped([&rcvr]() noexcept { rcvr.set_stopped(); }),
                  scope.get_token());
    }
    // NOLINTEND(bugprone-exception-escape)
    void               run() { loop.run(); }
    ex::counting_scope scope;
    ex::run_loop       loop;
    std::thread        thread{[this] { run(); }};
};
} // namespace

namespace beman::execution::parallel_scheduler_replacement {
auto query_parallel_scheduler_backend() -> std::shared_ptr<parallel_scheduler_backend> {
    static auto rc{std::make_shared<backend>()};
    return rc;
}
} // namespace beman::execution::parallel_scheduler_replacement

// ----------------------------------------------------------------------------

int main() {
    BEMAN_EXECUTION_TRY {
        auto print{[](auto&&... values) {
            trace("bulk-fun index={} algo={} arg={} thread={}", values..., std::this_thread::get_id());
        }};
        auto print_chunked{[](auto&&... values) {
            trace("chunked-fun begin={} end={} algo={} arg={} thread={}", values..., std::this_thread::get_id());
        }};
        auto done{
            [](auto&&... values) { trace("done algo={} value={} thread={}", values..., std::this_thread::get_id()); }};

        ex::sync_wait(ex::just("main"sv, 0) | ex::then(done));
        ex::sync_wait(ex::starts_on(ex::get_parallel_scheduler(), ex::just("on backend"sv, 1) | ex::then(done)));

        ex::sync_wait(ex::starts_on(ex::get_parallel_scheduler(), ex::just("bulk"sv, 2)) |
                      ex::bulk(ex::par, 10, print) | ex::then(done));
        ex::sync_wait(ex::starts_on(ex::get_parallel_scheduler(), ex::just("bulk_chunked"sv, 3)) |
                      ex::bulk_chunked(ex::par, 10, print_chunked) | ex::then(done));
        ex::sync_wait(ex::starts_on(ex::get_parallel_scheduler(), ex::just("bulk_unchunked"sv, 4)) |
                      ex::bulk_unchunked(ex::par, 10, print) | ex::then(done));
    }
    BEMAN_EXECUTION_CATCH(...) {}
}
