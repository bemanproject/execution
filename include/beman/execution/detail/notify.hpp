// include/beman/execution/detail/notify.hpp                        -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_NOTIFY
#define INCLUDED_BEMAN_EXECUTION_DETAIL_NOTIFY

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <mutex>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.completion_signatures;
import beman.execution.detail.default_impls;
import beman.execution.detail.get_completion_signatures;
import beman.execution.detail.immovable;
import beman.execution.detail.impls_for;
import beman.execution.detail.make_sender;
import beman.execution.detail.set_value;
#else
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/default_impls.hpp>
#include <beman/execution/detail/get_completion_signatures.hpp>
#include <beman/execution/detail/immovable.hpp>
#include <beman/execution/detail/impls_for.hpp>
#include <beman/execution/detail/make_sender.hpp>
#include <beman/execution/detail/set_value.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
struct notify_t;
class notifier : ::beman::execution::detail::immovable {
  public:
    auto complete() -> void {
        ::std::unique_lock kerberos(this->lock);
        this->completed = true;
        while (this->head) {
            auto* next{::std::exchange(this->head, this->head->next)};
            kerberos.unlock();
            next->complete();
            kerberos.lock();
        }
    }

  public:
    struct impls_for;
    friend struct impls_for;
    struct base : ::beman::execution::detail::virtual_immovable {
        base*        next{};
        virtual auto complete() -> void = 0;
    };
    std::mutex lock;
    bool       completed{};
    base*      head{};

    auto add(base* b) -> bool {
        ::std::lock_guard kerberbos(this->lock);
        if (this->completed)
            return false;
        b->next = std::exchange(this->head, b);
        return true;
    }
};

struct notify_t {
    auto operator()(::beman::execution::detail::notifier& n) const {
        return ::beman::execution::detail::make_sender(*this, &n);
    }

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ::beman::execution::completion_signatures<::beman::execution::set_value_t()>();
    }

    struct impls_for : ::beman::execution::detail::default_impls {
        template <typename Receiver>
        struct state : ::beman::execution::detail::notifier::base {
            ::beman::execution::detail::notifier* n;
            ::std::remove_cvref_t<Receiver>&      receiver{};
            state(::beman::execution::detail::notifier* nn, ::std::remove_cvref_t<Receiver>& rcvr) noexcept
                : n(nn), receiver(rcvr) {}
            auto complete() -> void override { ::beman::execution::set_value(::std::move(this->receiver)); }
        };
        struct get_state_impl {
            template <typename Sender, typename Receiver>
            auto operator()(Sender&& sender, Receiver&& receiver) const noexcept {
                ::beman::execution::detail::notifier* n{sender.template get<1>()};
                return state<Receiver>(n, receiver);
            }
        };
        static constexpr auto get_state{get_state_impl{}};
        struct start_impl {
            auto operator()(auto& state, auto&) const noexcept -> void {
                if (not state.n->add(&state)) {
                    state.complete();
                }
            }
        };
        static constexpr auto start{start_impl{}};
    };
};
inline constexpr ::beman::execution::detail::notify_t notify{};
} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_NOTIFY
