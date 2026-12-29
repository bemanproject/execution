// include/beman/execution/detail/bulk.hpp                         -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_BULK
#define INCLUDED_BEMAN_EXECUTION_DETAIL_BULK

#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <exception>
#include <functional>
#include <type_traits>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.basic_sender;
import beman.execution.detail.child_type;
import beman.execution.detail.completion_signatures;
import beman.execution.detail.completion_signatures_of_t;
import beman.execution.detail.data_type;
import beman.execution.detail.default_impls;
import beman.execution.detail.env;
import beman.execution.detail.execution_policy;
import beman.execution.detail.forward_like;
import beman.execution.detail.fwd_env;
import beman.execution.detail.get_completion_signatures;
import beman.execution.detail.make_sender;
import beman.execution.detail.meta.combine;
import beman.execution.detail.meta.unique;
import beman.execution.detail.nested_sender_has_affine;
import beman.execution.detail.overload_set;
import beman.execution.detail.product_type;
import beman.execution.detail.remap_attrs;
import beman.execution.detail.sender;
import beman.execution.detail.sender_adaptor_closure;
import beman.execution.detail.sender_for;
import beman.execution.detail.sender_in;
import beman.execution.detail.set_error;
import beman.execution.detail.set_value;
#else
#include <beman/execution/detail/basic_sender.hpp>
#include <beman/execution/detail/child_type.hpp>
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/data_type.hpp>
#include <beman/execution/detail/default_impls.hpp>
#include <beman/execution/detail/env.hpp>
#include <beman/execution/detail/execution_policy.hpp>
#include <beman/execution/detail/forward_like.hpp>
#include <beman/execution/detail/fwd_env.hpp>
#include <beman/execution/detail/get_completion_signatures.hpp>
#include <beman/execution/detail/make_sender.hpp>
#include <beman/execution/detail/meta_combine.hpp>
#include <beman/execution/detail/meta_unique.hpp>
#include <beman/execution/detail/nested_sender_has_affine.hpp>
#include <beman/execution/detail/overload_set.hpp>
#include <beman/execution/detail/product_type.hpp>
#include <beman/execution/detail/remap_attrs.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/sender_adaptor_closure.hpp>
#include <beman/execution/detail/sender_for.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/set_error.hpp>
#include <beman/execution/detail/set_value.hpp>
#endif

// ----------------------------------------------------------------------------

namespace beman::execution::detail {
template <bool IsChunked, typename F, typename Shape, typename... Args>
struct bulk_traits;

template <typename F, typename Shape, typename... Args>
struct bulk_traits<true, F, Shape, Args...> { // for bulk_chunked
    static constexpr bool is_invocable = ::std::is_invocable_v<F&, Shape, Shape, Args&...>;

    static constexpr bool is_nothrow_invocable = ::std::is_nothrow_invocable_v<F&, Shape, Shape, Args&...>;

    static auto invoke(F& fn, Shape shape, Args&... args) noexcept(is_nothrow_invocable) -> void {
        if (shape > static_cast<Shape>(0)) [[likely]] {
            ::std::invoke(fn, 0, shape, args...);
        }
    }
};

template <typename F, typename Shape, typename... Args>
struct bulk_traits<false, F, Shape, Args...> { // for bulk_unchunked
    static constexpr bool is_invocable = ::std::invocable<F&, Shape, Args&...>;

    static constexpr bool is_nothrow_invocable = ::std::is_nothrow_invocable_v<F&, Shape, Args&...>;

    static auto invoke(F& fn, Shape shape, Args&... args) noexcept(is_nothrow_invocable) -> void {
        for (auto i = static_cast<Shape>(0); i < shape; ++i) {
            ::std::invoke(fn, i, args...);
        }
    }
};

template <bool IsChunked, typename F, typename Shape, typename Completions>
struct bulk_transform_signatures;

template <bool IsChunked, typename F, typename Shape, typename... Sigs>
struct bulk_transform_signatures<IsChunked, F, Shape, ::beman::execution::completion_signatures<Sigs...>> {
    template <typename>
    struct is_nothrow : ::std::true_type {};

    template <typename... Args>
    struct is_nothrow<::beman::execution::set_value_t(Args...)>
        : ::std::bool_constant<
              ::beman::execution::detail::bulk_traits<IsChunked, F, Shape, Args...>::is_nothrow_invocable> {};

    static constexpr bool may_throw = !(... && is_nothrow<Sigs>::value);

    using type = ::beman::execution::detail::meta::unique<::beman::execution::detail::meta::combine<
        ::beman::execution::completion_signatures<Sigs...>,
        ::std::conditional_t<
            may_throw,
            ::beman::execution::completion_signatures<::beman::execution::set_error_t(::std::exception_ptr)>,
            ::beman::execution::completion_signatures<>>>>;
};

// A value completion becomes set_error if the invocation of the function throws.
template <bool IsChunked, typename F, typename Shape>
struct bulk_invocation_exception {
    using source = ::beman::execution::set_value_t;
    using output = ::beman::execution::set_error_t;

    template <typename, typename Signatures, typename...>
    static consteval auto applies() noexcept -> bool {
        return ::beman::execution::detail::bulk_transform_signatures<IsChunked, F, Shape, Signatures>::may_throw;
    }
};

template <bool IsChunked>
struct bulk_get_attrs {
    template <typename Policy, typename Shape, typename F>
    auto operator()(const ::beman::execution::detail::product_type<Policy, Shape, F>&,
                    const auto& child) const noexcept {
        return ::beman::execution::detail::remap_attrs<
            ::beman::execution::detail::bulk_invocation_exception<IsChunked, F, Shape>>(child);
    }
};

template <bool IsChunked>
struct bulk_algo_t {
    template <typename Policy, typename Shape, typename F>
        requires(::beman::execution::is_execution_policy_v<::std::remove_cvref_t<Policy>> && ::std::integral<Shape> &&
                 ::std::copy_constructible<::std::decay_t<F>>)
    auto operator()(Policy&& policy, Shape shape, F&& f) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<F>, F>) {
        return ::beman::execution::detail::make_sender_adaptor(
            *this, ::std::forward<Policy>(policy), shape, ::std::forward<F>(f));
    }

    template <typename Sender, typename Policy, typename Shape, typename F>
        requires(::beman::execution::sender<Sender> &&
                 ::beman::execution::is_execution_policy_v<::std::remove_cvref_t<Policy>> && ::std::integral<Shape> &&
                 ::std::copy_constructible<::std::decay_t<F>>)
    auto operator()(Sender&& sndr, Policy&& policy, Shape shape, F&& f) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Sender>, Sender> &&
                 ::std::is_nothrow_constructible_v<::std::remove_cvref_t<F>, F>) {
        return ::beman::execution::detail::make_sender(
            *this,
            ::beman::execution::detail::product_type<::std::remove_cvref_t<Policy>, Shape, ::std::decay_t<F>>{
                ::std::forward<Policy>(policy), shape, ::std::forward<F>(f)},
            ::std::forward<Sender>(sndr));
    }

    template <::beman::execution::sender Sender>
        requires ::beman::execution::detail::nested_sender_has_affine<Sender>
    static auto affine(Sender&& sndr) {
        auto& [_, data, child]   = sndr;
        auto& [policy, shape, f] = data;
        return bulk_algo_t{}(::beman::execution::detail::forward_like<Sender>(child).affine(),
                             ::beman::execution::detail::forward_like<Sender>(policy),
                             shape,
                             ::beman::execution::detail::forward_like<Sender>(f));
    }

  private:
    static constexpr bool is_chunked = IsChunked;

    template <typename, typename...>
    struct get_signatures;
    template <typename Policy, typename Shape, typename F, typename Sender, typename... Env>
        requires ::beman::execution::sender_in<Sender, ::beman::execution::detail::fwd_env_t<Env>...>
    struct get_signatures<
        ::beman::execution::detail::
            basic_sender<bulk_algo_t, ::beman::execution::detail::product_type<Policy, Shape, F>, Sender>,
        Env...> {
        static consteval auto get() {
            [[maybe_unused]] auto child_sigs =
                ::beman::execution::get_completion_signatures<Sender, ::beman::execution::detail::fwd_env_t<Env>...>();
            using child_sigs_t = decltype(child_sigs);
            using type         = typename ::beman::execution::detail::
                bulk_transform_signatures<is_chunked, F, Shape, child_sigs_t>::type;
            return type{};
        }
    };

  public:
    template <typename Sender, typename... Env>
        requires requires { get_signatures<::std::remove_cvref_t<Sender>, Env...>{}; }
    static consteval auto get_completion_signatures() {
        return get_signatures<::std::remove_cvref_t<Sender>, Env...>::get();
    }

    struct impls_for : ::beman::execution::detail::default_impls {
        static constexpr ::beman::execution::detail::bulk_get_attrs<is_chunked> get_attrs{};

        struct complete_impl {
            template <typename Index,
                      typename Policy,
                      typename Shape,
                      typename Fun,
                      typename Receiver,
                      typename Tag,
                      typename... Args>
                requires(!::std::same_as<Tag, set_value_t> ||
                         ::beman::execution::detail::bulk_traits<is_chunked, Fun, Shape, Args...>::is_invocable)
            auto operator()(Index,
                            ::beman::execution::detail::product_type<Policy, Shape, Fun>& state,
                            Receiver&                                                     rcvr,
                            Tag,
                            Args&&... args) const noexcept -> void {
                if constexpr (::std::same_as<Tag, set_value_t>) {
                    auto& [policy, shape, f] = state;
                    constexpr bool nothrow =
                        ::beman::execution::detail::bulk_traits<is_chunked, Fun, Shape, Args...>::is_nothrow_invocable;
                    BEMAN_EXECUTION_TRY {
                        ::std::invoke([&]() noexcept(nothrow) {
                            ::beman::execution::detail::bulk_traits<is_chunked, Fun, Shape, Args...>::invoke(
                                f, shape, args...);
                            Tag()(::std::move(rcvr), ::std::forward<Args>(args)...);
                        });
                    }
                    BEMAN_EXECUTION_CATCH(...) {
                        if constexpr (!nothrow) {
                            ::beman::execution::set_error(::std::move(rcvr), ::std::current_exception());
                        }
                    }
                } else {
                    Tag()(::std::move(rcvr), ::std::forward<Args>(args)...);
                }
            }
        };
        static constexpr complete_impl complete{};

        struct bulk_exception : ::std::exception {};

        template <typename Sender, typename... Env>
        static consteval auto check_types() -> void {
            if constexpr (IsChunked) {
                auto fn = []<typename... Ts>(::beman::execution::set_value_t (*)(Ts...)) {
                    using data_t = ::beman::execution::detail::data_type<Sender>;
                    if constexpr (
                        !::std::invocable< //::std::remove_cvref_t<::beman::execution::detail::child_type<data_t>>&,
                            ::std::remove_cvref_t<::beman::execution::detail::data_type<data_t>>,
                            Ts&...>) {
                        //-dk:TODO fix bulk::check_types BEMAN_EXECUTION_THROW(bulk_exception{});
                    }
                };
                auto cs =
                    ::beman::execution::get_completion_signatures<::beman::execution::detail::child_type<Sender>,
                                                                  ::beman::execution::detail::fwd_env_t<Env>...>();
                cs.for_each(::beman::execution::detail::overload_set(fn, [](auto) {}));
            }
        }
    };
};

using bulk_chunked_t = ::beman::execution::detail::bulk_algo_t<true>;

using bulk_unchunked_t = ::beman::execution::detail::bulk_algo_t<false>;

struct bulk_t {
    template <typename Policy, typename Shape, typename F>
        requires(::beman::execution::is_execution_policy_v<::std::remove_cvref_t<Policy>> && ::std::integral<Shape> &&
                 ::std::copy_constructible<::std::decay_t<F>>)
    auto operator()(Policy&& policy, Shape shape, F&& f) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<F>, F>) {
        return ::beman::execution::detail::make_sender_adaptor(
            *this, ::std::forward<Policy>(policy), shape, ::std::forward<F>(f));
    }

    template <typename Sender, typename Policy, typename Shape, typename F>
        requires(::beman::execution::sender<Sender> &&
                 ::beman::execution::is_execution_policy_v<::std::remove_cvref_t<Policy>> && ::std::integral<Shape> &&
                 ::std::copy_constructible<::std::decay_t<F>>)
    auto operator()(Sender&& sndr, Policy&& policy, Shape shape, F&& f) const
        noexcept(::std::is_nothrow_constructible_v<::std::remove_cvref_t<Sender>, Sender> &&
                 ::std::is_nothrow_constructible_v<::std::remove_cvref_t<F>, F>) {
        return ::beman::execution::detail::make_sender(
            *this,
            ::beman::execution::detail::product_type<::std::remove_cvref_t<Policy>, Shape, ::std::decay_t<F>>{
                ::std::forward<Policy>(policy), shape, ::std::forward<F>(f)},
            ::std::forward<Sender>(sndr));
    }

    template <::beman::execution::sender Sender>
        requires ::beman::execution::detail::nested_sender_has_affine<Sender>
    static auto affine(Sender&& sndr) {
        auto& [_, data, child]   = sndr;
        auto& [policy, shape, f] = data;
        return bulk_t{}(::beman::execution::detail::forward_like<Sender>(child).affine(),
                        ::beman::execution::detail::forward_like<Sender>(policy),
                        shape,
                        ::beman::execution::detail::forward_like<Sender>(f));
    }

    // bulk is lowered to bulk_chunked calling f for each index: it throws when bulk_unchunked would.
    struct impls_for : ::beman::execution::detail::default_impls {
        static constexpr ::beman::execution::detail::bulk_get_attrs<false> get_attrs{};
    };

    template <::beman::execution::detail::sender_for<bulk_t> Sender, typename Env>
    static auto transform_sender(::beman::execution::set_value_t, Sender&& sndr, const Env&) {
        auto data  = ::beman::execution::detail::forward_like<Sender>(sndr.template get<1>());
        auto child = ::beman::execution::detail::forward_like<Sender>(sndr.template get<2>());

        auto& policy = data.template get<0>();
        auto& shape  = data.template get<1>();
        auto& f      = data.template get<2>();

        return bulk_chunked_t{}(::std::move(child),
                                policy,
                                shape,
                                bulk_t::wrap_chunked<::std::remove_cvref_t<decltype(shape)>>(::std::move(f)));
    }

  private:
    template <typename Shape, typename Fn>
    static auto wrap_chunked(Fn f) noexcept {
        return [f = ::std::move(f)]<typename... Args>(Shape begin, Shape end, Args&&... args) noexcept(
                   ::std::is_nothrow_invocable_v<Fn&, Shape, Args&...>) {
            while (begin != end) {
                ::std::invoke(f, begin++, args...);
            }
        };
    }

    template <typename Sender>
    using transformed_sender = decltype(bulk_t::transform_sender(
        ::beman::execution::set_value, ::std::declval<Sender>(), ::std::declval<::beman::execution::env<>>()));

  public:
    template <::beman::execution::sender Sender>
        requires ::beman::execution::sender_in<transformed_sender<Sender>>
    static consteval auto get_completion_signatures() {
        return ::beman::execution::get_completion_signatures<transformed_sender<Sender>>();
    }
};

} // namespace beman::execution::detail

// ----------------------------------------------------------------------------

namespace beman::execution {

using bulk_t           = ::beman::execution::detail::bulk_t;
using bulk_chunked_t   = ::beman::execution::detail::bulk_chunked_t;
using bulk_unchunked_t = ::beman::execution::detail::bulk_unchunked_t;

inline constexpr ::beman::execution::bulk_t           bulk{};
inline constexpr ::beman::execution::bulk_chunked_t   bulk_chunked{};
inline constexpr ::beman::execution::bulk_unchunked_t bulk_unchunked{};

} // namespace beman::execution

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_BULK
