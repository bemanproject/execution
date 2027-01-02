// src/beman/execution/tests/exec-snd-expos.test.cpp                 -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <tuple>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail;
#else
#include <beman/execution/detail/basic_operation.hpp>
#include <beman/execution/detail/basic_receiver.hpp>
#include <beman/execution/detail/basic_sender.hpp>
#include <beman/execution/detail/basic_state.hpp>
#include <beman/execution/detail/call_with_default.hpp>
#include <beman/execution/detail/child_type.hpp>
#include <beman/execution/detail/completion_signatures_for.hpp>
#include <beman/execution/detail/completion_tag.hpp>
#include <beman/execution/detail/connect_all.hpp>
#include <beman/execution/detail/connect_all_result.hpp>
#include <beman/execution/detail/data_type.hpp>
#include <beman/execution/detail/decay_copyable_result_datums.hpp>
#include <beman/execution/detail/default_impls.hpp>
#include <beman/execution/detail/dependent_sender_error.hpp>
#include <beman/execution/detail/env_type.hpp>
#include <beman/execution/detail/fwd_env.hpp>
#include <beman/execution/detail/impls_for.hpp>
#include <beman/execution/detail/indices_for.hpp>
#include <beman/execution/detail/join_env.hpp>
#include <beman/execution/detail/make_env.hpp>
#include <beman/execution/detail/make_sender.hpp>
#include <beman/execution/detail/not_a_sender.hpp>
#include <beman/execution/detail/not_a_scheduler.hpp>
#include <beman/execution/detail/operation_state.hpp>
#include <beman/execution/detail/overload_set.hpp>
#include <beman/execution/detail/product_type.hpp>
#include <beman/execution/detail/query_with_default.hpp>
#include <beman/execution/detail/sched_env.hpp>
#include <beman/execution/detail/scheduler.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/set_value.hpp>
#include <beman/execution/detail/state_type.hpp>
#include <beman/execution/detail/tag_of_t.hpp>
#include <beman/execution/detail/valid_specialization.hpp>
#include <beman/execution/detail/write_env.hpp>
#include <beman/execution.hpp>

#include <beman/execution/detail/suppress_push.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
struct domain {
    int  value{};
    auto operator==(const domain&) const -> bool = default;
};
struct default_domain {
    int default_value{};
};

constexpr struct forwardable_t : test_std::forwarding_query_t {
} forwardable;
struct non_forwardable_t {};

template <int>
struct custom_query_t {};
template <int I>
constexpr custom_query_t<I> custom_query;
struct custom_result {
    int  value;
    auto operator==(const custom_result&) const -> bool = default;
};

struct get_test_domain_t {
    template <typename Env>
    auto operator()(const Env& ev) const noexcept -> domain {
        return ev.query(*this);
    }
};
inline constexpr get_test_domain_t get_test_domain{};

struct env {
    int  value{};
    auto query(const test_std::get_domain_t&) const noexcept { return domain{value}; }
    auto query(const get_test_domain_t&) const noexcept { return domain{value}; }
    auto query(const non_forwardable_t&) const noexcept { return true; }
    auto query(const forwardable_t&, int a, int b) const noexcept { return (value + a) * b; }
};

struct env1 {
    int  value{};
    auto query(custom_query_t<0>, int a) const noexcept { return this->value + a; }
    auto query(custom_query_t<1>, int a) const noexcept { return this->value + a; }
};

struct env2 {
    int  value{};
    auto query(custom_query_t<0>, int a) const noexcept { return this->value + a; }
    auto query(custom_query_t<2>, int a) const noexcept { return this->value + a; }
};

struct test_sender {
    using sender_concept = test_std::sender_tag;
};

struct scheduler {
    int  value{};
    auto query(test_std::get_domain_t) const { return domain{this->value}; }

    auto operator==(const scheduler&) const -> bool = default;
};

struct tag {
    static auto name() { return "expos test anonymous"; }
};

template <typename Receiver>
struct operation_state : test_detail::immovable {
    using operation_state_concept = test_std::operation_state_tag;
    int* counter;
    explicit operation_state(int* cntr) : counter(cntr) {}
    auto start() & noexcept -> void { ++*counter; }
};

struct sender0 {
    struct env {};
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
    using indices_for         = ::std::index_sequence_for<>;
    tag  t{};
    int* data{};
    template <typename Receiver>
    auto connect(Receiver&&) const noexcept {
        return operation_state<Receiver>(data);
    }
    auto get_env() const noexcept -> env { return {}; }
};

struct sender1 {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
    using indices_for         = ::std::index_sequence_for<sender0>;
    tag     t{};
    int*    data{};
    sender0 c0{};
    template <typename Receiver>
    auto connect(Receiver&&) const noexcept {
        return operation_state<Receiver>(data);
    }
};

struct sender2 {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
    using indices_for         = ::std::index_sequence_for<sender0, sender0>;
    tag     t{};
    int*    data{};
    sender0 c0{};
    sender0 c1{};
    template <typename Receiver>
    auto connect(Receiver&&) const noexcept {
        return operation_state<Receiver>(data);
    }
};

struct sender3 {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
    using indices_for         = ::std::index_sequence_for<sender0, sender0, sender0>;
    tag     t{};
    int*    data{};
    sender0 c0{};
    sender0 c1{};
    sender0 c2{};
    template <typename Receiver>
    auto connect(Receiver&&) const noexcept {
        return operation_state<Receiver>(data);
    }
};

struct sender4 {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
    using indices_for         = ::std::index_sequence_for<sender0, sender0, sender0, sender0>;
    tag     t{};
    int*    data{};
    sender0 c0{};
    sender0 c1{};
    sender0 c2{};
    sender0 c3{};
    template <typename Receiver>
    auto connect(Receiver&&) const noexcept {
        return operation_state<Receiver>(data);
    }
};

struct receiver {
    using receiver_concept = test_std::receiver_tag;
    auto set_value(auto&&...) noexcept -> void {}
    auto set_error(auto&&) noexcept -> void {}
    auto set_stopped() noexcept -> void {}
};

template <bool Expect, typename Query>
auto test_fwd_env_helper() -> void {
    env e{42};
    static_assert(Expect == requires() { test_detail::fwd_env(e).query(Query()); });
    static_assert(Expect == false ||
                  std::same_as<test_detail::fwd_env_t<env>, decltype(test_detail::fwd_env(std::declval<env>()))>);
}
auto test_fwd_env() -> void {
    env e{42};
    static_assert(test_detail::queryable<decltype(test_detail::fwd_env(e))>);
    test_fwd_env_helper<true, test_std::get_domain_t>();
    test_fwd_env_helper<false, non_forwardable_t>();
    ASSERT(129 == test_detail::fwd_env(e).query(forwardable, 1, 3));
}

auto test_make_env() -> void {
    auto       env{test_detail::make_env(custom_query<0>, custom_result{43})};
    const auto cenv{env};
    static_assert(test_detail::queryable<decltype(env)>);
    ASSERT(env.query(custom_query<0>) == custom_result{43});
    ASSERT(cenv.query(custom_query<0>) == custom_result{43});
}

template <bool Expect, typename Query, typename Env>
auto test_join_env(Env&& env) -> void {
    static_assert(Expect == requires { env.query(Query(), 17); });
}
auto test_join_env() -> void {
    env1       e1{42};
    const env1 ce1{e1};
    env2       e2{17};
    const env2 ce2{e2};

    test_join_env<true, custom_query_t<0>>(e1);
    test_join_env<true, custom_query_t<0>>(ce1);
    test_join_env<true, custom_query_t<1>>(e1);
    test_join_env<true, custom_query_t<1>>(ce1);
    test_join_env<false, custom_query_t<2>>(e1);
    test_join_env<false, custom_query_t<2>>(ce1);
    test_join_env<false, custom_query_t<3>>(e1);
    test_join_env<false, custom_query_t<3>>(ce1);
    test_join_env<true, custom_query_t<0>>(e2);
    test_join_env<true, custom_query_t<0>>(ce2);
    test_join_env<false, custom_query_t<1>>(e2);
    test_join_env<false, custom_query_t<1>>(ce2);
    test_join_env<true, custom_query_t<2>>(e2);
    test_join_env<true, custom_query_t<2>>(ce2);
    test_join_env<false, custom_query_t<3>>(e2);
    test_join_env<false, custom_query_t<3>>(ce2);

    auto        env{test_detail::join_env(e1, e2)};
    const auto& cenv{env};

    static_assert(test_detail::queryable<decltype(env)>);
    test_join_env<true, custom_query_t<0>>(env);
    test_join_env<true, custom_query_t<0>>(cenv);
    test_join_env<true, custom_query_t<1>>(env);
    test_join_env<true, custom_query_t<1>>(cenv);
    test_join_env<true, custom_query_t<2>>(env);
    test_join_env<true, custom_query_t<2>>(cenv);
    test_join_env<false, custom_query_t<3>>(env);
    test_join_env<false, custom_query_t<3>>(cenv);

    ASSERT(env.query(custom_query<0>, 13) == 55);
    ASSERT(cenv.query(custom_query<0>, 13) == 55);
    ASSERT(env.query(custom_query<1>, 13) == 55);
    ASSERT(cenv.query(custom_query<1>, 13) == 55);
    ASSERT(env.query(custom_query<2>, 13) == 30);
    ASSERT(cenv.query(custom_query<2>, 13) == 30);
}

auto test_sched_env() -> void {
    scheduler sched{17};
    ASSERT(sched.query(test_std::get_domain) == domain{17});

    auto env{test_detail::sched_env(sched)};
    static_assert(test_detail::queryable<decltype(env)>);

    auto qsched{env.query(test_std::get_start_scheduler)};
    static_assert(::std::same_as<scheduler, decltype(qsched)>);
    ASSERT(qsched == sched);

    auto dom{env.query(test_std::get_domain)};
    static_assert(::std::same_as<domain, decltype(dom)>);
    ASSERT(dom == domain{17});
}

namespace completion_domain {
struct domain {};
struct other {};
struct common {};
struct none {};
struct mismatch {};

template <typename>
struct env;
template <typename>
struct scheduler;

template <typename W>
struct sender {
    using sender_concept = test_std::sender_tag;
    auto get_env() const noexcept -> env<W> { return {}; }
};
template <typename W>
struct scheduler {
    using scheduler_concept = test_std::scheduler_tag;
    auto query(test_std::get_forward_progress_guarantee_t) const noexcept {
        return test_std::forward_progress_guarantee::weakly_parallel;
    }
    auto schedule() noexcept -> sender<W> { return {}; }
    auto operator==(const scheduler&) const -> bool = default;
    auto query(const test_std::get_domain_t&) const noexcept -> domain { return {}; }
};

template <>
struct scheduler<none> {
    using scheduler_concept = test_std::scheduler_tag;
    auto query(test_std::get_forward_progress_guarantee_t) const noexcept {
        return test_std::forward_progress_guarantee::weakly_parallel;
    }
    auto schedule() noexcept -> sender<none> { return {}; }
    auto operator==(const scheduler&) const -> bool = default;
};

template <>
struct env<domain> {
    template <typename Tag>
    auto query(const test_std::get_completion_scheduler_t<Tag>&) const noexcept -> scheduler<domain> {
        return {};
    }
};

template <>
struct env<common> {
    template <typename Tag>
    auto query(const test_std::get_completion_scheduler_t<Tag>&) const noexcept -> scheduler<common> {
        return {};
    }
};

template <>
struct env<none> {
    template <typename Tag>
    auto query(const test_std::get_completion_scheduler_t<Tag>&) const noexcept -> scheduler<none> {
        return {};
    }
};

struct one_missing {};
template <>
struct env<one_missing> {
    template <typename Tag>
    auto query(const test_std::get_completion_scheduler_t<Tag>&) const noexcept -> scheduler<one_missing> {
        return {};
    }
    auto query(const test_std::get_completion_scheduler_t<test_std::set_error_t>&) const noexcept = delete;
};

struct two_missing {};
template <>
struct env<two_missing> {
    auto query(const test_std::get_completion_scheduler_t<test_std::set_value_t>&) const noexcept
        -> scheduler<two_missing> {
        return {};
    }
};

struct has_value_domain {};
template <>
struct env<has_value_domain> {
    auto query(const test_std::get_completion_domain_t<test_std::set_value_t>&) const noexcept -> domain { return {}; }
};
} // namespace completion_domain
auto test_compl_domain() -> void {
    namespace cd = completion_domain;

    static_assert(requires {
        test_std::get_completion_domain<test_std::set_value_t>(test_std::get_env(cd::sender<cd::has_value_domain>()));
    });
    static_assert(requires {
        test_std::get_completion_domain<test_std::set_value_t>(test_std::get_env(cd::sender<cd::has_value_domain>()),
                                                               cd::env<cd::has_value_domain>());
    });
    static_assert(
        std::same_as<decltype(test_detail::compl_domain<test_std::set_value_t>(cd::sender<cd::has_value_domain>())),
                     decltype(cd::domain())>);
    static_assert(std::same_as<decltype(test_detail::compl_domain<test_std::set_value_t>(
                                   cd::sender<cd::has_value_domain>(), cd::env<cd::has_value_domain>())),
                               decltype(cd::domain())>);

    static_assert(std::same_as<decltype(test_detail::compl_domain<test_std::set_value_t>(cd::sender<cd::common>())),
                               decltype(test_std::indeterminate_domain())>);
    static_assert(std::same_as<decltype(test_detail::compl_domain<test_std::set_value_t>(cd::sender<cd::common>(),
                                                                                         test_std::env<>())),
                               decltype(test_std::indeterminate_domain())>);
    static_assert(std::same_as<decltype(test_detail::compl_domain<test_std::set_value_t>(cd::sender<cd::common>(),
                                                                                         cd::env<cd::common>())),
                               decltype(test_std::indeterminate_domain())>);
    static_assert(std::same_as<decltype(test_detail::compl_domain<test_std::set_value_t>(cd::sender<cd::none>(),
                                                                                         test_std::env<>())),
                               decltype(test_std::indeterminate_domain())>);
}

auto test_completion_domain() -> void {
    namespace cd = completion_domain;
    static_assert(test_std::sender<cd::sender<cd::common>>);
    static_assert(std::same_as<cd::env<cd::common>, decltype(test_std::get_env(cd::sender<cd::common>{}))>);
    static_assert(std::same_as<cd::domain,
                               decltype(test_std::get_domain(test_std::get_completion_scheduler<test_std::set_error_t>(
                                   cd::env<cd::common>{})))>);
    static_assert(
        std::same_as<cd::domain,
                     decltype(test_std::get_domain(
                         test_std::get_completion_scheduler<test_std::set_stopped_t>(cd::env<cd::common>{})))>);
    static_assert(std::same_as<cd::domain,
                               decltype(test_std::get_domain(test_std::get_completion_scheduler<test_std::set_value_t>(
                                   cd::env<cd::common>{})))>);
}

auto test_query_with_default() -> void {
    auto result1{test_detail::query_with_default(get_test_domain, env{43}, default_domain{74})};
    static_assert(std::same_as<domain, decltype(result1)>);
    ASSERT(result1.value == 43);

    auto result2{
        test_detail::query_with_default(test_std::get_completion_domain<>, test_std::env<>(), default_domain{74})};
    static_assert(std::same_as<default_domain, decltype(result2)>);
    ASSERT(result2.default_value == 74);
}

auto test_get_domain_early() -> void {
    struct plain_sender {
        using sender_concept = test_std::sender_tag;
    };
    static_assert(test_std::sender<plain_sender>);

    namespace cd = completion_domain;
    static_assert(test_std::sender<cd::sender<cd::domain>>);

    struct sender_with_domain {
        using sender_concept = test_std::sender_tag;
        struct domain {};
        struct env {
            auto query(const test_std::get_domain_t&) const noexcept -> domain { return {}; }
        };
        auto get_env() const noexcept -> env { return {}; }
    };
    static_assert(test_std::sender<sender_with_domain>);
    static_assert(std::same_as<sender_with_domain::env, decltype(test_std::get_env(sender_with_domain{}))>);
    static_assert(std::same_as<sender_with_domain::domain, decltype(test_std::get_domain(sender_with_domain::env{}))>);
}

template <typename Expect>
auto test_get_domain_late(auto sender, auto env) -> void {
    static_assert(test_std::sender<decltype(sender)>);
    static_assert(test_detail::queryable<decltype(env)>);
}

struct get_domain_late_scheduler {
    struct dom {};
    struct env {
        template <typename Tag>
        auto query(const test_std::get_completion_scheduler_t<Tag>&) const noexcept -> get_domain_late_scheduler {
            return {};
        }

        template <typename Tag>
        auto query(const test_std::get_completion_domain_t<Tag>&) const noexcept -> dom {
            return {};
        }
    };
    struct sender {
        using sender_concept = test_std::sender_tag;
        auto get_env() const noexcept -> env { return {}; }
    };
    using scheduler_concept = test_std::scheduler_tag;
    auto query(test_std::get_forward_progress_guarantee_t) const noexcept {
        return test_std::forward_progress_guarantee::weakly_parallel;
    }
    auto schedule() noexcept -> sender { return {}; }
    auto operator==(const get_domain_late_scheduler&) const -> bool = default;
    auto query(const test_std::get_domain_t&) const noexcept -> dom { return {}; }
};

struct get_domain_late_env {
    struct dom {};
    template <typename Tag>
    auto query(const test_std::get_completion_scheduler_t<Tag>&) const noexcept -> get_domain_late_scheduler {
        return {};
    }
    auto query(const test_std::get_domain_t&) const noexcept -> dom { return {}; }
};

auto test_get_domain_late() -> void {
    struct no_domain_sender {
        using sender_concept = test_std::sender_tag;
    };
    static_assert(test_std::sender<no_domain_sender>);
    test_get_domain_late<test_std::default_domain>(no_domain_sender{}, test_std::env<>{});

    struct scheduler_env {
        auto query(const test_std::get_scheduler_t&) const noexcept -> get_domain_late_scheduler { return {}; }
    };
    static_assert(test_std::scheduler<get_domain_late_scheduler>);
    static_assert(std::same_as<get_domain_late_scheduler, decltype(test_std::get_scheduler(scheduler_env{}))>);
    static_assert(
        std::same_as<get_domain_late_scheduler::dom, decltype(test_std::get_domain(get_domain_late_scheduler{}))>);
    test_get_domain_late<get_domain_late_scheduler::dom>(no_domain_sender{}, scheduler_env{});

    struct domain_env {
        struct dom {};
        auto query(const test_std::get_scheduler_t&) const noexcept -> get_domain_late_scheduler { return {}; }
        auto query(test_std::get_domain_t) const noexcept -> dom { return {}; }
    };
    static_assert(std::same_as<domain_env::dom, decltype(test_std::get_domain(domain_env{}))>);
    test_get_domain_late<domain_env::dom>(no_domain_sender{}, domain_env{});

    struct scheduler_sender {
        using sender_concept = test_std::sender_tag;
        auto get_env() const noexcept -> get_domain_late_scheduler::env { return {}; }
    };
    static_assert(test_std::sender<scheduler_sender>);
    static_assert(std::same_as<get_domain_late_scheduler::env, decltype(test_std::get_env(scheduler_sender{}))>);
    static_assert(std::same_as<get_domain_late_scheduler::dom,
                               decltype(test_detail::compl_domain(scheduler_sender{}, test_std::env<>{}))>);
    test_get_domain_late<get_domain_late_scheduler::dom>(scheduler_sender{}, test_std::env<>{});

    struct env_sender {
        using sender_concept = test_std::sender_tag;
        auto get_env() const noexcept -> get_domain_late_env { return {}; }
    };
    static_assert(test_std::sender<env_sender>);
    static_assert(std::same_as<get_domain_late_env::dom, decltype(test_std::get_domain(get_domain_late_env{}))>);
    static_assert(std::same_as<get_domain_late_env, decltype(test_std::get_env(env_sender{}))>);
    test_get_domain_late<get_domain_late_env::dom>(env_sender{}, test_std::env<>{});
}

auto test_default_impls_get_attrs() -> void {
    struct local_env {
        int value;
    };
    struct child1 {
        auto get_env() const noexcept { return local_env{1}; }
    };
    struct child2 {
        auto get_env() const noexcept { return local_env{2}; }
    };

    static_assert(noexcept(test_detail::default_impls::get_attrs(0, child1{})));
    static_assert(
        std::same_as<test_detail::fwd_env<local_env>, decltype(test_detail::default_impls::get_attrs(0, child1{}))>);
    static_assert(
        std::same_as<test_std::env<>, decltype(test_detail::default_impls::get_attrs(0, child1{}, child2{}))>);
}

auto test_default_impls_get_env() -> void {
    struct local_env {
        int value;
    };
    struct local_receiver {
        auto get_env() const noexcept { return local_env{1}; }
    };

    int arg{};
    static_assert(noexcept(test_detail::default_impls::get_env(0, arg, local_receiver{})));
    static_assert(std::same_as<test_detail::fwd_env<local_env>,
                               decltype(test_detail::default_impls::get_env(0, arg, local_receiver{}))>);
}

auto test_default_impls_get_state() -> void {
    struct local_tag {
        static auto name() { return "test_default_impls_get_state"; }
    };
    struct data {
        int  v1{};
        int  v2{};
        auto operator==(const data&) const -> bool = default;
    };
    struct local_sender0 {
        using is_basic_sender_tag = void;
        local_tag t{};
        data      d{1, 2};
    };
    struct local_sender1 {
        using is_basic_sender_tag = void;
        local_tag t{};
        data      d{1, 2};
        int       i1{};
    };
    struct local_sender2 {
        using is_basic_sender_tag = void;
        local_tag t{};
        data      d{1, 2};
        int       i1{};
        int       i2{};
    };
    struct local_sender3 {
        using is_basic_sender_tag = void;
        local_tag t{};
        data      d{1, 2};
        int       i1{};
        int       i2{};
        int       i3{};
    };
    struct local_sender4 {
        using is_basic_sender_tag = void;
        local_tag t{};
        data      d{1, 2};
        int       i1{};
        int       i2{};
        int       i3{};
        int       i4{};
    };
    struct local_receiver {};

    local_sender0       s{};
    const local_sender0 cs{};
    local_receiver      r{};
    static_assert(noexcept(test_detail::default_impls::get_state(local_sender0{}, r)));
    static_assert(std::same_as<data&&, decltype(test_detail::default_impls::get_state(local_sender0{}, r))>);
    ASSERT((data{1, 2}) == test_detail::default_impls::get_state(local_sender0{}, r));
    static_assert(std::same_as<data&&, decltype(test_detail::default_impls::get_state(local_sender1{}, r))>);
    ASSERT((data{1, 2}) == test_detail::default_impls::get_state(local_sender1{}, r));
    static_assert(std::same_as<data&&, decltype(test_detail::default_impls::get_state(local_sender2{}, r))>);
    ASSERT((data{1, 2}) == test_detail::default_impls::get_state(local_sender2{}, r));
    static_assert(std::same_as<data&&, decltype(test_detail::default_impls::get_state(local_sender3{}, r))>);
    ASSERT((data{1, 2}) == test_detail::default_impls::get_state(local_sender3{}, r));
    static_assert(std::same_as<data&&, decltype(test_detail::default_impls::get_state(local_sender4{}, r))>);
    ASSERT((data{1, 2}) == test_detail::default_impls::get_state(local_sender4{}, r));
    static_assert(std::same_as<data&, decltype(test_detail::default_impls::get_state(s, r))>);
    static_assert(std::same_as<const data&, decltype(test_detail::default_impls::get_state(cs, r))>);
}
auto test_default_impls_start() -> void {
    struct state {
        bool called{false};
        auto start() noexcept -> void { called = true; }
    };
    int   a0{};
    int   a1{};
    state s1;
    state s2;
    state s3;
    state s4;
    state s5;
    static_assert(noexcept(test_detail::default_impls::start(a0, a1, s1, s2, s3, s4, s5)));
    ASSERT(s1.called == false);
    ASSERT(s2.called == false);
    ASSERT(s3.called == false);
    ASSERT(s4.called == false);
    ASSERT(s5.called == false);
    test_detail::default_impls::start(a0, a1, s1, s2, s3, s4, s5);
    ASSERT(s1.called == true);
    ASSERT(s2.called == true);
    ASSERT(s3.called == true);
    ASSERT(s4.called == true);
    ASSERT(s5.called == true);
}
template <typename Impls>
auto test_default_impls_complete(Impls) -> void {
    struct arg {};
    struct local_receiver {
        bool& called;
    };
    struct state {};

    bool           called{false};
    auto           non_tag = [](local_receiver&&, int) {};
    auto           tag     = [](local_receiver&& r, int, arg) { r.called = true; };
    local_receiver r{called};
    state          s{};

    static_assert(not requires { Impls::complete(::std::integral_constant<int, 0>{}, s, r, non_tag, 0, arg{}); });
    static_assert(requires { Impls::complete(::std::integral_constant<int, 0>{}, s, r, tag, 0, arg{}); });
    static_assert(noexcept(Impls::complete(::std::integral_constant<int, 0>{}, s, r, tag, 0, arg{})));

    ASSERT(r.called == false);
    Impls::complete(::std::integral_constant<int, 0>{}, s, r, tag, 0, arg{});
    ASSERT(r.called == true);
}

auto test_default_impls() -> void {
    test_default_impls_get_attrs();
    test_default_impls_get_env();
    test_default_impls_get_state();
    test_default_impls_start();
    test_default_impls_complete(test_detail::default_impls{});
}

auto test_impls_for() -> void {
    struct local_tag {
        static auto name() { return "test_impls_for"; }
    };

    static_assert(std::derived_from<test_detail::impls_for<local_tag>, test_detail::default_impls>);
}

auto test_state_type() -> void {
    struct local_tag {
        static auto name() { return "test_state_type"; }
    };
    struct state {};
    struct sender {
        using is_basic_sender_tag = void;
        local_tag t;
        state     s;
    };
    struct local_receiver {};

    static_assert(std::same_as<state, test_detail::state_type<sender, local_receiver>>);
}

auto test_basic_state() -> void {
    struct local_tag {
        static auto name() { return "test_basic_state"; }
    };
    struct data {};
    struct local_sender {
        using is_basic_sender_tag = void;
        local_tag t;
        data      d;
    };
    struct local_receiver {};

    test_detail::basic_state<local_sender, local_receiver> state(local_sender{}, local_receiver{});
}

auto test_indices_for() -> void {
    using indices = ::std::make_index_sequence<5>;
    struct sender {
        using indices_for = indices;
    };

    static_assert(::std::same_as<indices, test_detail::indices_for<sender>>);
    static_assert(::std::same_as<indices, test_detail::indices_for<sender&>>);
    static_assert(::std::same_as<indices, test_detail::indices_for<sender&&>>);
    static_assert(::std::same_as<indices, test_detail::indices_for<const sender&>>);
    static_assert(::std::same_as<indices, test_detail::indices_for<const sender&&>>);
}

template <typename, typename>
struct test_valid_specializaton_template {};

auto test_valid_specialization() -> void {
    static_assert(test_detail::valid_specialization<test_valid_specializaton_template, int, int>);
    static_assert(not test_detail::valid_specialization<test_valid_specializaton_template, int>);
    static_assert(not test_detail::valid_specialization<test_valid_specializaton_template, int, int, int>);
}

auto test_env_type() -> void {
    using index = std::integral_constant<int, 0>;
    struct local_tag {
        static auto name() { return "test_env_type"; }
    };
    struct data {};
    struct local_env {};
    struct local_sender {
        using is_basic_sender_tag = void;
        local_tag t;
        data      d;
    };
    struct sender_with_env {
        using is_basic_sender_tag = void;
        local_tag t;
        data      d;
        auto      get_env() const noexcept -> local_env { return {}; }
    };
    struct local_receiver {};
    struct receiver_with_env {
        auto get_env() const noexcept -> local_env { return {}; }
    };

    static_assert(std::same_as<test_detail::fwd_env<test_std::env<>>,
                               test_detail::env_type<index, local_sender, local_receiver>>);
    static_assert(std::same_as<test_detail::fwd_env<test_std::env<>>,
                               test_detail::env_type<index, sender_with_env, local_receiver>>);
    static_assert(
        std::same_as<test_detail::fwd_env<local_env>, test_detail::env_type<index, local_sender, receiver_with_env>>);
}

template <typename T>
auto test_basic_receiver() -> void {
    using index = std::integral_constant<int, 0>;
    struct local_tag {
        static auto name() { return "test_basic_receiver"; }
    };
    struct data {};
    struct err {
        int  value{};
        auto operator==(const err&) const -> bool = default;
    };
    struct local_sender {
        using is_basic_sender_tag = local_tag;
        is_basic_sender_tag t{};
        data                d{};
    };
    struct local_receiver {
        T    value{};
        err  error{};
        bool stopped{};

        auto set_value(T val) noexcept { this->value = val; }
        auto set_error(err e) noexcept { this->error = e; }
        auto set_stopped() noexcept { this->stopped = true; }
    };
    struct unstoppable_receiver {
        T value;
    };
    using basic_receiver = test_detail::basic_receiver<local_sender, local_receiver, index>;
    static_assert(requires { typename local_sender::is_basic_sender_tag; });
    static_assert(test_std::receiver<basic_receiver>);
    static_assert(std::same_as<local_tag, typename basic_receiver::tag_t>);
    static_assert(
        std::same_as<test_detail::state_type<local_sender, local_receiver>, typename basic_receiver::state_t>);
    ASSERT(&basic_receiver::complete == &test_detail::default_impls::complete);

    {
        test_detail::basic_state<local_sender, local_receiver> op(local_sender{}, local_receiver{});
        basic_receiver                                         br{&op};
        static_assert(not requires { test_std::set_value(std::move(br)); });
        static_assert(not requires { test_std::set_value(std::move(br), 42, 1); });
        static_assert(requires { test_std::set_value(std::move(br), 42); });
        static_assert(noexcept(test_std::set_value(std::move(br), 42)));
        ASSERT(op.receiver.value == 0);
        test_std::set_value(std::move(br), 42);
        ASSERT(op.receiver.value == 42);
    }
    {
        test_detail::basic_state<local_sender, local_receiver> op(local_sender{}, local_receiver{});
        basic_receiver                                         br{&op};
        static_assert(not requires { test_std::set_error(std::move(br)); });
        static_assert(not requires { test_std::set_error(std::move(br), 0); });
        static_assert(requires { test_std::set_error(std::move(br), err{42}); });
        static_assert(noexcept(test_std::set_error(std::move(br), err{42})));
        ASSERT(op.receiver.error == err{});
        test_std::set_error(std::move(br), err{42});
        ASSERT(op.receiver.error == err{42});
    }
    {
        test_detail::basic_state<local_sender, local_receiver> op(local_sender{}, local_receiver{});
        basic_receiver                                         br{&op};
        static_assert(requires { test_std::set_stopped(std::move(br)); });
        static_assert(noexcept(test_std::set_stopped(std::move(br))));
        ASSERT(op.receiver.stopped == false);
        test_std::set_stopped(std::move(br));
        ASSERT(op.receiver.stopped == true);
    }
    {
        test_detail::basic_state<local_sender, unstoppable_receiver> op(local_sender{}, unstoppable_receiver{});
        test_detail::basic_receiver<local_sender, unstoppable_receiver, index> br{&op};
        static_assert(not requires { std::move(br).set_stopped(); });
    }
    //-dk:TODO test basic_receiver::get_env
}

auto test_completion_tag() -> void {
    struct no_completion {};

    static_assert(test_detail::completion_tag<test_std::set_error_t>);
    static_assert(test_detail::completion_tag<test_std::set_stopped_t>);
    static_assert(test_detail::completion_tag<test_std::set_value_t>);
    static_assert(not test_detail::completion_tag<int>);
    static_assert(not test_detail::completion_tag<no_completion>);
}

auto test_product_type() -> void {
    struct nm {
        int value{};
        explicit nm(int val) : value(val) {}
        nm(nm&&)                                 = delete;
        nm(const nm&)                            = delete;
        ~nm()                                    = default;
        auto operator=(nm&&) -> nm&              = delete;
        auto operator=(const nm&) -> nm&         = delete;
        auto operator==(const nm&) const -> bool = default;
    };
    auto p0{test_detail::product_type{}};
    static_assert(p0.size() == 0u);
    ASSERT(p0 == p0);

    auto p1{test_detail::product_type{nm(1)}};
    static_assert(p1.size() == 1u);
    ASSERT(p1.get<0>() == nm(1));

    auto p2{test_detail::product_type{nm(1), nm(2)}};
    static_assert(p2.size() == 2u);
    ASSERT(p2.get<0>() == nm(1));
    ASSERT(p2.get<1>() == nm(2));

    auto p3{test_detail::product_type{nm(1), nm(2), nm(3)}};
    static_assert(p3.size() == 3u);
    ASSERT(p3.get<0>() == nm(1));
    ASSERT(p3.get<1>() == nm(2));
    ASSERT(p3.get<2>() == nm(3));

    auto p4{test_detail::product_type{nm(1), nm(2), nm(3), nm(4)}};
    static_assert(p4.size() == 4u);
    ASSERT(p4.get<0>() == nm(1));
    ASSERT(p4.get<1>() == nm(2));
    ASSERT(p4.get<2>() == nm(3));
    ASSERT(p4.get<3>() == nm(4));

    auto p5{test_detail::product_type{nm(1), nm(2), nm(3), nm(4), nm(5)}};
    static_assert(p5.size() == 5u);
    ASSERT(p5.get<0>() == nm(1));
    ASSERT(p5.get<1>() == nm(2));
    ASSERT(p5.get<2>() == nm(3));
    ASSERT(p5.get<3>() == nm(4));
    ASSERT(p5.get<4>() == nm(5));

    test_detail::product_type prod{1, true, 'c'};
    static_assert(test_detail::is_product_type_c<decltype(prod)>);
    static_assert(3u == prod.size());
    static_assert(3u == decltype(prod)::size());
    static_assert(3u == std::tuple_size<std::remove_cvref_t<decltype(prod)>>::value);
    static_assert(3u == std::tuple_size<decltype(prod)>::value);
    static_assert(std::same_as<int, std::tuple_element<0u, decltype(prod)>::type>);
    static_assert(std::same_as<bool, std::tuple_element<1u, decltype(prod)>::type>);
    static_assert(std::same_as<char, std::tuple_element<2u, decltype(prod)>::type>);
    auto&& [i, b, c] = prod;
    test::use(i, b, c);

#if 0 //-dk:TODO it seems exporting constrained tuple_size/tuple_element doesn't work
     struct derived : decltype(prod) {};
     static_assert(3u == std::tuple_size<derived>::value);
     static_assert(std::same_as<int, std::tuple_element<0u, derived>::type>);
     static_assert(std::same_as<bool, std::tuple_element<1u, derived>::type>);
     static_assert(std::same_as<char, std::tuple_element<2u, derived>::type>);
     derived d{1, true, 'c'};
     auto&& [di, db, dc] = d;
     assert(di == d.get<0>());
     assert(db == d.get<1>());
     assert(dc == d.get<2>());
     test::use(di, db, dc);
#endif
}
auto test_connect_all() -> void {
    static_assert(test_std::operation_state<operation_state<receiver>>);
    {
        test_detail::basic_state state{sender0{}, receiver{}};
        auto                     product{test_detail::connect_all(&state, sender0{}, std::index_sequence<>{})};
        ASSERT(product.size() == 0);
        test::use(product);
    }
    {
        using csender0 = const sender0;
        test_detail::basic_state state{csender0{}, receiver{}};
        auto                     product{test_detail::connect_all(&state, csender0{}, std::index_sequence<>{})};
        ASSERT(product.size() == 0);
        test::use(product);
    }
    {
        static_assert(requires { sender1{}.connect(receiver{}); });
        static_assert(requires { test_std::connect(sender1{}, receiver{}); });
        test_detail::basic_state state{sender1{}, receiver{}};
        auto                     product{test_detail::connect_all(&state, sender1{}, std::index_sequence<0>{})};
        ASSERT(product.size() == 1);
        test::use(product);
    }
    {
        using csender1 = const sender1;
        csender1 s{};
        static_assert(requires { s.connect(receiver{}); });
        static_assert(requires { test_std::connect(s, receiver{}); });
        test_detail::basic_state state{csender1{}, receiver{}};
        auto                     product{test_detail::connect_all(&state, csender1{}, std::index_sequence<0>{})};
        ASSERT(product.size() == 1);
        test::use(product);
    }
    {
        static_assert(requires { sender2{}.connect(receiver{}); });
        static_assert(requires { test_std::connect(sender2{}, receiver{}); });
        test_detail::basic_state state{sender2{}, receiver{}};
        auto                     product{test_detail::connect_all(&state, sender2{}, std::index_sequence<0, 1>{})};
        ASSERT(product.size() == 2);
        test::use(product);
    }
    {
        using csender2 = const sender2;
        csender2 s{};
        static_assert(requires { s.connect(receiver{}); });
        static_assert(requires { test_std::connect(s, receiver{}); });
        test_detail::basic_state state{csender2{}, receiver{}};
        auto                     product{test_detail::connect_all(&state, csender2{}, std::index_sequence<0, 1>{})};
        ASSERT(product.size() == 2);
        test::use(product);
    }
    {
        static_assert(requires { sender3{}.connect(receiver{}); });
        static_assert(requires { test_std::connect(sender3{}, receiver{}); });
        test_detail::basic_state state{sender3{}, receiver{}};
        auto                     product{test_detail::connect_all(&state, sender3{}, std::index_sequence<0, 1, 2>{})};
        ASSERT(product.size() == 3);
        test::use(product);
    }
    {
        using csender3 = const sender3;
        csender3 s{};
        static_assert(requires { s.connect(receiver{}); });
        static_assert(requires { test_std::connect(s, receiver{}); });
        test_detail::basic_state state{csender3{}, receiver{}};
        auto                     product{test_detail::connect_all(&state, csender3{}, std::index_sequence<0, 1, 2>{})};
        ASSERT(product.size() == 3);
        test::use(product);
    }
    {
        static_assert(requires { sender4{}.connect(receiver{}); });
        static_assert(requires { test_std::connect(sender4{}, receiver{}); });
        test_detail::basic_state state{sender4{}, receiver{}};
        auto product{test_detail::connect_all(&state, sender4{}, std::index_sequence<0, 1, 2, 3>{})};
        ASSERT(product.size() == 4);
        test::use(product);
    }
    {
        using csender4 = const sender4;
        csender4 s{};
        static_assert(requires { s.connect(receiver{}); });
        static_assert(requires { test_std::connect(s, receiver{}); });
        test_detail::basic_state state{csender4{}, receiver{}};
        auto product{test_detail::connect_all(&state, csender4{}, std::index_sequence<0, 1, 2, 3>{})};
        ASSERT(product.size() == 4);
        test::use(product);
    }

    //-dk: TODO test connect_all
}

auto test_connect_all_result() -> void {
    {
        test_detail::basic_state state{sender0{}, receiver{}};
        static_assert(
            std::same_as<decltype(test_detail::connect_all(&state, sender0{}, std::index_sequence<0, 1, 2, 3>{})),
                         test_detail::connect_all_result<sender0, receiver>>);
    }
    {
        test_detail::basic_state state{sender1{}, receiver{}};
        static_assert(
            std::same_as<decltype(test_detail::connect_all(&state, sender1{}, std::index_sequence<0, 1, 2, 3>{})),
                         test_detail::connect_all_result<sender1&&, receiver>>);
    }
    {
        test_detail::basic_state state{sender2{}, receiver{}};
        static_assert(
            std::same_as<decltype(test_detail::connect_all(&state, sender2{}, std::index_sequence<0, 1, 2, 3>{})),
                         test_detail::connect_all_result<sender2&&, receiver>>);
    }
    {
        test_detail::basic_state state{sender3{}, receiver{}};
        static_assert(
            std::same_as<decltype(test_detail::connect_all(&state, sender3{}, std::index_sequence<0, 1, 2, 3>{})),
                         test_detail::connect_all_result<sender3&&, receiver>>);
    }
    {
        test_detail::basic_state state{sender4{}, receiver{}};
        static_assert(
            std::same_as<decltype(test_detail::connect_all(&state, sender4{}, std::index_sequence<0, 1, 2, 3>{})),
                         test_detail::connect_all_result<sender4&&, receiver>>);
    }
}

auto test_basic_operation() -> void {
    int                          data{};
    test_detail::basic_operation op{
        sender4{
            tag{}, &data, sender0{tag{}, &data}, sender0{tag{}, &data}, sender0{tag{}, &data}, sender0{tag{}, &data}},
        receiver{}};
    static_assert(test_std::operation_state<decltype(op)>);
    static_assert(requires { typename decltype(op)::tag_t; });
    test_std::start(op);
    ASSERT(data == 4);
}

struct arg {};
struct local_env {};
struct completion_signatures_for_sender {
    using sender_concept = test_std::sender_tag;
    using empty_env_sigs = test_std::completion_signatures<test_std::set_value_t(arg)>;
    using env_sigs       = test_std::completion_signatures<test_std::set_value_t(arg, arg)>;

    template <typename, typename... E>
    static consteval auto get_completion_signatures() {
        if constexpr (sizeof...(E) == 1) {
            if constexpr ((std::same_as<test_std::env<>, E> && ... && true)) {
                return empty_env_sigs{};
            } else if constexpr ((std::same_as<local_env, E> && ... && true)) {
                return env_sigs{};
            }
        }
    }
};

auto test_completion_signatures_for() -> void {
    struct bad_env {};
    static_assert(test_std::sender_in<completion_signatures_for_sender, test_std::env<>>);
    static_assert(test_std::sender_in<completion_signatures_for_sender, local_env>);
    static_assert(not test_std::sender_in<completion_signatures_for_sender, bad_env>);

#if 0
         //-dk:TODO restore completion_signatures_for tests or remove completion_signatures for
         static_assert(std::same_as<
             test_detail::completion_signatures_for<completion_signatures_for_sender, test_std::env<>>,
             completion_signatures_for_sender::empty_env_sigs
         >);
         static_assert(std::same_as<
             test_detail::completion_signatures_for<completion_signatures_for_sender, local_env>,
             completion_signatures_for_sender::env_sigs
         >);
#endif
    static_assert(
        not test_detail::valid_completion_signatures<test_detail::no_completion_signatures_defined_in_sender>);
    static_assert(std::same_as<test_detail::completion_signatures_for<completion_signatures_for_sender, bad_env>,
                               test_detail::no_completion_signatures_defined_in_sender>);
}

struct basic_sender_tag {
    template <typename>
    struct state {
        using operation_state_concept = test_std::operation_state_tag;
        auto start() & noexcept -> void {}
    };
    struct sender {
        using sender_concept        = test_std::sender_tag;
        using completion_signatures = test_std::completion_signatures<>;
        template <typename, typename...>
        static consteval auto get_completion_signatures() -> completion_signatures {
            return {};
        }
        template <test_std::receiver Receiver>
        auto connect(Receiver) noexcept -> state<Receiver> {
            return {};
        }
    };
    auto transform_sender(auto&&...) noexcept { return sender{}; }

    template <typename, typename...>
    static consteval auto get_completion_signatures() -> test_std::completion_signatures<> {
        return {};
    }
};

struct data {};
struct tagged_sender : test_detail::product_type<basic_sender_tag, data, sender0> {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
};
} // namespace
namespace std {
template <>
struct tuple_size<tagged_sender> : ::std::integral_constant<std::size_t, 3> {};
template <::std::size_t I>
struct tuple_element<I, tagged_sender> {
    using type = ::std::decay_t<decltype(::std::declval<tagged_sender>().template get<I>())>;
};
} // namespace std
namespace {
auto test_basic_sender() -> void {
    struct local_env {};

    {
        auto&& [a, b, c] = tagged_sender{basic_sender_tag{}, data{}, sender0{}};
        test::use(a);
        test::use(b);
        test::use(c);
        static_assert(std::same_as<basic_sender_tag, std::remove_cvref_t<decltype(a)>>);
    }

    static_assert(test_std::sender<basic_sender_tag::sender>);
    static_assert(test_std::sender_in<basic_sender_tag::sender>);
    static_assert(test_std::sender_in<basic_sender_tag::sender, local_env>);
    static_assert(test_std::operation_state<basic_sender_tag::state<receiver>>);
    static_assert(test_std::sender<tagged_sender>);
    static_assert(std::same_as<basic_sender_tag, test_std::tag_of_t<tagged_sender>>);
    static_assert(
        std::same_as<basic_sender_tag::sender, decltype(test_std::transform_sender(tagged_sender{}, local_env{}))>);

    using basic_sender = test_detail::basic_sender<basic_sender_tag, data, sender0>;
    static_assert(test_std::sender<basic_sender>);

    basic_sender        bs{basic_sender_tag{}, data{}, sender0{}};
    const basic_sender& cbs{bs};
    test::use(cbs);

    auto&& [tag, data, children] = test_detail::get_sender_data(bs);
    test::use(tag, data, children);
    static_assert(std::same_as<basic_sender_tag, std::remove_cvref_t<decltype(tag)>>);

    static_assert(std::same_as<basic_sender_tag, test_std::tag_of_t<basic_sender>>);
    static_assert(
        std::same_as<basic_sender_tag::sender, decltype(test_std::transform_sender(basic_sender{}, local_env{}))>);
    static_assert(test_std::dependent_sender<sender0>);
    // According to https://eel.is/c++draft/exec#adapt.general-3.5, basic_sender shall be a dependent-sender
    static_assert(test_std::dependent_sender<basic_sender>);
    static_assert(test_std::sender_in<basic_sender, local_env>);
#if 0
         //-dk:TODO restore completion_sigatures_for test
         static_assert(std::same_as<
             basic_sender_tag::sender::completion_signatures,
             test_detail::completion_signatures_for<basic_sender, env>
         >);
         static_assert(std::same_as<
             basic_sender_tag::sender::completion_signatures,
             test_detail::completion_signatures_for<basic_sender, env>
         >);
#endif

    auto ge{test_std::get_env(bs)};
    test::use(ge);
    static_assert(std::same_as<test_detail::fwd_env<sender0::env>, decltype(ge)>);

    auto op{test_std::connect(bs, receiver{})};
    test::use(op);
#if 0
         static_assert(std::same_as<
             basic_sender_tag::sender::completion_signatures,
             decltype(bs.get_completion_signatures(env{}))
         >);
         static_assert(std::same_as<
             basic_sender_tag::sender::completion_signatures,
             decltype(cbs.get_completion_signatures(env{}))
         >);
         static_assert(std::same_as<
             basic_sender_tag::sender::completion_signatures,
             decltype(basic_sender{ basic_sender_tag{}, data{}, sender0 {} }
                 .get_completion_signatures(env{}))
         >);
#endif
    static_assert(std::same_as<std::index_sequence_for<sender0>, basic_sender::indices_for>);
}

template <typename T>
auto test_make_sender() -> void {
    {
        auto sender{test_detail::make_sender(tag{}, {})};
        static_assert(test_std::sender<decltype(sender)>);
    }
    {
        auto sender{test_detail::make_sender(tag{}, int{17})};
        static_assert(test_std::sender<decltype(sender)>);
        static_assert(std::same_as<test_detail::basic_sender<tag, int>, decltype(sender)>);
    }
    {
        static_assert(not requires { test_detail::make_sender(tag{}, int{17}, T()); });
    }
    {
        auto sender{test_detail::make_sender(tag{}, int{17}, sender0{})};
        static_assert(test_std::sender<decltype(sender)>);
        static_assert(std::same_as<test_detail::basic_sender<tag, int, sender0>, decltype(sender)>);
    }
}

template <typename... T>
struct data_sender : test_detail::product_type<T...> {};
auto test_data_type() -> void {
    static_assert(std::same_as<int&&, test_detail::data_type<data_sender<bool, int, int, double>>>);
    static_assert(std::same_as<int&, test_detail::data_type<data_sender<bool, int, int, double>&>>);
    static_assert(std::same_as<const int&, test_detail::data_type<const data_sender<bool, int, int, double>&>>);
}

template <typename... T>
struct child_sender : test_detail::product_type<T...> {};
auto test_child_type() -> void {
    static_assert(std::same_as<int&&, test_detail::child_type<child_sender<bool, char, int, double>>>);
    static_assert(std::same_as<int&, test_detail::child_type<child_sender<bool, char, int, double>&>>);
    static_assert(std::same_as<const int&, test_detail::child_type<const child_sender<bool, char, int, double>&>>);
    static_assert(std::same_as<int&&, test_detail::child_type<child_sender<bool, char, int, double>, 0>>);
    static_assert(std::same_as<double&&, test_detail::child_type<child_sender<bool, char, int, double>, 1>>);
}

auto test_value_signature() -> void {
    static_assert(std::same_as<test_std::set_value_t(), test_detail::value_signature_t<>>);
    static_assert(std::same_as<test_std::set_value_t(), test_detail::value_signature_t<void>>);
    static_assert(std::same_as<test_std::set_value_t(), test_detail::value_signature_t<const void>>);
    static_assert(std::same_as<test_std::set_value_t(), test_detail::value_signature_t<volatile void>>);
    static_assert(std::same_as<test_std::set_value_t(), test_detail::value_signature_t<const volatile void>>);
    static_assert(std::same_as<test_std::set_value_t(int), test_detail::value_signature_t<int>>);
    static_assert(std::same_as<test_std::set_value_t(int, int&), test_detail::value_signature_t<int, int&>>);

    static_assert(std::same_as<test_detail::set_value_sig_t<void>, test_detail::value_signature_t<void>>);
    static_assert(std::same_as<test_detail::set_value_sig_t<int>, test_detail::value_signature_t<int>>);
}

auto test_overload_set() -> void {
    static_assert(requires { test_detail::overload_set{}; });

    static_assert(requires { test_detail::overload_set([]() {}); });
    static_assert(requires { test_detail::overload_set{[]() {}}(); });

    static_assert(requires { test_detail::overload_set([]() {}, [](int) {}); });
    static_assert(requires { test_detail::overload_set{[]() {}, [](int) {}}; });
    static_assert(requires { test_detail::overload_set{[]() {}, [](int) {}}(); });

    static_assert(requires { test_detail::overload_set([](auto) {}, [](int) {}); });
    static_assert(requires { test_detail::overload_set([](auto) {}, [](int) {})(0); });
    static_assert(requires { test_detail::overload_set{[](auto) {}, [](int) {}}(0); });
    static_assert(requires { test_detail::overload_set{[](auto) {}, [](int) {}}(0L); });
    static_assert(test_detail::overload_set{[](auto) { return 1; }, [](int) { return 2; }}(0L) == 1);
    static_assert(test_detail::overload_set{[](auto) { return 1; }, [](int) { return 2; }}(0) == 2);
}

auto test_not_a_sender() -> void {
    static_assert(test_std::sender<beman::execution::detail::not_a_sender>);
    static_assert(!test_std::sender_in<beman::execution::detail::not_a_sender, test_std::env<>>);
#ifdef BEMAN_EXECUTION_HAS_CONSTEXPR_EXCEPTIONS
    static_assert(!test_std::dependent_sender<beman::execution::detail::not_a_sender>);
#endif
}

auto test_not_a_scheduler() -> void {
    static_assert(test_std::scheduler<beman::execution::detail::not_a_scheduler>);
    static_assert(
        test_std::sender<decltype(::beman::execution::schedule(beman::execution::detail::not_a_scheduler()))>);
    static_assert(
        !test_std::sender_in<decltype(::beman::execution::schedule(beman::execution::detail::not_a_scheduler())),
                             test_std::env<>>);
}

auto test_call_with_default() -> void {
    static_assert(requires { test_detail::call_with_default([]() { return true; }, 42); });
    static_assert(std::same_as<decltype(test_detail::call_with_default([]() { return true; }, 42)), bool>);
    static_assert(std::same_as<decltype(test_detail::call_with_default([](bool v) { return v; }, 42)), int>);
    ASSERT(test_detail::call_with_default([](bool v) { return v; }, 42) == 42);
    static_assert(std::same_as<decltype(test_detail::call_with_default([](bool v) { return v; }, 42), true), bool>);
    ASSERT(test_detail::call_with_default([](bool v) { return v; }, 42, true) == true);
    ASSERT(test_detail::call_with_default([](bool v) { return v; }, 42, false) == false);

    static_assert(noexcept(test_detail::call_with_default([](bool v) { return v; }, 42)) == true);
    static_assert(noexcept(test_detail::call_with_default([](bool v) { return v; }, 42, true)) == false);
    static_assert(noexcept(test_detail::call_with_default([](bool v) noexcept { return v; }, 42, true)) == true);
}

template <typename... Sigs>
concept test_decay_copyable = requires {
    typename std::integral_constant<
        bool,
        (test_detail::decay_copyable_result_datums(test_std::completion_signatures<Sigs...>{}), true)>;
};

auto test_decay_copyable_result_datums() -> void {
    static_assert(test_decay_copyable<>);
    static_assert(test_decay_copyable<test_std::set_value_t()>);
    static_assert(test_decay_copyable<test_std::set_value_t(int)>);
    static_assert(test_decay_copyable<test_std::set_value_t(int, int)>);
    static_assert(test_decay_copyable<test_std::set_error_t(int)>);
    static_assert(test_decay_copyable<test_std::set_stopped_t()>);

    static_assert(test_decay_copyable<test_std::set_value_t(const std::unique_ptr<int>)>);
    static_assert(test_decay_copyable<test_std::set_value_t(std::unique_ptr<int>)>);
    static_assert(test_decay_copyable<test_std::set_value_t(std::unique_ptr<int>&&)>);
    static_assert(!test_decay_copyable<test_std::set_value_t(std::unique_ptr<int>&)>);
    static_assert(!test_decay_copyable<test_std::set_value_t(const std::unique_ptr<int>&)>);

    static_assert(test_decay_copyable<test_std::set_error_t(const std::unique_ptr<int>)>);
    static_assert(test_decay_copyable<test_std::set_error_t(std::unique_ptr<int>)>);
    static_assert(test_decay_copyable<test_std::set_error_t(std::unique_ptr<int>&&)>);
    static_assert(!test_decay_copyable<test_std::set_error_t(std::unique_ptr<int>&)>);
    static_assert(!test_decay_copyable<test_std::set_error_t(const std::unique_ptr<int>&)>);

    static_assert(!test_decay_copyable<test_std::set_value_t(int, std::unique_ptr<int>&)>);
    static_assert(!test_decay_copyable<test_std::set_value_t(std::unique_ptr<int>&, int)>);
    static_assert(!test_decay_copyable<test_std::set_value_t(int, std::unique_ptr<int>&, int)>);

    static_assert(!test_decay_copyable<test_std::set_value_t(), test_std::set_value_t(std::unique_ptr<int>&)>);
    static_assert(!test_decay_copyable<test_std::set_value_t(std::unique_ptr<int>&), test_std::set_value_t()>);
    static_assert(!test_decay_copyable<test_std::set_value_t(),
                                       test_std::set_value_t(std::unique_ptr<int>&),
                                       test_std::set_value_t()>);
}

template <int>
struct dom {};

auto test_common_domain() -> void {
    static_assert(std::same_as<decltype(test_detail::common_domain(dom<1>{})), dom<1>>);
    static_assert(std::same_as<decltype(test_detail::common_domain(dom<1>{}, dom<1>{})), dom<1>>);
    static_assert(std::same_as<decltype(test_detail::common_domain(dom<1>{}, dom<2>{})),
                               test_std::indeterminate_domain<dom<1>, dom<2>>>);
    static_assert(std::same_as<decltype(test_detail::common_domain(dom<1>{}, dom<1>{}, dom<2>{})),
                               test_std::indeterminate_domain<dom<1>, dom<2>>>);
}

auto test_emplace_from() -> void {
    static_assert(std::same_as<int, typename decltype(test_detail::emplace_from{[]() { return 0; }})::type>);

    static_assert(!noexcept(test_detail::emplace_from{[]() { return 0; }}()));
    static_assert(noexcept(test_detail::emplace_from{[]() noexcept { return 0; }}()));
    static_assert(!noexcept(int(test_detail::emplace_from{[]() { return 0; }})));
    static_assert(noexcept(int(test_detail::emplace_from{[]() noexcept { return 0; }})));

    int value{42};
    ASSERT(value == test_detail::emplace_from{[value]() { return value; }}());
    ASSERT(value == test_detail::emplace_from{[value]() noexcept { return value; }}());
    ASSERT(value == static_cast<int>(test_detail::emplace_from{[value]() { return value; }}));
    ASSERT(value == static_cast<int>(test_detail::emplace_from{[value]() noexcept { return value; }}));
}

auto test_on_stop_request() -> void {
    test_std::inplace_stop_source   source;
    bool                            flag{};
    test_std::inplace_stop_callback callback{source.get_token(), [&flag]() { flag = true; }};

    test_detail::on_stop_request on_stop{source};
    static_assert(noexcept(on_stop()));
    ASSERT(!flag);
    ASSERT(!source.stop_requested());
    on_stop();
    ASSERT(flag);
    ASSERT(source.stop_requested());
}

struct aaf_alloc {
    using value_type = int;
    int id{};
    aaf_alloc() = default;
    explicit aaf_alloc(int i) : id(i) {}
    auto allocate(std::size_t n) -> int* { return std::allocator<int>().allocate(n); }
    auto deallocate(int* p, std::size_t n) -> void { std::allocator<int>().deallocate(p, n); }
    auto operator==(const aaf_alloc&) const -> bool = default;
};

struct aaf_aware {
    using allocator_type = aaf_alloc;
    int  alloc_id{-1};
    bool moved{false};
    aaf_aware()                 = default;
    aaf_aware(const aaf_aware&) = default;
    aaf_aware(aaf_aware&&)      = default;
    aaf_aware(std::allocator_arg_t, const aaf_alloc& a, const aaf_aware&) : alloc_id(a.id), moved(false) {}
    aaf_aware(std::allocator_arg_t, const aaf_alloc& a, aaf_aware&&) : alloc_id(a.id), moved(true) {}
};

struct aaf_no_alloc_context {
    auto get_env() const noexcept -> test_std::env<> { return {}; }
};
struct aaf_alloc_context {
    aaf_alloc alloc{17};
    auto      get_env() const noexcept { return test_std::prop{test_std::get_allocator, this->alloc}; }
};

auto test_allocator_aware_forward() -> void {
    // without an allocator the object is forwarded: no copy, same value category
    {
        aaf_aware obj;
        static_assert(
            std::same_as<aaf_aware&, decltype(test_detail::allocator_aware_forward(obj, aaf_no_alloc_context{}))>);
        static_assert(
            std::same_as<aaf_aware&&,
                         decltype(test_detail::allocator_aware_forward(aaf_aware{}, aaf_no_alloc_context{}))>);
        static_assert(
            std::same_as<const aaf_aware&,
                         decltype(test_detail::allocator_aware_forward(std::as_const(obj), aaf_no_alloc_context{}))>);
        assert(&test_detail::allocator_aware_forward(obj, aaf_no_alloc_context{}) == &obj);
    }
    // with an allocator a new object is created, using the allocator where applicable
    {
        int i{42};
        static_assert(std::same_as<int, decltype(test_detail::allocator_aware_forward(i, aaf_alloc_context{}))>);
        assert(test_detail::allocator_aware_forward(i, aaf_alloc_context{}) == 42);

        aaf_aware obj;
        static_assert(
            std::same_as<aaf_aware, decltype(test_detail::allocator_aware_forward(obj, aaf_alloc_context{}))>);
        auto copied{test_detail::allocator_aware_forward(obj, aaf_alloc_context{})};
        assert(copied.alloc_id == 17 && !copied.moved);
        // NOLINTBEGIN(performance-move-const-arg)
        auto moved{test_detail::allocator_aware_forward(std::move(obj), aaf_alloc_context{})};
        // NOLINTEND(performance-move-const-arg)
        assert(moved.alloc_id == 17 && moved.moved);
    }
    // product types pass the allocator to their elements
    {
        using product = test_detail::product_type<aaf_aware, int, aaf_aware>;
        product p{aaf_aware{}, 5, aaf_aware{}};
        static_assert(
            std::same_as<product&, decltype(test_detail::allocator_aware_forward(p, aaf_no_alloc_context{}))>);
        static_assert(std::same_as<product, decltype(test_detail::allocator_aware_forward(p, aaf_alloc_context{}))>);
        auto copied{test_detail::allocator_aware_forward(p, aaf_alloc_context{})};
        assert(copied.template get<0>().alloc_id == 17 && !copied.template get<0>().moved);
        assert(copied.template get<1>() == 5);
        assert(copied.template get<2>().alloc_id == 17);
        // NOLINTBEGIN(performance-move-const-arg)
        auto moved{test_detail::allocator_aware_forward(std::move(p), aaf_alloc_context{})};
        // NOLINTEND(performance-move-const-arg)
        assert(moved.template get<0>().alloc_id == 17 && moved.template get<0>().moved);
        assert(moved.template get<2>().moved);
    }
}

struct connect_with_receiver {
    using receiver_concept = test_std::receiver_tag;
};

template <typename Tag, bool Expect>
auto test_basic_sender_connect_with() -> void {
    using sender = test_detail::basic_sender<Tag, int>;
    using type   = typename connect_with_receiver::receiver_concept;
    static_assert(std::same_as<type, test_std::receiver_tag>);
    static_assert(test_std::sender<sender>);
    static_assert(test_std::receiver<connect_with_receiver>);

    static_assert(Expect == requires {
        { Tag::impls_for::connect };
    });

    [[maybe_unused]] auto state{test_std::connect(sender{}, connect_with_receiver{})};
    static_assert(Expect == std::same_as<decltype(state), typename Tag::state>);
}

struct basic_sender_connect_default_tag {
    struct state {};
};
struct basic_sender_connect_custom_tag {
    struct state {
        using operation_state_concept = test_std::operation_state_tag;
        auto start() noexcept -> void {}
    };
    struct impls_for {
        static constexpr auto connect{[](auto&&, auto&&) -> state { return {}; }};
    };
};

auto test_basic_sender_connect() -> void {
    test_basic_sender_connect_with<basic_sender_connect_default_tag, false>();
    test_basic_sender_connect_with<basic_sender_connect_custom_tag, true>();
}
} // namespace

TEST(exec_snd_expos) {
    test_fwd_env();
    test_make_env();
    test_join_env();
    test_sched_env();
    test_completion_domain();
    test_compl_domain();
    test_query_with_default();
    test_get_domain_early();
    test_get_domain_late();
    test_default_impls();
    test_impls_for();
    test_state_type();
    test_basic_state();
    test_indices_for();
    test_valid_specialization();
    test_env_type();
    test_basic_receiver<int>();
    test_completion_tag();
    test_product_type();
    test_connect_all();
    test_connect_all_result();
    test_basic_operation();
    test_completion_signatures_for();
    test_basic_sender();
    test_make_sender<int>();
    test_data_type();
    test_child_type();
    test_value_signature();
    test_overload_set();
    test_not_a_sender();
    test_not_a_scheduler();
    test_call_with_default();
    test_decay_copyable_result_datums();
    test_common_domain();
    test_emplace_from();
    test_on_stop_request();
    test_allocator_aware_forward();
    test_basic_sender_connect();
}
