// tests/beman/execution/exec-scope-concepts.test.cpp                 -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
#else
#include <beman/execution/detail/scope_token.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/set_value.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
struct sender {
    using sender_concept = test_std::sender_tag;
};
static_assert(test_std::sender<sender>);

struct copyable {};
static_assert(std::copyable<copyable>);
struct non_copyable {
    non_copyable()                    = default;
    non_copyable(const non_copyable&) = delete;
};
static_assert(not std::copyable<non_copyable>);

struct empty {};

template <typename S>
struct wrap {
    using sender_concept = test_std::sender_tag;
    std::remove_cvref_t<S> sndr;
    template <typename, typename... E>
    static consteval auto get_completion_signatures() noexcept {
        return test_std::get_completion_signatures<S, E...>();
    }
};
static_assert(test_std::sender<wrap<sender>>);

template <test_std::sender>
struct bad {
    using sender_concept = test_std::sender_tag;
};

template <bool Noexcept>
struct association {
    association() = default;

    association(const association&) = delete;

    association(association&&) noexcept(Noexcept) = default;

    auto operator=(const association&) -> association& = delete;

    auto operator=(association&&) noexcept(Noexcept) -> association& = default;

    static auto try_associate() noexcept -> association { return {}; }

    explicit operator bool() const noexcept { return false; }
};

template <typename Mem, typename Assoc, template <test_std::sender> class Wrap>
struct token {
    Mem  mem{};
    auto try_associate() const -> Assoc { return {}; }

    template <test_std::sender Sender>
    auto wrap(Sender&& sndr) const -> Wrap<Sender> {
        return Wrap<Sender>(std::forward<Sender>(sndr));
    }
};

struct test_association_default {};
struct test_association_non_default {
    explicit test_association_non_default(int) {}
};
template <bool Ctor, bool Assign, bool Conversion, bool Try, typename AssociateBase = test_association_default>
struct test_association : AssociateBase {
    test_association()                                                           = default;
    test_association(test_association&&) noexcept(Ctor)                          = default;
    auto     operator=(test_association&&) noexcept(Assign) -> test_association& = default;
    explicit operator bool() const noexcept(Conversion) { return false; }
    auto     try_associate() const noexcept -> std::conditional_t<Try, test_association, int> { return {}; }
};

auto test_scope_association() -> void {
    static_assert(test_std::scope_association<association<true>>);
    static_assert(not test_std::scope_association<association<false>>);
    static_assert(test_std::scope_association<test_association<true, true, true, true>>);
    static_assert(
        not test_std::scope_association<test_association<true, true, true, true, test_association_non_default>>);
    static_assert(not test_std::scope_association<test_association<false, true, true, true>>);
    static_assert(not test_std::scope_association<test_association<true, false, true, true>>);
    static_assert(not test_std::scope_association<test_association<true, true, false, true>>);
    static_assert(not test_std::scope_association<test_association<true, true, true, false>>);
}

auto test_scope_token() -> void {
    static_assert(test_std::scope_token<token<copyable, association<true>, wrap>>);
    static_assert(not test_std::scope_token<token<non_copyable, association<true>, wrap>>);
    static_assert(not test_std::scope_token<token<copyable, association<false>, wrap>>);
    static_assert(not test_std::scope_token<token<copyable, association<true>, bad>>);
    static_assert(not test_std::scope_token<empty>);
}
} // namespace

TEST(exec_scope_concepts) {
    test_scope_association();
    test_scope_token();
}
