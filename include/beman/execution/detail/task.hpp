// include/beman/execution/detail/task.hpp                              -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_TASK
#define INCLUDED_BEMAN_EXECUTION_DETAIL_TASK

#include <cassert>
#include <cstdint>
#include <cstring>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <coroutine>
#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <system_error>
#include <type_traits>
#include <utility>
#include <variant>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.affine;
import beman.execution.detail.as_awaitable;
import beman.execution.detail.completion_signatures;
import beman.execution.detail.connect;
import beman.execution.detail.connect_result_t;
import beman.execution.detail.decayed_same_as;
import beman.execution.detail.env;
import beman.execution.detail.env_of_t;
import beman.execution.detail.forwarding_query;
import beman.execution.detail.get_allocator;
import beman.execution.detail.get_env;
import beman.execution.detail.get_scheduler;
import beman.execution.detail.get_scheduler_allocator;
import beman.execution.detail.get_start_scheduler;
import beman.execution.detail.get_stop_token;
import beman.execution.detail.inline_scheduler;
import beman.execution.detail.inplace_stop_source;
import beman.execution.detail.meta.bind;
import beman.execution.detail.meta.combine;
import beman.execution.detail.meta.contains;
import beman.execution.detail.meta.filter;
import beman.execution.detail.meta.index;
import beman.execution.detail.meta.size;
import beman.execution.detail.meta.to;
import beman.execution.detail.operation_state;
import beman.execution.detail.receiver;
import beman.execution.detail.schedule;
import beman.execution.detail.schedule_result_t;
import beman.execution.detail.scheduler;
import beman.execution.detail.sender;
import beman.execution.detail.set_error;
import beman.execution.detail.set_stopped;
import beman.execution.detail.set_value;
import beman.execution.detail.simple_allocator;
import beman.execution.detail.start;
import beman.execution.detail.stoppable_source;
import beman.execution.detail.stop_propagator;
import beman.execution.detail.stop_token_of_t;
import beman.execution.detail.sub_visit;
import beman.execution.detail.task_scheduler;
import beman.execution.detail.type_list;
import beman.execution.detail.with_error;
import beman.execution.detail.unit;
import beman.execution.detail.unreachable;
import beman.execution.detail.value_signature;
#else
#include <beman/execution/detail/affine.hpp>
#include <beman/execution/detail/as_awaitable.hpp>
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/connect.hpp>
#include <beman/execution/detail/connect_result_t.hpp>
#include <beman/execution/detail/decayed_same_as.hpp>
#include <beman/execution/detail/env.hpp>
#include <beman/execution/detail/env_of_t.hpp>
#include <beman/execution/detail/forwarding_query.hpp>
#include <beman/execution/detail/get_allocator.hpp>
#include <beman/execution/detail/get_env.hpp>
#include <beman/execution/detail/get_scheduler.hpp>
#include <beman/execution/detail/get_scheduler_allocator.hpp>
#include <beman/execution/detail/get_start_scheduler.hpp>
#include <beman/execution/detail/get_stop_token.hpp>
#include <beman/execution/detail/inline_scheduler.hpp>
#include <beman/execution/detail/inplace_stop_source.hpp>
#include <beman/execution/detail/meta_bind.hpp>
#include <beman/execution/detail/meta_combine.hpp>
#include <beman/execution/detail/meta_contains.hpp>
#include <beman/execution/detail/meta_filter.hpp>
#include <beman/execution/detail/meta_index.hpp>
#include <beman/execution/detail/meta_size.hpp>
#include <beman/execution/detail/meta_to.hpp>
#include <beman/execution/detail/operation_state.hpp>
#include <beman/execution/detail/receiver.hpp>
#include <beman/execution/detail/schedule.hpp>
#include <beman/execution/detail/schedule_result_t.hpp>
#include <beman/execution/detail/scheduler.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/set_error.hpp>
#include <beman/execution/detail/set_stopped.hpp>
#include <beman/execution/detail/set_value.hpp>
#include <beman/execution/detail/simple_allocator.hpp>
#include <beman/execution/detail/start.hpp>
#include <beman/execution/detail/stoppable_source.hpp>
#include <beman/execution/detail/stop_propagator.hpp>
#include <beman/execution/detail/stop_token_of_t.hpp>
#include <beman/execution/detail/sub_visit.hpp>
#include <beman/execution/detail/task_scheduler.hpp>
#include <beman/execution/detail/type_list.hpp>
#include <beman/execution/detail/with_error.hpp>
#include <beman/execution/detail/unit.hpp>
#include <beman/execution/detail/unreachable.hpp>
#include <beman/execution/detail/value_signature.hpp>
#endif

// ----------------------------------------------------------------------------
namespace beman::execution {
template <typename Value = void, typename Environment = ::beman::execution::env<>>
class task;
}

namespace beman::execution::detail::task {
template <typename Promise>
class handle {
  private:
    struct deleter {
        auto operator()(Promise* p) noexcept -> void {
            if (p) {
                ::std::coroutine_handle<Promise>::from_promise(*p).destroy();
            }
        }
    };
    ::std::unique_ptr<Promise, deleter> h;

  public:
    explicit handle(Promise* promise) noexcept : h(promise) {}

    auto reset() noexcept -> void { this->h.reset(); }

    auto release() noexcept -> ::std::coroutine_handle<Promise> {
        return ::std::coroutine_handle<Promise>::from_promise(*this->h.release());
    }

    auto get() const noexcept -> ::std::coroutine_handle<Promise> {
        if (this->h) {
            return ::std::coroutine_handle<Promise>::from_promise(*this->h);
        } else {
            return {};
        }
    }

    auto promise() const noexcept -> Promise* { return this->h.get(); }

    auto get_env() const noexcept { return ::beman::execution::get_env(*this->h); }
};

struct co_memory {
    struct default_align_t {
        alignas(__STDCPP_DEFAULT_NEW_ALIGNMENT__)::std::byte _[__STDCPP_DEFAULT_NEW_ALIGNMENT__];
    };

    static constexpr auto ceiling_division(::std::uintptr_t n, ::std::uintptr_t m) noexcept -> ::std::uintptr_t {
        assert(m != 0);
        return (n + m - 1) / m;
    }

    static constexpr auto ceiling_align(::std::uintptr_t n, ::std::uintptr_t m) noexcept -> ::std::uintptr_t {
        assert(m != 0);
        return ceiling_division(n, m) * m;
    }

    static auto align_address(::std::size_t alignment, void* ptr, ::std::size_t least_offset) noexcept -> void* {
        auto least = reinterpret_cast<::std::uintptr_t>(static_cast<::std::byte*>(ptr) + least_offset);
        return reinterpret_cast<void*>(ceiling_align(least, alignment)); // NOLINT(performance-no-int-to-ptr)
    };

    using dealloc_fn_t = void (*)(default_align_t*, ::std::size_t) noexcept;

    template <typename Alloc>
    static auto allocate(Alloc alloc, ::std::size_t n) -> void* {
        using alloc_t      = typename ::std::allocator_traits<Alloc>::template rebind_alloc<default_align_t>;
        using alloc_traits = ::std::allocator_traits<alloc_t>;
        alloc_t allocator_(::std::move(alloc));
        if constexpr (::std::default_initializable<Alloc> and
                      alloc_traits::is_always_equal::value) { // for stateless-allocator
            /*
             * layout:
             *  +-----------------+-----------------------+------------------+
             *  | coroutine state | deallocating function | possible padding |
             *  +-----------------+-----------------------+------------------+
             *           |                   |
             *      `n` bytes    `sizeof(dealloc_fn_t)` bytes
             */
            auto offset_of_dealloc_fn = n;
            n += sizeof(dealloc_fn_t);
            void*        result     = alloc_traits::allocate(allocator_, ceiling_division(n, sizeof(default_align_t)));
            dealloc_fn_t dealloc_fn = +[](default_align_t* ptr, ::std::size_t co_state_size) noexcept {
                auto    length = co_state_size + sizeof(dealloc_fn_t);
                alloc_t alloc_(Alloc{});
                alloc_traits::deallocate(alloc_, ptr, ceiling_division(length, alignof(default_align_t)));
            };
            ::std::memcpy(static_cast<::std::byte*>(result) + offset_of_dealloc_fn,
                          static_cast<const void*>(&dealloc_fn),
                          sizeof(dealloc_fn_t));
            return result;
        } else {
            /*
             * layout:
             *  +-----------------+-----------------------+------------------+-----------+------------------+
             *  | coroutine state | deallocating function | possible padding | allocator | possible padding |
             *  +-----------------+-----------------------+------------------+-----------+------------------+
             *           |                   |                                     |
             *      `n` bytes    `sizeof(dealloc_fn_t)` bytes           `sizeof(alloc_t)` bytes
             */
            static constexpr ::std::size_t max_alignment = (::std::max)(alignof(alloc_t), alignof(default_align_t));
            auto                           offset_of_dealloc_fn = n;
            n += sizeof(dealloc_fn_t);
            void* result = alloc_traits::allocate(
                allocator_, (n + sizeof(alloc_t) + max_alignment - 1) / alignof(default_align_t));
            dealloc_fn_t dealloc_fn = +[](default_align_t* ptr, ::std::size_t co_state_size) noexcept {
                auto length     = co_state_size + sizeof(dealloc_fn_t);
                auto alloc_ptr_ = ::std::launder(static_cast<alloc_t*>(align_address(alignof(alloc_t), ptr, length)));
                alloc_t alloc_  = ::std::move(*alloc_ptr_);
                ::std::destroy_at(alloc_ptr_);
                alloc_traits::deallocate(
                    alloc_, ptr, (length + sizeof(alloc_t) + max_alignment - 1) / alignof(default_align_t));
            };
            ::std::memcpy(static_cast<::std::byte*>(result) + offset_of_dealloc_fn,
                          static_cast<const void*>(&dealloc_fn),
                          sizeof(dealloc_fn_t));
            void(::std::construct_at(static_cast<alloc_t*>(align_address(alignof(alloc_t), result, n)),
                                     ::std::move(allocator_)));
            return result;
        }
    }

    static auto deallocate(void* ptr, ::std::size_t n) noexcept -> void {
        dealloc_fn_t dealloc_fn = nullptr;
        ::std::memcpy(static_cast<void*>(&dealloc_fn), static_cast<::std::byte*>(ptr) + n, sizeof(dealloc_fn_t));
        dealloc_fn(static_cast<default_align_t*>(ptr), n);
    }
};

template <typename Alloc>
struct allocator_support {
    auto operator new(::std::size_t n) -> void* {
        static_assert(::std::default_initializable<Alloc>);
        return co_memory::allocate(Alloc(), n);
    }

    template <typename OtherAlloc, typename... Args>
    auto operator new(::std::size_t n, ::std::allocator_arg_t, const OtherAlloc& other_alloc, const Args&...)
        -> void* {
        static_assert(::beman::execution::detail::simple_allocator<OtherAlloc>);
        return co_memory::allocate(other_alloc, n);
    }

    template <typename This, typename OtherAlloc, typename... Args>
    auto
    operator new(::std::size_t n, const This&, ::std::allocator_arg_t, const OtherAlloc& other_alloc, const Args&...)
        -> void* {
        static_assert(::beman::execution::detail::simple_allocator<OtherAlloc>);
        return co_memory::allocate(other_alloc, n);
    }

    auto operator delete(void* ptr, ::std::size_t n) noexcept -> void { co_memory::deallocate(ptr, n); }
};

template <typename>
struct allocator_of {
    using type = ::std::allocator<::std::byte>;
};
template <typename Context>
    requires requires { typename Context::allocator_type; }
struct allocator_of<Context> {
    using alloc_t = typename Context::allocator_type;
    static_assert(::beman::execution::detail::simple_allocator<alloc_t>,
                  "The type alias allocator_type needs to refer to an allocator");
    using type = ::std::allocator_traits<alloc_t>::template rebind_alloc<::std::byte>;
};
template <typename Context>
using allocator_of_t = typename allocator_of<Context>::type;

template <typename>
struct error_types_of {
    using type = ::beman::execution::completion_signatures<::beman::execution::set_error_t(::std::exception_ptr)>;
};
template <typename Context>
    requires requires { typename Context::error_types; }
struct error_types_of<Context> {
    using type = typename Context::error_types;
};
template <typename Context>
using error_types_of_t = typename error_types_of<Context>::type;

template <typename>
struct has_exception_signature;

template <typename... Sigs>
struct has_exception_signature<::beman::execution::completion_signatures<Sigs...>>
    : ::std::bool_constant<
          ::beman::execution::detail::meta::contains<::beman::execution::set_error_t(::std::exception_ptr), Sigs...>> {
};

template <typename>
struct start_scheduler_of {
    using type = ::beman::execution::task_scheduler;
};
template <typename Context>
    requires requires { typename Context::start_scheduler_type; }
struct start_scheduler_of<Context> {
    using type = typename Context::start_scheduler_type;
    static_assert(::beman::execution::scheduler<type>,
                  "The type alias start_scheduler_type needs to refer to a scheduler");
};
template <typename Context>
using start_scheduler_of_t = typename start_scheduler_of<Context>::type;

template <typename>
struct stop_source_of {
    using type = ::beman::execution::inplace_stop_source;
};
template <typename Context>
    requires requires { typename Context::stop_source_type; }
struct stop_source_of<Context> {
    using type = typename Context::stop_source_type;
    static_assert(::beman::execution::detail::stoppable_source<type>,
                  "The type alias stop_source_type needs to refer to a stoppable-source");
};
template <typename Context>
using stop_source_of_t = typename stop_source_of<Context>::type;

template <typename Value, typename... Errors>
class async_result {
  private:
    using no_void    = ::std::conditional_t<::std::same_as<Value, void>, ::beman::execution::detail::unit, Value>;
    using value_type = ::std::conditional_t<::std::is_lvalue_reference_v<Value>,
                                            ::std::reference_wrapper<::std::remove_reference_t<no_void>>,
                                            no_void>;

  public:
    template <typename T>
    auto set_value(T&& value) -> void {
        this->result.template emplace<1uz>(::std::forward<T>(value));
    }

    template <typename E>
    auto set_error(E&& error) -> void {
        using supported_errors = ::beman::execution::detail::type_list<Errors...>;
        using matched          = ::beman::execution::detail::meta::
            filter<::beman::execution::detail::meta::bind<::std::is_convertible, E>::template front, supported_errors>;

        static constexpr ::std::size_t matched_count = ::beman::execution::detail::meta::size_v<matched>;
        static_assert(matched_count == 1uz, "`E` shall be convertible to exactly one of `Errors`.");

        using matched_type = ::beman::execution::detail::meta::to<::std::type_identity_t, matched>;
        static constexpr ::std::size_t index =
            ::beman::execution::detail::meta::index_v<supported_errors, matched_type>;
        this->result.template emplace<2uz + index>(::std::forward<E>(error));
    }

    auto no_completion_set() const noexcept -> bool { return this->result.index() == 0uz; }

    template <::beman::execution::receiver Receiver>
    auto result_complete(Receiver rcvr) noexcept -> void {
        switch (this->result.index()) {
        case 0:
            ::beman::execution::set_stopped(::std::move(rcvr));
            break;
        case 1:
            if constexpr (::std::same_as<Value, void>) {
                ::beman::execution::set_value(::std::move(rcvr));
            } else {
                ::beman::execution::set_value(::std::move(rcvr), static_cast<Value&&>(::std::get<1uz>(this->result)));
            }
            break;
        default:
            if constexpr (0uz < sizeof...(Errors)) {
                ::beman::execution::detail::sub_visit<2uz>(
                    [&rcvr](auto& error) { ::beman::execution::set_error(::std::move(rcvr), ::std::move(error)); },
                    this->result);
            } else {
                ::beman::execution::detail::unreachable();
            }
            break;
        }
    }

    auto result_resume() noexcept(sizeof...(Errors) == 0uz) -> Value {
        switch (this->result.index()) {
        case 0:
            ::beman::execution::detail::unreachable();
            break;
        case 1:
            if constexpr (::std::same_as<Value, void>) {
                return;
            } else {
                return static_cast<Value&&>(::std::get<1uz>(this->result));
            }
        default:
            if constexpr (0uz < sizeof...(Errors)) {
                ::beman::execution::detail::sub_visit<2uz>(
                    []<typename E>(E& error) {
                        if constexpr (::std::same_as<::std::remove_cvref_t<E>, ::std::exception_ptr>) {
                            BEMAN_EXECUTION_RETHROW(::std::move(error));
                        } else if constexpr (::std::same_as<::std::remove_cvref_t<E>, ::std::error_code>) {
                            BEMAN_EXECUTION_THROW(::std::system_error{::std::move(error)});
                        } else {
                            BEMAN_EXECUTION_THROW(::std::move(error));
                        }
                    },
                    this->result);
            }
            ::beman::execution::detail::unreachable();
            break;
        }
    }

  private:
    ::std::variant<::std::monostate, value_type, Errors...> result;
};

template <typename, typename>
struct select_result_type;

template <typename Value, typename... Errors>
struct select_result_type<Value,
                          ::beman::execution::completion_signatures<::beman::execution::set_error_t(Errors)...>> {
    using type = async_result<Value, ::std::remove_cvref_t<Errors>...>;
};

template <typename Value>
struct select_result_type<Value, ::beman::execution::completion_signatures<>> {
    using type = async_result<Value>;
};

template <typename Value, typename ErrorTypes>
using result_type = select_result_type<Value, ErrorTypes>::type;

template <typename, typename>
struct own_env {
    using type = ::beman::execution::env<>;
};

template <typename Environment, typename RcvrEnv>
    requires requires { typename Environment::template env_type<RcvrEnv>; }
struct own_env<Environment, RcvrEnv> {
    using type = Environment::template env_type<RcvrEnv>;
};

template <typename Environment, typename RcvrEnv>
struct env_holder {
    using own_env_t = typename own_env<Environment, RcvrEnv>::type;

    static auto make_own_env(const RcvrEnv& rcvr_env) -> own_env_t {
        if constexpr (::std::constructible_from<own_env_t, const RcvrEnv&>) {
            return own_env_t(rcvr_env);
        } else {
            return own_env_t();
        }
    }

    static auto make_environment(const RcvrEnv& rcvr_env, const own_env_t& own_env) -> Environment {
        if constexpr (::std::constructible_from<Environment, const own_env_t&>) {
            return Environment(own_env);
        } else if constexpr (::std::constructible_from<Environment, const RcvrEnv&>) {
            return Environment(rcvr_env);
        } else {
            return Environment();
        }
    }

    explicit env_holder(const RcvrEnv& rcvr_env)
        : own_env(env_holder::make_own_env(rcvr_env)), environment(env_holder::make_environment(rcvr_env, own_env)) {}

    own_env_t   own_env;
    Environment environment;
};

template <typename Sched, typename Env>
auto make_sched(const Env& env) -> Sched {
    if constexpr (requires {
                      { ::beman::execution::get_start_scheduler(env) } -> ::std::same_as<Sched>;
                  }) {
        return ::beman::execution::get_start_scheduler(env);
    } else if constexpr (requires {
                             Sched(::beman::execution::get_start_scheduler(env),
                                   ::beman::execution::get_scheduler_allocator(env));
                         }) {
        return Sched(::beman::execution::get_start_scheduler(env), ::beman::execution::get_scheduler_allocator(env));
    } else if constexpr (requires { Sched(::beman::execution::get_start_scheduler(env)); }) {
        return Sched(::beman::execution::get_start_scheduler(env));
    } else if constexpr (requires { Sched(::beman::execution::get_scheduler_allocator(env)); }) {
        return Sched(::beman::execution::get_scheduler_allocator(env));
    } else if constexpr (::std::default_initializable<Sched>) {
        return Sched();
    } else {
        static_assert(false,
                      "`Env` should provide `get_start_scheduler` and/or `get_scheduler_allocator`; otherwise, "
                      "`Sched` should be "
                      "default-initializable.");
        ::beman::execution::detail::unreachable();
    }
}

struct resume_receiver {
    using receiver_concept = ::beman::execution::receiver_tag;

    auto set_value() noexcept -> void { this->handle.resume(); }

    ::std::coroutine_handle<> handle;
};

template <typename TaskSch>
struct indirect_starter {
    using op_state_t =
        ::beman::execution::connect_result_t<::beman::execution::schedule_result_t<TaskSch>, resume_receiver>;

    indirect_starter(TaskSch sched, ::std::coroutine_handle<> handle)
        : op_state(::beman::execution::connect(::beman::execution::schedule(::std::move(sched)),
                                               resume_receiver{handle})) {}

    auto start_coro(::std::coroutine_handle<>) noexcept -> ::std::coroutine_handle<> {
        ::beman::execution::start(this->op_state);
        return ::std::noop_coroutine();
    }

    op_state_t op_state;
};

template <typename TaskSch>
struct direct_starter {
    direct_starter(const TaskSch&, ::std::coroutine_handle<>) noexcept {}

    static auto start_coro(::std::coroutine_handle<> coro) noexcept -> ::std::coroutine_handle<> { return coro; }
};

template <typename TaskSch, typename>
struct select_starter {
    using type = indirect_starter<TaskSch>;
};

template <typename TaskSch, typename Env>
    requires ::std::invocable<::beman::execution::get_start_scheduler_t, Env>
struct select_starter<TaskSch, Env> {
    using env_sch_t                     = ::std::invoke_result_t<::beman::execution::get_start_scheduler_t, Env>;
    static constexpr bool no_scheduling = ::std::same_as<TaskSch, ::std::remove_cvref_t<env_sch_t>> ||
                                          ::std::same_as<TaskSch, ::beman::execution::inline_scheduler> ||
                                          ::std::same_as<TaskSch, ::beman::execution::task_scheduler>;
    using type = ::std::conditional_t<no_scheduling, direct_starter<TaskSch>, indirect_starter<TaskSch>>;
};

template <typename TaskSch, typename Env>
using starter = typename select_starter<TaskSch, Env>::type;

template <typename Value, typename Environment>
// ReSharper disable once CppPolymorphicClassWithNonVirtualPublicDestructor
class state_base : public result_type<Value, error_types_of_t<Environment>> {
  public:
    using allocator_type   = allocator_of_t<Environment>;
    using stop_source_type = stop_source_of_t<Environment>;
    using stop_token_type  = decltype(::std::declval<stop_source_type>().get_token());
    using scheduler_type   = start_scheduler_of_t<Environment>;

    state_base() = default;

    state_base(const state_base&) = delete;

    state_base(state_base&&) = delete;

    ~state_base() = default;

    auto operator=(const state_base&) -> state_base& = delete;

    auto operator=(state_base&&) -> state_base& = delete;

    auto complete() noexcept -> ::std::coroutine_handle<> { return this->do_complete(); }
    auto get_allocator() noexcept -> allocator_type { return this->do_get_allocator(); }
    auto get_stop_token() noexcept -> stop_token_type { return this->do_get_stop_token(); }
    auto get_environment() noexcept -> Environment& { return this->do_get_environment(); }
    auto get_start_scheduler() noexcept -> scheduler_type { return this->do_get_start_scheduler(); }

  private:
    virtual auto do_complete() noexcept -> ::std::coroutine_handle<> = 0;
    virtual auto do_get_allocator() noexcept -> allocator_type       = 0;
    virtual auto do_get_stop_token() noexcept -> stop_token_type     = 0;
    virtual auto do_get_environment() noexcept -> Environment&       = 0;
    virtual auto do_get_start_scheduler() noexcept -> scheduler_type = 0;
};

template <typename Value, typename Environment, typename OwnPromise, typename Receiver>
// ReSharper disable once CppPolymorphicClassWithNonVirtualPublicDestructor
struct state : state_base<Value, Environment> {
    using operation_state_concept  = ::beman::execution::operation_state_tag;
    using scheduler_type           = typename state_base<Value, Environment>::scheduler_type;
    using allocator_type           = typename state_base<Value, Environment>::allocator_type;
    using stop_source_type         = typename state_base<Value, Environment>::stop_source_type;
    using stop_token_type          = typename state_base<Value, Environment>::stop_token_type;
    using upstream_stop_token_type = ::beman::execution::stop_token_of_t<::beman::execution::env_of_t<Receiver>>;
    using propagator_type = ::beman::execution::detail::stop_propagator<upstream_stop_token_type, stop_source_type>;
    using starter_type =
        ::beman::execution::detail::task::starter<scheduler_type, ::beman::execution::env_of_t<Receiver>>;

    template <typename H, typename Env>
    state(Receiver r, H h, const Env& env)
        : rcvr(::std::move(r)),
          scheduler(
              ::std::in_place,
              ::beman::execution::detail::task::make_sched<scheduler_type>(::beman::execution::get_env(this->rcvr))),
          propagator(::std::in_place, ::beman::execution::get_stop_token(env)),
          holder(env),
          handle(::std::move(h)),
          starter(*this->scheduler, this->handle.get()) {}

    auto start() & noexcept -> void {
        this->handle.promise()->set_state(this);
        this->starter.start_coro(this->handle.get()).resume();
    }

  private:
    auto do_complete() noexcept -> ::std::coroutine_handle<> final {
        this->handle.reset();
        this->propagator.reset();
        this->scheduler.reset();
        this->result_complete(::std::move(this->rcvr));
        return ::std::noop_coroutine();
    }

    auto do_get_allocator() noexcept -> allocator_type final {
        if constexpr (requires {
                          allocator_type(::beman::execution::get_allocator(::beman::execution::get_env(this->rcvr)));
                      }) {
            return allocator_type(::beman::execution::get_allocator(::beman::execution::get_env(this->rcvr)));
        } else {
            return allocator_type();
        }
    }

    auto do_get_start_scheduler() noexcept -> scheduler_type final { return *this->scheduler; }

    auto do_get_stop_token() noexcept -> stop_token_type final { return this->propagator->get_token(); }

    auto do_get_environment() noexcept -> Environment& final { return this->holder.environment; }

    Receiver                                                        rcvr;
    ::std::optional<scheduler_type>                                 scheduler;
    ::std::optional<propagator_type>                                propagator;
    env_holder<Environment, ::beman::execution::env_of_t<Receiver>> holder;
    ::beman::execution::detail::task::handle<OwnPromise>            handle;
    [[BEMAN_EXECUTION_NO_UNIQUE_ADDRESS]] starter_type              starter;
};

template <typename Value, typename Environment, typename OwnPromise, typename ParentPromise>
// ReSharper disable once CppPolymorphicClassWithNonVirtualPublicDestructor
class awaiter : public state_base<Value, Environment> {
  public:
    using allocator_type           = typename state_base<Value, Environment>::allocator_type;
    using scheduler_type           = typename state_base<Value, Environment>::scheduler_type;
    using stop_source_type         = typename state_base<Value, Environment>::stop_source_type;
    using stop_token_type          = typename state_base<Value, Environment>::stop_token_type;
    using upstream_stop_token_type = ::beman::execution::stop_token_of_t<::beman::execution::env_of_t<ParentPromise>>;
    using propagator_type = ::beman::execution::detail::stop_propagator<upstream_stop_token_type, stop_source_type>;
    using starter_type =
        ::beman::execution::detail::task::starter<scheduler_type, ::beman::execution::env_of_t<ParentPromise>>;

    explicit awaiter(::std::coroutine_handle<ParentPromise> parent, handle<OwnPromise> h, const auto& env)
        : parent(parent),
          scheduler(::beman::execution::detail::task::make_sched<scheduler_type>(env)),
          propagator(::beman::execution::get_stop_token(env)),
          holder(env),
          handle(::std::move(h)),
          starter(this->scheduler, this->handle.get()) {}

    static constexpr auto await_ready() noexcept -> bool { return false; }

    auto await_suspend([[maybe_unused]] ::std::coroutine_handle<ParentPromise> p) noexcept
        -> ::std::coroutine_handle<> {
        assert(p == this->parent);
        this->handle.promise()->set_state(this);
        return this->starter.start_coro(this->handle.get());
    }

    auto await_resume() noexcept(noexcept(this->result_resume())) -> Value { return this->result_resume(); }

  private:
    auto do_complete() noexcept -> ::std::coroutine_handle<> final {
        if (this->no_completion_set()) {
            return this->parent.promise().unhandled_stopped();
        }
        return this->parent;
    }

    auto do_get_allocator() noexcept -> allocator_type final {
        if constexpr (requires {
                          ::beman::execution::get_allocator(::beman::execution::get_env(this->parent.promise()));
                      }) {
            return ::beman::execution::get_allocator(::beman::execution::get_env(this->parent.promise()));
        } else {
            return allocator_type();
        }
    }

    auto do_get_start_scheduler() noexcept -> scheduler_type final { return this->scheduler; }

    auto do_get_stop_token() noexcept -> stop_token_type final { return this->propagator.get_token(); }

    auto do_get_environment() noexcept -> Environment& final { return this->holder.environment; }

    ::std::coroutine_handle<ParentPromise>                               parent;
    scheduler_type                                                       scheduler;
    propagator_type                                                      propagator;
    env_holder<Environment, ::beman::execution::env_of_t<ParentPromise>> holder;
    ::beman::execution::detail::task::handle<OwnPromise>                 handle;
    [[BEMAN_EXECUTION_NO_UNIQUE_ADDRESS]] starter_type                   starter;
};

template <typename Promise>
struct promise_env {
    auto query(const ::beman::execution::get_scheduler_t&) const noexcept -> typename Promise::scheduler_type {
        return this->promise->get_start_scheduler();
    }

    auto query(const ::beman::execution::get_start_scheduler_t&) const noexcept -> typename Promise::scheduler_type {
        return this->promise->get_start_scheduler();
    }

    auto query(const ::beman::execution::get_allocator_t&) const noexcept -> typename Promise::allocator_type {
        return this->promise->get_allocator();
    }

    auto query(const ::beman::execution::get_stop_token_t&) const noexcept -> typename Promise::stop_token_type {
        return this->promise->get_stop_token();
    }

    template <typename Q, typename... Args>
        requires(::beman::execution::forwarding_query(Q())) && requires(const Promise* p, Q q, Args&&... args) {
            p->get_environment().query(q, ::std::forward<Args>(args)...);
        }
    auto query(Q q, Args&&... args) const noexcept {
        return this->promise->get_environment().query(q, ::std::forward<Args>(args)...);
    }

    const Promise* promise;
};

struct final_awaiter {
    static constexpr auto await_ready() noexcept -> bool { return false; }

    template <typename Promise>
    static auto await_suspend(::std::coroutine_handle<Promise> handle) noexcept {
        return handle.promise().notify_complete();
    }

    static constexpr auto await_resume() noexcept -> void {}
};

template <typename Value, typename Environment>
class promise_base {
  public:
    template <typename T = Value>
    auto return_value(T&& value) -> void {
        static_assert(::std::constructible_from<Value, T>);
        this->get_state()->set_value(::std::forward<T>(value));
    }

  public:
    auto set_state(state_base<Value, Environment>* s) noexcept -> void { this->state_ = s; }

    // NOLINTNEXTLINE(clang-analyzer-core.uninitialized.UndefReturn)
    auto get_state() const noexcept -> state_base<Value, Environment>* { return this->state_; }

  private:
    state_base<Value, Environment>* state_{};
};

template <typename Environment>
class promise_base<void, Environment> {
  public:
    auto return_void() -> void { this->get_state()->set_value(::beman::execution::detail::unit{}); }

  public:
    auto set_state(state_base<void, Environment>* s) noexcept -> void { this->state_ = s; }

    // NOLINTBEGIN(clang-analyzer-core.uninitialized.UndefReturn)
    auto get_state() const noexcept -> state_base<void, Environment>* { return this->state_; }
    // NOLINTEND(clang-analyzer-core.uninitialized.UndefReturn)

  private:
    state_base<void, Environment>* state_{};
};

template <typename Coroutine, typename Value, typename Environment>
class promise_type : public ::beman::execution::detail::task::promise_base<Value, Environment>,
                     public ::beman::execution::detail::task::allocator_support<
                         ::beman::execution::detail::task::allocator_of_t<Environment>> {
  public:
    using allocator_type   = allocator_of_t<Environment>;
    using scheduler_type   = start_scheduler_of_t<Environment>;
    using stop_source_type = stop_source_of_t<Environment>;
    using stop_token_type  = decltype(::std::declval<stop_source_type>().get_token());

    static auto initial_suspend() noexcept -> ::std::suspend_always { return {}; }

    static auto final_suspend() noexcept -> ::beman::execution::detail::task::final_awaiter { return {}; }

    auto unhandled_exception() noexcept -> void {
        using error_types = error_types_of_t<Environment>;
        if constexpr (::beman::execution::detail::task::has_exception_signature<error_types>::value) {
            this->get_state()->set_error(::std::current_exception());
        } else {
            assert(false && "Since `task::error_types` doesn't contain `set_error_t(std::exception_ptr)`, it is "
                            "unable to handle exceptions.");
            ::std::terminate();
        }
    }

    auto unhandled_stopped() -> ::std::coroutine_handle<> { return this->get_state()->complete(); }

    auto get_return_object() noexcept {
        return Coroutine(::beman::execution::detail::task::handle<promise_type>(this));
    }

    template <::beman::execution::sender Expr>
    auto await_transform(Expr&& expr) -> decltype(auto) {
        if constexpr (::std::same_as<scheduler_type, ::beman::execution::inline_scheduler>) {
            return ::beman::execution::as_awaitable(::std::forward<Expr>(expr), *this);
        } else {
            return ::beman::execution::as_awaitable(::beman::execution::affine(::std::forward<Expr>(expr)), *this);
        }
    }

    template <typename U, typename OtherEnvironment>
        requires ::std::same_as<start_scheduler_of_t<OtherEnvironment>, scheduler_type> ||
                 ::std::same_as<start_scheduler_of_t<OtherEnvironment>, ::beman::execution::task_scheduler>
    auto await_transform(::beman::execution::task<U, OtherEnvironment> other) {
        return ::beman::execution::as_awaitable(::std::move(other), *this);
    }

    template <typename E>
    auto yield_value(::beman::execution::with_error<E> with) noexcept
        -> ::beman::execution::detail::task::final_awaiter {
        this->get_state()->set_error(::std::move(with.error));
        return {};
    }

    auto get_env() const noexcept -> ::beman::execution::detail::task::promise_env<promise_type> { return {this}; }

    auto notify_complete() noexcept -> ::std::coroutine_handle<> { return this->get_state()->complete(); }

    auto get_start_scheduler() const noexcept -> scheduler_type { return this->get_state()->get_start_scheduler(); }

    auto get_allocator() const noexcept -> allocator_type { return this->get_state()->get_allocator(); }

    auto get_stop_token() const noexcept -> stop_token_type { return this->get_state()->get_stop_token(); }

    auto get_environment() const noexcept -> const Environment& { return this->get_state()->get_environment(); }
};

} // namespace beman::execution::detail::task

namespace beman::execution {
template <typename Value, typename Environment>
class task {
    static_assert(::std::same_as<Value, void> || ::std::is_lvalue_reference_v<Value> ||
                      (::std::same_as<::std::remove_cv_t<Value>, Value> && ::std::is_object_v<Value> &&
                       !::std::is_array_v<Value>),
                  "`Value` shall be `void`, a reference type, or a cv-unqualified non-array object type!");

    friend ::beman::execution::detail::task::promise_type<task, Value, Environment>;

  public:
    using sender_concept       = ::beman::execution::sender_tag;
    using promise_type         = ::beman::execution::detail::task::promise_type<task, Value, Environment>;
    using allocator_type       = ::beman::execution::detail::task::allocator_of_t<Environment>;
    using start_scheduler_type = ::beman::execution::detail::task::start_scheduler_of_t<Environment>;
    using stop_source_type     = ::beman::execution::detail::task::stop_source_of_t<Environment>;
    using stop_token_type      = decltype(::std::declval<stop_source_type>().get_token());
    using error_types          = ::beman::execution::detail::task::error_types_of_t<Environment>;

  private:
    template <typename Receiver>
    using state = ::beman::execution::detail::task::state<Value, Environment, promise_type, Receiver>;

    template <typename ParentPromise>
    using awaiter = ::beman::execution::detail::task::awaiter<Value, Environment, promise_type, ParentPromise>;

    using signatures = ::beman::execution::detail::meta::combine<
        ::beman::execution::completion_signatures<::beman::execution::detail::value_signature_t<Value>,
                                                  ::beman::execution::set_stopped_t()>,
        error_types>;

  public:
    task(const task&) = delete;

    task(task&&) noexcept = default;

    auto operator=(const task&) -> task& = delete;

    auto operator=(task&&) noexcept -> task& = default;

    ~task() = default;

    template <::beman::execution::detail::decayed_same_as<task>, typename...>
    static consteval auto get_completion_signatures() noexcept -> signatures {
        return {};
    }

    template <::beman::execution::receiver Receiver>
    auto connect(Receiver receiver) && -> state<Receiver> {
        auto env = ::beman::execution::get_env(receiver);
        return state<Receiver>(::std::move(receiver), ::std::move(this->handle), env);
    }

    template <typename ParentPromise>
    auto as_awaitable(ParentPromise& parent) && -> awaiter<ParentPromise> {
        auto env = ::beman::execution::get_env(parent);
        return awaiter<ParentPromise>(
            ::std::coroutine_handle<ParentPromise>::from_promise(parent), ::std::move(this->handle), env);
    }

  private:
    explicit task(::beman::execution::detail::task::handle<promise_type> h) noexcept : handle(::std::move(h)) {}

    ::beman::execution::detail::task::handle<promise_type> handle;
};
} // namespace beman::execution

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_TASK
