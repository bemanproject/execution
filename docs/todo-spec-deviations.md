# Spec Deviations
<!-- SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception -->

Findings from comparing the implementation against the actual normative wording of
the spec (via the https://wg21.link/ links), as opposed to the doc/test bookkeeping
tracked in [implementation-status.md](implementation-status.md). Entries here are
deviations that still need to be implemented and/or confirmed safe to implement.

## `make-sender` is missing its fourth Mandates clause

[exec.snd.expos p24](https://wg21.link/exec.snd.expos#24) requires all four of:

1. `semiregular<Tag>`
2. `movable-value<Data>`
3. `(sender<Child> && ...)`
4. `dependent_sender<Sndr> || sender_in<Sndr>`, where `Sndr` is the resulting
   `basic-sender<Tag, decay_t<Data>, decay_t<Child>...>`

[`make_sender.hpp`](../include/beman/execution/detail/make_sender.hpp) only
constrains on the first three:

```cpp
template <typename Tag, typename Data = ..., typename... Child>
    requires ::std::semiregular<Tag> && ::beman::execution::detail::movable_value<Data> &&
             (::beman::execution::sender<Child> && ...)
constexpr auto make_sender(Tag tag, Data&& data, Child&&... child) { ... }
```

The 4th mandate isn't enforced here, and `basic_sender.hpp` (which references
`dependent_sender` for other purposes) doesn't appear to enforce it either. Net
effect: a `make_sender` call that produces a formally invalid sender (neither
dependent nor possessing well-formed completion signatures) isn't rejected at the
construction site as the spec requires; the failure would instead surface later
(e.g. inside `get_completion_signatures`) with a less direct diagnostic, or not at
all.

**Before implementing**, confirm adding `sender_in<Sndr> || dependent_sender<Sndr>`
to the constraint doesn't introduce a recursive-instantiation problem: checking
`sender_in<Sndr>` computes completion signatures at the point of sender
construction, and `make_sender` is used internally by most adaptors (`then.hpp`,
`let.hpp`, `when_all.hpp`, `bulk.hpp`, `on.hpp`, ...) to build intermediate sender
types before those types are otherwise known-valid — this is the same shape of
problem that `almost_scheduler` (see `scheduler.hpp`) was introduced to break for
`scheduler`/`get_forward_progress_guarantee`. Check whether the ~15 call sites under
`include/beman/execution/detail/` still compile with the added constraint before
landing it.

## `sched_env`'s `get_domain` query has an extra fallback not in the spec

[exec.snd.expos p10](https://wg21.link/exec.snd.expos#10) defines `SCHED-ENV(sch)`
as an object `o` such that `o.query(get_start_scheduler)` is `sch`, and
`o.query(get_domain)` is *expression-equivalent to* `sch.query(get_domain)` — i.e.
if `sch` has no `get_domain` query, `o.query(get_domain)` should be equally
ill-formed.

[`sched_env.hpp`](../include/beman/execution/detail/sched_env.hpp) instead falls
back to `default_domain{}`:

```cpp
auto query(::beman::execution::get_domain_t q) const noexcept {
    if constexpr (requires { this->sched.query(q); })
        return this->sched.query(q);
    else
        return ::beman::execution::default_domain{};
}
```

This is the `get_domain` *CPO's* own fallback behavior leaking into an exposition
helper that per spec shouldn't have one. Used by `let.hpp`, `on.hpp`, and
`starts_on.hpp`, so it's load-bearing, not theoretical.

**Attempted fix (reverted):** making the `get_domain` query ill-formed when
`sched.query(get_domain)` isn't well-formed (i.e. dropping the `else` branch)
causes cascading build failures elsewhere in the codebase — something downstream
currently relies on `sched_env`'s `get_domain` query always succeeding. Needs
investigation into what depends on the current (spec-deviating) fallback behavior
before it can be tightened; not a quick fix.

## `default-impls::get-state` isn't unconditionally `noexcept`

[exec.snd.expos p37](https://wg21.link/exec.snd.expos#37) declares the
`get-state` lambda of `default-impls` as `noexcept`. Its body calls
`allocator-aware-forward` ([exec.snd.expos p54](https://wg21.link/exec.snd.expos#54)),
which, when the receiver's environment provides an allocator, creates a new
object via `make_obj_using_allocator`. That construction can throw, and because
the lambda is `noexcept` the spec's behavior is `std::terminate()`.

[`default_impls.hpp`](../include/beman/execution/detail/default_impls.hpp)'s
`get_state_impl::operator()` is only conditionally `noexcept` (it propagates the
`noexcept`-ness of `allocator_aware_forward`), so an exception thrown while
constructing the state with the allocator escapes from `connect` instead of
terminating.

The implementation's behavior is arguably more useful than the spec's; this may
be worth raising as a spec issue rather than "fixing" the implementation.
(`allocator_aware_forward` itself matches the three Returns cases of p55; it's the
helper the spec calls `allocator-aware-forward`.)

## `default-impls::connect` creates a cyclic dependency

A direct implementation of `default-impls:connect` would close a cyclic dependency.
To avoid that, the relevant dispatch between the `Tag::connect` and the default
implementation is made by `basic_sender` (currently, 2027-01-01, using `basic_sender_connect_impl`).

## `not_a_sender` doesn't properly check for not being a dependent sender

Doing that check properly requires C++26 but the library currently also compiles
for earlier revisions.

## `not_a_scheduler` is a `scheduler`

The specification seems to hint at <code><i>not-a-scheduler</i></code> match the
<code>scheduler</code> concept but still not being a scheduler because its sender
isn't a usable scheduler. However, it doesn't actually list the relevant members: it
is lacking an equality operator and a `get_forward_progress_guarantee` query. This
implementations version has both of these and, thus, `scheduler<not_a_scheduler>` is
`true`.

## `stopped_as_optional::check_types` isn't quite right

The implementation uses `single_sender_value_type` with a mandatory env while the spec
uses `FWD-ENV-T(Env)...` which can be empty.
Separately, the spec's `transform_sender` only returns `not-a-sender()`
when the child isn't `sender_in`. If the child's value type is `void`,
it forms `optional<void>`, which is ill-formed. The library reports
this with a `static_assert` instead. LWG candidate: return `not-a-sender()`
when `single-sender-value-type` is `void` or ill-formed.

## `dependent_sender` logic in the spec seems wrong

- `basic-sender` always passes a single `E` to `check-types` instead of forwarding the pack
- likewise `read_env`'s single-Env `check-types` should use a pack.

## `stopped_as_optional` and `stopped_as_error` are dependent with a non-dependent child

[exec.adapt.general] p3.5 says an adaptor whose children are all non-dependent is itself
non-dependent. In the library, `dependent_sender<decltype(stopped_as_error(just(1), 0))>`
and `dependent_sender<decltype(stopped_as_optional(just(1)))>` are both `true`:
`get_completion_signatures<Sndr>()` without an environment throws
`dependent_sender_error`, because both algorithms only provide their completion
signatures via `transform_sender`, which needs an environment.

The spec has the same shape (both are `make-sender(...)` plus a `transform_sender` that
is only applied when an environment is given). Without an environment the spec's
`basic-sender` derives the signatures from the untransformed sender, whose
`default-impls::complete` just forwards the child's completions, so the result isn't
dependent but its signatures are those of the child, not of the adaptor. LWG candidate:
either these adaptors are dependent by design (and p3.5 needs an exception), or they
need completion signatures that don't rely on `transform_sender`.

## `inline_attrs` prefers `get_start_scheduler` over `get_scheduler`

Without both some tests fail. The general move is towards using `get_start_scheduler`.

## `connect` isn't customized via `impls-for` (P4354R0)

P4354R0 added a `connect` member to `default-impls`
([exec.snd.expos p40](https://wg21.link/exec.snd.expos#40)) and `basic-sender::connect`
([exec.snd.expos p44](https://wg21.link/exec.snd.expos#44)) now calls
`impls-for<Tag>::connect`. [exec.let](https://wg21.link/exec.let) uses this to return its
`let-state` directly as operation state: `let-tag`, `let-data`, and the `transform_sender`
member are gone.

[`default_impls.hpp`](../include/beman/execution/detail/default_impls.hpp) has no `connect`,
[`basic_sender.hpp`](../include/beman/execution/detail/basic_sender.hpp) always creates a
`basic_operation`, and [`let.hpp`](../include/beman/execution/detail/let.hpp) customizes
`get_state` and `complete` instead. No observable difference is known so far, but `let`
wasn't reviewed against the new wording.

## `with_error`'s deduction guide uses a forwarding reference

[execution.syn](https://wg21.link/execution.syn) declares the deduction guide as
`with_error(E) -> with_error<E>`.
[`with_error.hpp`](../include/beman/execution/detail/with_error.hpp) uses
`with_error(E&&) -> with_error<E>`. For an lvalue `e` of type `int` the type of
`with_error(e)` is `with_error<int&>` instead of `with_error<int>`.
