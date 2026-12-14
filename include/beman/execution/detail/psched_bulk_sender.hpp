// include/beman/execution/detail/psched_bulk_sender.hpp              -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_PSCHED_BULK_SENDER
#define INCLUDED_BEMAN_EXECUTION_DETAIL_PSCHED_BULK_SENDER

#include <cassert>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <atomic>
#include <cstddef>
#include <concepts>
#include <exception>
#include <memory>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <variant>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.connect;
import beman.execution.detail.connect_result_t;
import beman.execution.detail.completion_signatures;
import beman.execution.detail.decayed_tuple;
import beman.execution.detail.env_of_t;
import beman.execution.detail.execution_policy;
import beman.execution.detail.fwd_env;
import beman.execution.detail.get_completion_signatures;
import beman.execution.detail.get_env;
import beman.execution.detail.get_stop_token;
import beman.execution.detail.meta.combine;
import beman.execution.detail.meta.prepend;
import beman.execution.detail.meta.transform;
import beman.execution.detail.meta.unique;
import beman.execution.detail.operation_state;
import beman.execution.detail.parallel_scheduler_replacement;
import beman.execution.detail.rcvr_proxy_base;
import beman.execution.detail.receiver;
import beman.execution.detail.remap_attrs;
import beman.execution.detail.sender;
import beman.execution.detail.start;
import beman.execution.detail.set_error;
import beman.execution.detail.set_stopped;
import beman.execution.detail.set_value;
import beman.execution.detail.stop_token_of_t;
import beman.execution.detail.unreachable;
import beman.execution.detail.value_types_of_t;
#else
#include <beman/execution/detail/connect.hpp>
#include <beman/execution/detail/connect_result_t.hpp>
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/decayed_tuple.hpp>
#include <beman/execution/detail/env_of_t.hpp>
#include <beman/execution/detail/execution_policy.hpp>
#include <beman/execution/detail/fwd_env.hpp>
#include <beman/execution/detail/get_completion_signatures.hpp>
#include <beman/execution/detail/get_env.hpp>
#include <beman/execution/detail/get_stop_token.hpp>
#include <beman/execution/detail/meta_combine.hpp>
#include <beman/execution/detail/meta_prepend.hpp>
#include <beman/execution/detail/meta_transform.hpp>
#include <beman/execution/detail/meta_unique.hpp>
#include <beman/execution/detail/operation_state.hpp>
#include <beman/execution/detail/parallel_scheduler_replacement.hpp>
#include <beman/execution/detail/rcvr_proxy_base.hpp>
#include <beman/execution/detail/receiver.hpp>
#include <beman/execution/detail/remap_attrs.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/set_error.hpp>
#include <beman/execution/detail/set_stopped.hpp>
#include <beman/execution/detail/set_value.hpp>
#include <beman/execution/detail/start.hpp>
#include <beman/execution/detail/stop_token_of_t.hpp>
#include <beman/execution/detail/unreachable.hpp>
#include <beman/execution/detail/value_types_of_t.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <typename T>
struct psched_bulk_decay_sig {
    using type = T;
};

template <typename... Args>
struct psched_bulk_decay_sig<::beman::execution::set_value_t(Args...)> {
    using type = ::beman::execution::set_value_t(::std::decay_t<Args>...);
};

template <typename T>
using psched_bulk_decay_sig_t = typename psched_bulk_decay_sig<T>::type;

inline constexpr ::std::size_t psched_storage_alignment = alignof(::std::max_align_t);
inline constexpr ::std::size_t psched_storage_size      = 6uz * sizeof(void*);
template <bool IsChunked, bool IsParallelPolicy, typename Shape, typename Fn, typename Child>
struct psched_bulk_sender {
    using sender_concept = ::beman::execution::sender_tag;
    using backend_type   = ::beman::execution::parallel_scheduler_replacement::parallel_scheduler_backend;

    template <typename Rcvr>
    struct rcvr_proxy : ::beman::execution::detail::rcvr_proxy_base<Rcvr, true> {
        using base        = ::beman::execution::detail::rcvr_proxy_base<Rcvr, true>;
        using result_type = ::beman::execution::detail::meta::
            prepend<::std::monostate, ::beman::execution::value_types_of_t<Child, ::beman::execution::env_of_t<Rcvr>>>;
        using stop_token_t = ::beman::execution::stop_token_of_t<::beman::execution::env_of_t<Rcvr>>;

        rcvr_proxy(::std::shared_ptr<backend_type> backend, Rcvr rcvr, Shape shape, Fn fn) noexcept
            : base(::std::move(rcvr)), backend(::std::move(backend)), shape(::std::move(shape)), fn(::std::move(fn)) {}

        auto get_env() const noexcept {
            return ::beman::execution::detail::fwd_env(::beman::execution::get_env(this->rcvr_));
        }

        auto execute(::std::size_t begin, ::std::size_t end) noexcept -> void final {
            assert(begin < end);
            assert(IsChunked || !IsParallelPolicy || end - begin == 1uz);
            const Shape first   = IsParallelPolicy ? static_cast<Shape>(begin) : Shape(0);
            const Shape last    = IsParallelPolicy ? static_cast<Shape>(end) : shape;
            const auto  call_fn = [=, this]<typename... Args>(Args&... args) {
                BEMAN_EXECUTION_TRY {
                    if constexpr (IsChunked) {
                        static_assert(::std::invocable<Fn, Shape, Shape, Args&...>);
                        fn(first, last, args...);
                    } else {
                        static_assert(::std::invocable<Fn, Shape, Args&...>);
                        for (Shape i = first; i < last; ++i) {
                            fn(i, args...);
                        }
                    }
                }
                BEMAN_EXECUTION_CATCH(...) {
                    if (!has_exception.exchange(true, ::std::memory_order_relaxed)) {
                        exception = ::std::current_exception();
                    }
                }
            };
            ::std::visit(
                [&]<typename T>(T& tpl) {
                    if constexpr (::std::same_as<T, ::std::monostate>) {
                        ::beman::execution::detail::unreachable();
                    } else {
                        ::std::apply(call_fn, tpl);
                    }
                },
                result);
        }

        auto set_value() noexcept -> void final {
            if (exception) [[unlikely]] {
                this->set_error(exception);
                return;
            }
            const auto call_set_value = [this]<typename... Args>(Args&&... args) {
                ::beman::execution::set_value(::std::move(this->rcvr_), ::std::forward<Args>(args)...);
            };
            BEMAN_EXECUTION_TRY {
                ::std::visit(
                    [&]<typename T>(T tpl) {
                        if constexpr (::std::same_as<T, ::std::monostate>) {
                            ::beman::execution::detail::unreachable();
                        } else {
                            ::std::apply(call_set_value, ::std::move(tpl));
                        }
                    },
                    ::std::move(result));
            }
            BEMAN_EXECUTION_CATCH(...) { this->set_error(::std::current_exception()); }
        }

        template <typename E>
        auto set_error(E e) noexcept -> void {
            ::beman::execution::set_error(::std::move(this->rcvr_), ::std::move(e));
        }

        auto set_error(::std::exception_ptr e) noexcept -> void final { this->set_error<>(::std::move(e)); }

      public:
        alignas(psched_storage_alignment)::std::byte storage[psched_storage_size];
        ::std::shared_ptr<backend_type> backend;
        result_type                     result;
        Shape                           shape;
        Fn                              fn;
        ::std::atomic<bool>             has_exception{false};
        ::std::exception_ptr            exception;
    };

    template <typename Rcvr>
    struct state {
        using operation_state_concept = ::beman::execution::operation_state_tag;
        using result_type             = ::beman::execution::detail::meta::
            prepend<::std::monostate, ::beman::execution::value_types_of_t<Child, ::beman::execution::env_of_t<Rcvr>>>;

        struct receiver_ref {
            using receiver_concept = ::beman::execution::receiver_tag;

            template <typename... Args>
            auto set_value(Args&&... args) noexcept -> void {
                BEMAN_EXECUTION_TRY {
                    using arg_t = ::beman::execution::detail::decayed_tuple<Args...>;
                    proxy->result.template emplace<arg_t>(::std::forward<Args>(args)...);
                    if (!proxy->backend) [[unlikely]] {
                        ::std::terminate();
                    }
                    const ::std::size_t s = IsParallelPolicy ? proxy->shape : 1uz;
                    if constexpr (IsChunked) {
                        proxy->backend->schedule_bulk_chunked(s, *proxy, proxy->storage);
                    } else {
                        proxy->backend->schedule_bulk_unchunked(s, *proxy, proxy->storage);
                    }
                }
                BEMAN_EXECUTION_CATCH(...) { proxy->set_error(::std::current_exception()); }
            }

            template <typename E>
            auto set_error(E e) noexcept -> void {
                proxy->set_error(::std::move(e));
            }

            auto set_stopped() noexcept -> void { proxy->set_stopped(); }

            auto get_env() const noexcept { return proxy->get_env(); }

            rcvr_proxy<Rcvr>* proxy;
        };
        using sub_state_t = ::beman::execution::connect_result_t<Child, receiver_ref>;

        state(::std::shared_ptr<backend_type> backend, Child child, Rcvr rcvr, Shape shape, Fn fn)
            : proxy(::std::move(backend), ::std::move(rcvr), ::std::move(shape), ::std::move(fn)),
              sub_state(::beman::execution::connect(::std::move(child), receiver_ref{&proxy})) {}

        auto start() & noexcept -> void { ::beman::execution::start(sub_state); }

        rcvr_proxy<Rcvr> proxy;
        sub_state_t      sub_state;
    };

    template <typename, typename... Env>
    static consteval auto get_completion_signatures() {
        [[maybe_unused]] auto compl_sigs = ::beman::execution::get_completion_signatures<Child, Env...>();
        using child_sigs_t               = decltype(compl_sigs);
        return ::beman::execution::detail::meta::unique<::beman::execution::detail::meta::combine<
            ::beman::execution::detail::meta::transform<::beman::execution::detail::psched_bulk_decay_sig_t,
                                                        child_sigs_t>,
            ::beman::execution::completion_signatures<::beman::execution::set_error_t(::std::exception_ptr),
                                                      ::beman::execution::set_stopped_t()>>>{};
    }

    template <typename Rcvr>
    auto connect(Rcvr rcvr) && noexcept {
        return state<Rcvr>{
            ::std::move(backend), ::std::move(child), ::std::move(rcvr), ::std::move(shape), ::std::move(fn)};
    }

    // After a value completion of the child the work is handed to the backend, which can also
    // complete with an error or, when stop was requested, with stopped.
    auto get_env() const noexcept {
        return ::beman::execution::detail::remap_attrs<
            ::beman::execution::detail::
                redirect_completion<::beman::execution::set_value_t, ::beman::execution::set_error_t, true>,
            ::beman::execution::detail::
                redirect_completion<::beman::execution::set_value_t, ::beman::execution::set_stopped_t, true>>(child);
    }

    ::std::shared_ptr<backend_type> backend;
    Shape                           shape;
    Fn                              fn;
    Child                           child;
};

template <bool IsChunked, bool IsParallelPolicy, typename Shape, typename Fn, typename Child>
auto make_psched_bulk_sender(
    ::std::shared_ptr<::beman::execution::parallel_scheduler_replacement::parallel_scheduler_backend> backend,
    Shape                                                                                             shape,
    Fn                                                                                                fn,
    Child                                                                                             child) {
    return ::beman::execution::detail::psched_bulk_sender<IsChunked, IsParallelPolicy, Shape, Fn, Child>{
        ::std::move(backend), ::std::move(shape), ::std::move(fn), ::std::move(child)};
}
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_PSCHED_BULK_SENDER
