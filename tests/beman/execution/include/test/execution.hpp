// include/test/execution.hpp -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_TEST_EXECUTION
#define INCLUDED_TEST_EXECUTION

#include <beman/execution/detail/common.hpp>
#undef NDEBUG
#include <cassert>
#include <csignal>
#include <version>
#ifndef _MSC_VER
#include <unistd.h>
#include <sys/wait.h>
#endif
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <cstddef>
#include <exception>
#ifndef _MSC_VER
#include <iostream>
#endif
#include <source_location>
#endif

#define ASSERT(condition) assert(condition)
#define ASSERT_UNREACHABLE(...) assert(::test::unreachable_helper())
#define TEST(name) auto main() -> int

namespace beman::execution::detail {}

namespace test_std    = ::beman::execution;
namespace test_detail = ::beman::execution::detail;

namespace test {

template <typename T>
struct exception : ::std::exception {
    T val;
    explicit exception(T v) : val(v) {}
    constexpr bool operator==(T other) const noexcept { return val == other; }
};

#if 201907L <= __cpp_lib_source_location
using source_location = ::std::source_location;
#else
struct source_location {
    static auto current() -> source_location { return {}; }
    auto        file_name() const -> const char* { return "<unknown:no std::source_location>"; }
    auto        line() const -> const char* { return "<unknown:no std::source_location>"; }
};
#endif

inline bool unreachable_helper() { return false; }

template <typename>
auto type_exists() {}
template <typename T0, typename T1>
auto check_type(T1&&) {
    static_assert(std::same_as<T0, T1>);
}

auto use(auto&&...) noexcept -> void {}
template <typename>
auto use_type() noexcept -> void {}
template <template <typename...> class>
auto use_template() noexcept -> void {}

struct throws {
    throws()                                                 = default;
    throws(throws&&) noexcept(false)                         = default; // NOLINT(bugprone-unsafe-to-allow-exceptions)
    throws(const throws&) noexcept(false)                    = default; // NOLINT(bugprone-unsafe-to-allow-exceptions)
    ~throws()                                                = default;
    auto operator=(throws&&) noexcept(false) -> throws&      = default; // NOLINT(bugprone-unsafe-to-allow-exceptions)
    auto operator=(const throws&) noexcept(false) -> throws& = default; // NOLINT(bugprone-unsafe-to-allow-exceptions)
};

inline auto death([[maybe_unused]] auto                   fun,
                  [[maybe_unused]] ::std::source_location location = test::source_location::current()) noexcept
    -> void {
#ifndef _MSC_VER
    switch (::pid_t rc = ::fork()) {
    default: {
        int stat{};
        ASSERT(rc == ::wait(&stat));
        if (stat == 0) {
            ::std::cerr << "failed death test at " << "file=" << location.file_name() << ":" << location.line() << "\n"
                        << std::flush;
            ASSERT(stat != 0);
        }
    } break;
    case 0: {
        ::close(2);
        fun();
        ::std::exit(0);
    } break;
    }
#endif
}
} // namespace test

#endif // INCLUDED_TEST_EXECUTION
