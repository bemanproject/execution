# Implementation Status
<!-- SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception -->

Meaning of the status indicators (in order best to worst):

- ❎: reviewed and not applicable (e.g. because a section doesn't provide something which would be reflected in code)
- ✅: reviewed and OK
- 🔴: reviewed and found incomplete
- 🚧: no or incomplete review
- ✳️: something unreferenced in the specification

The indicators come in groups of threes:
1. The item is implemented
2. The item is tested
3. The item is documented (for a somewhat loose definition of "documented": something is said in the [overview](https://github.com/bemanproject/execution/blob/main/docs/overview.md))

Each section containing subelements reflects the state of the "worst" element.

This document was last checked against
[cplusplus/draft@556b29df](https://github.com/cplusplus/draft/commit/556b29df2530e8e5127c52081d6020f1f4218997) (2026-12-30).
Run `bin/check-spec-status.py` to see what is missing here and what changed in the draft
since then. Any section with changed wording needs another review. Once these are dealt with,
record the new version using `bin/check-spec-status.py --set-baseline`.

# 🔴✅🔴 [exec](https://wg21.link/exec) Execution control library
## ✅✅✅ [exec.general](https://wg21.link/exec.general) General

- ❎❎❎ [<code><i>MANDATE-NOTHROW</i>(expr)</code>](https://wg21.link/exec.general#5) ⇒ <code>noexcept(<i>expr</i>)</code> is <code>true</code>
- ✅✅✅ [<code><i>MATCHING-SIG</i>&lt;F1, F2&gt;</code>](https://wg21.link/exec.general#6): [<code>matching_sig.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/matching_sig.hpp)
- ✅✅✅ [<code><i>AS-EXCEPT-PTR</i>(error)</code>](https://wg21.link/exec.general#7): [<code>as_except_ptr.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/as_except_ptr.hpp)
- ❎❎❎ [<code><i>AS-CONST</i>(expr)</code>](https://wg21.link/exec.general#8) ⇒ [<code>std::as_const(expr)</code>](https://wg21.link/utility.as.const)

## ✅✅✅ [exec.queryable](https://wg21.link/exec.queryable) Query and queryables
### ❎❎❎ [exec.queryable.general](https://wg21.link/exec.queryable.general) General
### ✅✅✅ [exec.queryable.concept](https://wg21.link/exec.queryable.concept) Queryable concept

- ✅✅✅ [<code><i>queryable</i>&lt;Q&gt;</code>](https://wg21.link/exec.queryable.concept#1): [<code>queryable.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/queryable.hpp)

## ❎❎❎ [exec.async.ops](https://wg21.link/exec.async.ops) Asynchronous operations
## 🔴✅🔴 [execution.syn](https://wg21.link/execution.syn) Header <code>&lt;execution&gt;</code> synopsis

- ✅✅🔴 [<code>is_execution_policy&lt;T&gt;</code>](https://wg21.link/execution.syn): [<code>execution_policy.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/execution_policy.hpp)
- ✅✅🔴 [<code>is_execution_policy_v&lt;T&gt;</code>](https://wg21.link/execution.syn): [<code>execution_policy.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/execution_policy.hpp)
- ✅✅🔴 [<code>sequenced_policy&lt;T&gt;</code>](https://wg21.link/execution.syn): [<code>execution_policy.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/execution_policy.hpp)
- ✅✅🔴 [<code>parallel_policy&lt;T&gt;</code>](https://wg21.link/execution.syn): [<code>execution_policy.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/execution_policy.hpp)
- ✅✅🔴 [<code>parallel_unsequenced_policy&lt;T&gt;</code>](https://wg21.link/execution.syn): [<code>execution_policy.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/execution_policy.hpp)
- ✅✅🔴 [<code>unsequenced_policy&lt;T&gt;</code>](https://wg21.link/execution.syn): [<code>execution_policy.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/execution_policy.hpp)
- ✅✅🔴 [<code>seq</code>](https://wg21.link/execution.syn): [<code>execution_policy.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/execution_policy.hpp)
- ✅✅🔴 [<code>par</code>](https://wg21.link/execution.syn): [<code>execution_policy.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/execution_policy.hpp)
- ✅✅🔴 [<code>par_unseq</code>](https://wg21.link/execution.syn): [<code>execution_policy.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/execution_policy.hpp)
- ✅✅🔴 [<code>unseq</code>](https://wg21.link/execution.syn): [<code>execution_policy.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/execution_policy.hpp)
- ✅✅✅ [<code><i>movable-value</i>&lt;T&gt;</code>](https://wg21.link/execution.syn): [<code>movable_value.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/movable_value.hpp)
- ✅✅✅ [<code><i>decays-to</i></code>](https://wg21.link/execution.syn): [<code>decays_to.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/decays_to.hpp)
- ✅✅✅ [<code><i>class-type</i></code>](https://wg21.link/execution.syn): [<code>class_type.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/class_type.hpp)
- ✅✅✅ [<code><i>queryable</i>&lt;Q&gt;</code>](https://wg21.link/exec.queryable.concept#1): [<code>queryable.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/queryable.hpp)
- ✅✅✅ [<code><i>single-sender-value-type</i>&lt;Sndr, Env...&gt;</code>](https://wg21.link/execution.syn#2): [<code>single_sender_value_type.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/single_sender_value_type.hpp)
- ✅✅✅ [<code><i>single-sender</i>&lt;Sndr, Env...&gt;</code>](https://wg21.link/execution.syn#3): [<code>single_sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/single_sender.hpp)
- ✅✅✅ [<code>dependent_sender_error</code>](https://wg21.link/execution.syn): [<code>dependent_sender_error.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/dependent_sender_error.hpp)
- ❎❎❎ [<code><i>forwarding-query</i>&lt;T&gt;</code>](https://wg21.link/execution.syn): [<code>forwarding_query.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/forwarding_query.hpp): the implementation uses <code>forwarding_query(T{})</code> directly
- ✅✅🔴 [<code>stop_token_of_t&lt;T&gt;</code>](https://wg21.link/execution.syn): [<code>stop_token_of_t.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_token_of_t.hpp)
- ✅✅🔴 [<code>env_of_t&lt;T&gt;</code>](https://wg21.link/execution.syn): [<code>env_of_t.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/env_of_t.hpp)
- ✅✅✅ [<code>scheduler_tag</code>](https://wg21.link/execution.syn): [<code>scheduler_tag.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/scheduler_tag.hpp)
- ✅✅✅ [<code>receiver_tag</code>](https://wg21.link/execution.syn): [<code>receiver.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/receiver.hpp)
- ✅✅✅ [<code>operation_state_tag</code>](https://wg21.link/execution.syn): [<code>operation_state.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/operation_state.hpp)
- ✅✅✅ [<code>sender_tag</code>](https://wg21.link/execution.syn): [<code>sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender.hpp)
- ✅✅🔴 [<code><i>type-list</i>&lt;Ts...&gt;</code>](https://wg21.link/execution.syn): [<code>type_list.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/type_list.hpp)
- ✅✅🔴 [<code><i>decayed-tuple</i>&lt;Ts...&gt;</code>](https://wg21.link/execution.syn): [<code>decayed_tuple.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/decayed_tuple.hpp)
- ✅✅🔴 [<code><i>variant-or-empty</i>&lt;Ts...&gt;</code>](https://wg21.link/execution.syn#1): [<code>variant_or_empty.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/variant_or_empty.hpp)
- ✅✅🔴 [<code><i>empty-variant</i></code>](https://wg21.link/execution.syn#1): [<code>variant_or_empty.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/variant_or_empty.hpp)
- ✅✅🔴 [<code><i>valid-completion-signatures</i>&lt;Sigs&gt;</code>](https://wg21.link/execution.syn#4): [<code>valid_completion_signatures.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/valid_completion_signatures.hpp)
- ✅✅🔴 [<code>completion_signatures_of_t&lt;Sndr, Env...&gt;</code>](https://wg21.link/execution.syn): [<code>completion_signatures_of_t.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/completion_signatures_of_t.hpp)
- ✅✅🔴 [<code>connect_result_t&lt;Sndr, Rcvr&gt;</code>](https://wg21.link/execution.syn): [<code>connect_result_t.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/connect_result_t.hpp)
- ✅✅🔴 [<code>schedule_result_t&lt;Sch&gt;</code>](https://wg21.link/execution.syn): [<code>schedule_result_t.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/schedule_result_t.hpp)
- 🔴✅🔴 [<code>with_error&lt;E&gt;</code>](https://wg21.link/execution.syn): [<code>with_error.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/with_error.hpp) 🚨 the deduction guide differs from the specification

## ✅✅🔴 [exec.queries](https://wg21.link/exec.queries) Queries
### ✅✅✅ [exec.queries.expos](https://wg21.link/exec.queries.expos) Query utilities

- ✅✅✅ [<code><i>TRY-QUERY</i>(q, tag, a...)</code>](https://wg21.link/exec.queries.expos#2): [<code>try_query.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/try_query.hpp)
- ✅✅✅ [<code><i>HIDE-SCHED</i>(q, tag, a...)</code>](https://wg21.link/exec.queries.expos#3): [<code>hide_sched.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/hide_sched.hpp)

### ✅✅✅ [exec.fwd.env](https://wg21.link/exec.fwd.env) <code>forwarding_query</code>: [<code>forwarding_query.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/forwarding_query.hpp)
### ✅✅✅ [exec.get.allocator](https://wg21.link/exec.get.allocator) <code>get_allocator</code>: [<code>get_allocator.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_allocator.hpp)
### ✅✅🔴 [exec.get.scheduler.allocator](https://wg21.link/exec.get.scheduler.allocator) <code>get_scheduler_allocator</code>: [<code>get_scheduler_allocator.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_scheduler_allocator.hpp)
### ✅✅✅ [exec.get.stop.token](https://wg21.link/exec.get.stop.token) <code>get_stop_token</code>: [<code>get_stop_token.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_stop_token.hpp)
### ✅✅✅ [exec.get.env](https://wg21.link/exec.get.env) <code>execution::get_env</code>: [<code>get_env.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_env.hpp)
### ✅✅✅ [exec.get.domain](https://wg21.link/exec.get.domain) <code>execution::get_domain</code>: [<code>get_domain.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_domain.hpp)
### ✅✅✅ [exec.get.scheduler](https://wg21.link/exec.get.scheduler) <code>execution::get_scheduler</code>: [<code>get_scheduler.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_scheduler.hpp)
### ✅✅✅ [exec.get.start.scheduler](https://wg21.link/exec.get.start.scheduler) <code>execution::get_start_scheduler</code>: [<code>get_start_scheduler.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_start_scheduler.hpp)
### ✅✅✅ [exec.get.delegation.scheduler](https://wg21.link/exec.get.delegation.scheduler) <code>execution::get_delegation_scheduler</code>: [<code>get_delegation_scheduler.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_delegation_scheduler.hpp)
### ✅✅✅ [exec.get.fwd.progress](https://wg21.link/exec.get.fwd.progress) <code>execution::get_forward_progress_guarantee</code>

- ✅✅✅ [<code>forward_progress_guarantee</code>](https://wg21.link/exec.get.fwd.progress): [<code>get_forward_progress_guarantee.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_forward_progress_guarantee.hpp)
- ✅✅✅ [<code>get_forward_progress_guarantee</code>](https://wg21.link/exec.get.fwd.progress#2): [<code>get_forward_progress_guarantee.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_forward_progress_guarantee.hpp)

### ✅✅✅ [exec.get.compl.sched](https://wg21.link/exec.get.compl.sched) <code>execution::get_completion_scheduler</code>: [<code>get_completion_scheduler.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_completion_scheduler.hpp)
### ✅✅✅ [exec.get.compl.domain](https://wg21.link/exec.get.compl.domain) <code>execution::get_completion_domain</code>: [<code>get_completion_domain.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_completion_domain.hpp)

### ✅✅✅ [exec.get.await.adapt](https://wg21.link/exec.get.await.adapt) <code>execution::get_await_completion_adaptor</code>: [<code>get_await_completion_adaptor.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_await_completion_adaptor.hpp)
## ✅✅✅ [exec.sched](https://wg21.link/exec.sched) Schedulers

- ✅✅✅ [<code>scheduler</code>](https://wg21.link/exec.sched#1): [<code>scheduler.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/scheduler.hpp)
- ✅✅✅ [<code><i>infallible-scheduler</i></code>](https://wg21.link/exec.sched#8): [<code>infallible_scheduler.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/infallible_scheduler.hpp)

## ✅✅✅ [exec.recv](https://wg21.link/exec.recv) Receivers
### ✅✅✅ [exec.recv.concepts](https://wg21.link/exec.recv.concepts) Receiver concepts

- ✅✅✅ [<code>receiver</code>](https://wg21.link/exec.recv.concepts#1): [<code>receiver.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/receiver.hpp)
- ✅✅✅ [<code><i>valid-completion-for</i></code>](https://wg21.link/exec.recv.concepts#1): [<code>valid_completion_for.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/valid_completion_for.hpp)
- ✅✅✅ [<code><i>has-completions</i></code>](https://wg21.link/exec.recv.concepts#1): [<code>has_completions.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/has_completions.hpp)
- ✅✅✅ [<code><i>receiver-of</i></code>](https://wg21.link/exec.recv.concepts#1): [<code>receiver_of.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/receiver_of.hpp)
- ✅✅✅ [<code>inlinable_receiver</code>](https://wg21.link/exec.recv.concepts#4): [<code>inlinable_receiver.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/inlinable_receiver.hpp)

### ✅✅✅ [exec.set.value](https://wg21.link/exec.set.value) <code>execution::set_value</code>: [<code>set_value.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/set_value.hpp)
### ✅✅✅ [exec.set.error](https://wg21.link/exec.set.error) <code>execution::set_error</code>: [<code>set_error.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/set_error.hpp)
### ✅✅✅ [exec.set.stopped](https://wg21.link/exec.set.stopped) <code>execution::set_stopped</code>: [<code>set_stopped.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/set_stopped.hpp)
## ✅✅✅ [exec.opstate](https://wg21.link/exec.opstate) Operation states
### ✅✅✅ [exec.opstate.general](https://wg21.link/exec.opstate.general) General: [<code>operation_state.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/operation_state.hpp)
### ✅✅✅ [exec.opstate.start](https://wg21.link/exec.opstate.start) <code>execution::start</code>: [<code>start.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/start.hpp)
## 🔴✅🔴 [exec.snd](https://wg21.link/exec.snd) Senders
### ❎❎❎ [exec.snd.general](https://wg21.link/exec.snd.general) General
### 🔴✅🔴 [exec.snd.expos](https://wg21.link/exec.snd.expos) Exposition-only entities

- ✅✅✅ [exec.snd.expos p4](https://wg21.link/exec.snd.expos#4) <code><i>FWD-ENV</i>(env)</code>: [<code>fwd_env.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/fwd_env.hpp)
- ✅✅✅ [exec.snd.expos p4](https://wg21.link/exec.snd.expos#4) <code><i>FWD-ENV-T</i>(Env)</code>: [<code>fwd_env.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/fwd_env.hpp)
- ✅✅✅ [exec.snd.expos p5](https://wg21.link/exec.snd.expos#5) <code><i>MAKE-ENV</i>(q, v)</code>: [<code>make_env.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/make_env.hpp)
- ✅✅✅ [exec.snd.expos p6](https://wg21.link/exec.snd.expos#6) <code><i>JOIN-ENV</i>(ev1, ev2)</code>: [<code>join_env.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/join_env.hpp)
- ✅✅✅ [exec.snd.expos p8](https://wg21.link/exec.snd.expos#8) <code><i>COMMON-DOMAIN</i>(domains...)</code>: [<code>common_domain.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/common_domain.hpp)
- ✅✅✅ [exec.snd.expos p9](https://wg21.link/exec.snd.expos#9) <code><i>COMPL-DOMAIN</i>(sndr, ev...)</code>: [<code>compl_domain.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/compl_domain.hpp) 🚨 the name appears to be unused!
- ✅✅✅ [exec.snd.expos p10](https://wg21.link/exec.snd.expos#10) <code><i>SCHED-ENV</i>(sch)</code>: [<code>sched_env.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sched_env.hpp)
- ✅✅✅ [exec.snd.expos p11](https://wg21.link/exec.snd.expos#11) <code><i>SET-VALUE</i>(rcvr, expr)</code>: [<code>set_value.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/set_value.hpp), <code><i>TRY-EVAL</i>(expr)</code>: [<code>common.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/common.hpp), <code><i>TRY-SET-VALUE</i>(rcvr, expr)</code>
- ✅✅✅ [exec.snd.expos p12](https://wg21.link/exec.snd.expos#12) <code><i>query-with-default</i>(tag, env, value)</code>: [<code>query_with_default.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/query_with_default.hpp)
- ✅✅🔴 [exec.snd.expos p15](https://wg21.link/exec.snd.expos#15) <code><i>emplace-from</i>{fun}</code>: [<code>emplace_from.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/emplace_from.hpp)
- ✅✅🔴 [exec.snd.expos p16](https://wg21.link/exec.snd.expos#16) <code><i>on-stop-request</i>{stop_source}</code>: [<code>on_stop_request.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/on_stop_request.hpp)
- ✅✅✅ [exec.snd.expos p17](https://wg21.link/exec.snd.expos#17) <code><i>product-type</i>{members...}</code>: [<code>product_type.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/product_type.hpp)
- ✅✅✅ [exec.snd.expos p23](https://wg21.link/exec.snd.expos#23) <code><i>valid-specialization</i>&lt;T, Args...&gt;</code>: [<code>valid_specialization.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/valid_specialization.hpp)
- ✅✅✅ [exec.snd.expos p24](https://wg21.link/exec.snd.expos#24) <code><i>make-sender</i>(tag, data = <i>empty</i>{}, child...)</code>: [<code>make_sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/make_sender.hpp)
- ✅✅🔴 [exec.snd.expos p27](https://wg21.link/exec.snd.expos#27)

    - ✅✅🔴 <code><i>state-type</i>&lt;Sndr, Rcvr&gt;</code>: [<code>state_type.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/state_type.hpp)
    - ✅✅🔴 <code><i>env-type</i>&lt;Index, Sndr, Rcvr&gt;</code>: [<code>env_type.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/env_type.hpp)
    - ✅✅🔴 <code><i>data-type</i>&lt;Sndr&gt;</code>: [<code>data_type.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/data_type.hpp)
    - ✅✅🔴 <code><i>child-type</i>&lt;Sndr, I = 0&gt;</code>: [<code>child_type.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/child_type.hpp)
    - ✅✅🔴 <code><i>indices-for</i>&lt;Sndr&gt;</code>: [<code>indices_for.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/indices_for.hpp)
    - ✅✅🔴 <code><i>basic-state</i>&lt;Sndr&gt;</code>: [<code>basic_state.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/basic_state.hpp)

- ✅✅🔴 [exec.snd.expos p29](https://wg21.link/exec.snd.expos#29) <code><i>basic-receiver</i>&lt;Sndr, Rcvr, Index&gt;</code>: [<code>basic_receiver.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/basic_receiver.hpp)
- ✅✅🔴 [exec.snd.expos p30](https://wg21.link/exec.snd.expos#30) <code><i>connect-all</i>{&op, sndr, indices}</code>: [<code>connect_all.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/connect_all.hpp)
- ✅✅🔴 [exec.snd.expos p33](https://wg21.link/exec.snd.expos#33) <code><i>basic-operation</i>&lt;Sndr, Rcvr&gt;</code>: [<code>basic_operation.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/basic_operation.hpp)
- 🔴✅🔴 [exec.snd.expos p35](https://wg21.link/exec.snd.expos#35) <code><i>default-impls</i></code>: [<code>default_impls.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/default_impls.hpp) 🚨 verify <code><i>check-types</i></code> and <code><i>impls-for</i></code> members; <code><i>connect</i></code> ([p40](https://wg21.link/exec.snd.expos#40), P4354R0) is missing
- 🔴✅🔴 [exec.snd.expos p44](https://wg21.link/exec.snd.expos#44) <code><i>basic-sender</i>&lt;Tag, Data, Child...&gt;</code>: [<code>basic_sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/basic_sender.hpp) 🚨 <code>connect</code> doesn't use <code><i>impls-for</i>&lt;Tag&gt;::<i>connect</i></code> (P4354R0)
- ✅✅✅ [exec.snd.expos p50](https://wg21.link/exec.snd.expos#50) <code><i>overload-set</i>&lt;Funs...&gt;</code>: [<code>overload_set.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/overload_set.hpp)
- ✅✅✅ [exec.snd.expos p51](https://wg21.link/exec.snd.expos#51) <code><i>not-a-sender</i></code>: [<code>not_a_sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/not_a_sender.hpp)
- ✅✅✅ [exec.snd.expos p52](https://wg21.link/exec.snd.expos#52) <code><i>not-a-scheduler</i></code>: [<code>not_a_scheduler.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/not_a_scheduler.hpp)
- ✅✅✅ [exec.snd.expos p53](https://wg21.link/exec.snd.expos#53) <code><i>decay-copyable-result-datums</i></code>: [<code>decay_copyable_result_datums.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/decay_copyable_result_datums.hpp)
- ✅✅🔴 [exec.snd.expos p54](https://wg21.link/exec.snd.expos#54) <code><i>allocator-aware-forward(obj, env)</i></code>: [<code>allocator_aware_forward.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/allocator_aware_forward.hpp)
- ✅✅✅ [exec.snd.expos p56](https://wg21.link/exec.snd.expos#56) <code><i>call-with-default(fn, value, args...)</i></code>: [<code>call_with_default.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/call_with_default.hpp)
- ✅✅🔴 [exec.snd.expos p59](https://wg21.link/exec.snd.expos#59) <code><i>inline-attrs</i>&lt;T&gt;</code>: [<code>inline_attrs.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/inline_attrs.hpp)

### ✅✅🔴 [exec.snd.concepts](https://wg21.link/exec.snd.concepts) Sender concepts

- ✅✅🔴 [exec.snd.concepts p1](https://wg21.link/exec.snd.concepts#1) <code><i>is-constant</i>&lt;Value&gt;</code>: [<code>is_constant.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/is_constant.hpp)
- ✅✅🔴 [exec.snd.concepts p1](https://wg21.link/exec.snd.concepts#1) <code><i>is-sender</i>&lt;Value&gt;</code>: [<code>sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender.hpp)
- ✅✅🔴 [exec.snd.concepts p1](https://wg21.link/exec.snd.concepts#1) <code><i>enable-sender</i>&lt;Value&gt;</code>: [<code>sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender.hpp)
- ✅✅✅ [exec.snd.concepts p1](https://wg21.link/exec.snd.concepts#1) <code><i>is-dependent-sender-helper</i>&lt;Sndr&gt;</code>: [<code>is_dependent_sender_helper.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/is_dependent_sender_helper.hpp)
- ✅✅✅ [exec.snd.concepts p1](https://wg21.link/exec.snd.concepts#1) <code>sender&lt;T&gt;</code>: [<code>sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender.hpp)
- ✅✅✅ [exec.snd.concepts p1](https://wg21.link/exec.snd.concepts#1) <code>sender_in&lt;T, Env...&gt;</code>: [<code>sender_in.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender_in.hpp)
- ✅✅✅ [exec.snd.concepts p1](https://wg21.link/exec.snd.concepts#1) <code>dependent_sender&lt;T, Env...&gt;</code>: [<code>dependent_sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/dependent_sender.hpp)
- ✅✅✅ [exec.snd.concepts p1](https://wg21.link/exec.snd.concepts#1) <code><i>sender-to</i>&lt;Sndr, Rcvr&gt;</code>: [<code>sender_to.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender_to.hpp)
- ✅✅✅ [exec.snd.concepts p5](https://wg21.link/exec.snd.concepts#5) <code><i>value-signature</i>&lt;As...&gt;</code>: [<code>value_signature.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/value_signature.hpp)
- ✅✅✅ [exec.snd.concepts p5](https://wg21.link/exec.snd.concepts#5) <code><i>sender-in-of-impl</i>&lt;Sndr, SetValue, Env...&gt;</code>: [<code>sender_in_of_impl.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender_in_of_impl.hpp)
- ✅✅✅ [exec.snd.concepts p5](https://wg21.link/exec.snd.concepts#5) <code><i>sender-in-of</i>&lt;Sndr, Env, Values...&gt;</code>: [<code>sender_in_of.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender_in_of.hpp)
- ✳️✳️✳️ [exec.snd.concepts p5](https://wg21.link/exec.snd.concepts#5) <code><i>sender-of</i>&lt;Sndr, Values...&gt;</code>: [<code>sender_of.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender_of.hpp)
- ✅✅✅ [exec.snd.concepts p6](https://wg21.link/exec.snd.concepts#6) <code>tag_of_t&lt;Sndr&gt;</code>: [<code>tag_of_t.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/tag_of_t.hpp)
- ✅✅✅ [exec.snd.concepts p7](https://wg21.link/exec.snd.concepts#7) <code><i>sender-for</i>&lt;Sndr, tag&gt;</code>: [<code>sender_for.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender_for.hpp)
- ✅✅✅ [exec.snd.concepts p8](https://wg21.link/exec.snd.concepts#8) <code><i>SET-VALUE-SIG(T)</i></code> [<code>value_signature.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/value_signature.hpp)

### ✅✅🔴 [exec.awaitable](https://wg21.link/exec.awaitable) Awaitable helpers

- ✅✅🔴 [exec.awaitable p2](https://wg21.link/exec.awaitable#2) <code><i>GET-AWAITER(c, p)</i></code>: [<code>get_awaiter.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_awaiter.hpp)
- ✅✅🔴 [exec.awaitable p3](https://wg21.link/exec.awaitable#3) <code><i>await-suspend-result</i>&lt;T&gt;</code>: [<code>await_suspend_result.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/await_suspend_result.hpp)
- ✅✅🔴 [exec.awaitable p3](https://wg21.link/exec.awaitable#3) <code><i>is-awaiter</i>&lt;A, Promise...&gt;</code>: [<code>is_awaiter.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/is_awaiter.hpp)
- ✅✅🔴 [exec.awaitable p3](https://wg21.link/exec.awaitable#3) <code><i>is-awaitable</i>&lt;C, Promise...&gt;</code>: [<code>is_awaitable.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/is_awaitable.hpp)
- ✅✅🔴 [exec.awaitable p5](https://wg21.link/exec.awaitable#5) <code><i>has-as-awaitable</i>&lt;T, Promise&gt;</code>: [<code>has_as_awaitable.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/has_as_awaitable.hpp)
- ✅✅🔴 [exec.awaitable p5](https://wg21.link/exec.awaitable#5) <code><i>with-await-transform</i>&lt;Derived&gt;</code>: [<code>with_await_transform.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/with_await_transform.hpp)
- ✅✅🔴 [exec.awaitable p6](https://wg21.link/exec.awaitable#6) <code><i>env-promise</i>&lt;Env&gt;</code>: [<code>env_promise.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/env_promise.hpp)

### ✅✅🔴 [exec.domain.indeterminate](https://wg21.link/exec.domain.indeterminate) <code>execution::indeterminate_domain</code>: [<code>indeterminate_domain.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/indeterminate_domain.hpp)
### ✅✅🔴 [exec.domain.default](https://wg21.link/exec.domain.default) <code>execution::default_domain</code>: [<code>default_domain.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/default_domain.hpp)
### ✅✅🔴 [exec.snd.transform](https://wg21.link/exec.snd.transform) <code>execution::transform_sender</code>: [<code>transform_sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/transform_sender.hpp)
### ✅✅🔴 [exec.snd.apply](https://wg21.link/exec.snd.apply) <code>execution::apply_sender</code>: [<code>apply_sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/apply_sender.hpp)
### ✅✅✅ [exec.getcomplsigs](https://wg21.link/exec.getcomplsigs) <code>execution::get_completion_signatures</code>: [<code>get_completion_signatures.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_completion_signatures.hpp)
### ✅✅🔴 [exec.connect](https://wg21.link/exec.connect) <code>execution::connect</code>

- ✅✅✅ [exec.connect p2](https://wg21.link/exec.connect#2) <code>connect(sndr, rcvr)</code>: [<code>connect.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/connect.hpp)
- ✅✅✅ [exec.connect p3](https://wg21.link/exec.connect#3) <code><i>connect-awaitable-promise</i></code>: [<code>operation_state_task.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/operation_state_task.hpp)
- ✅✅✅ [exec.connect p4](https://wg21.link/exec.connect#4) <code><i>operation-state-task</i></code>: [<code>operation_state_task.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/operation_state_task.hpp)
- ✅✅🔴 [exec.connect p5](https://wg21.link/exec.connect#5) <code><i>await-result-type</i>&lt;DS, Promise&gt;</code>: [<code>await_result_type.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/await_result_type.hpp)
- ✅✅🔴 [exec.connect p5](https://wg21.link/exec.connect#5) <code><i>suspend-complete</i>(fun, as...)</code>: [<code>suspend_complete.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/suspend_complete.hpp)
- ✅✅🔴 [exec.connect p5](https://wg21.link/exec.connect#5) <code><i>connect-awaitable</i>(sndr, rcvr)</code>: [<code>connect_awaitable.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/connect_awaitable.hpp)

## ✅✅✅ [exec.factories](https://wg21.link/exec.factories) Sender factories
### ✅✅✅ [exec.schedule](https://wg21.link/exec.schedule) <code>execution::schedule</code>: [<code>schedule.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/schedule.hpp)
### ✅✅✅ [exec.just](https://wg21.link/exec.just) <code>execution::just</code>, <code>execution::just_error</code>, <code>execution::just_stopped</code>: [<code>just.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/just.hpp)
### ✅✅✅ [exec.read.env](https://wg21.link/exec.read.env) <code>execution::read_env</code>: [<code>read_env.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/read_env.hpp)
## 🔴✅🔴 [exec.adapt](https://wg21.link/exec.adapt) Sender adaptors
### ✅✅🔴 [exec.adapt.general](https://wg21.link/exec.adapt.general) General

### ✅✅🔴 [exec.adapt.obj](https://wg21.link/exec.adapt.obj) Closure objects: <code>execution::sender_adaptor_closure</code>: [<code>sender_adaptor_closure.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender_adaptor_closure.hpp)

- 🚧 [exec.adapt.obj p1](https://wg21.link/exec.adapt.obj#1) verify senders are pipeable
- 🚧 [exec.adapt.obj p1](https://wg21.link/exec.adapt.obj#1) verify pipeable sender adaptor closure objects compose

### ✅✅✅ [exec.write.env](https://wg21.link/exec.write.env) <code>execution::write_env</code>: [<code>write_env.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/write_env.hpp)
### ✅✅✅ [exec.unstoppable](https://wg21.link/exec.unstoppable) <code>execution::unstoppable</code>: [<code>unstoppable.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/unstoppable.hpp)
### ✅✅✅ [exec.starts.on](https://wg21.link/exec.starts.on) <code>execution::starts_on</code>: [<code>starts_on.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/starts_on.hpp)
### ✅✅✅ [exec.continues.on](https://wg21.link/exec.continues.on) <code>execution::continues_on</code>: [<code>continues_on.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/continues_on.hpp)
### ✅✅✅ [exec.schedule.from](https://wg21.link/exec.schedule.from) <code>execution::schedule_from</code>: [<code>schedule_from.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/schedule_from.hpp)
### ✅✅✅ [exec.on](https://wg21.link/exec.on) <code>execution::on</code>: [<code>on.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/on.hpp)
### ✅✅✅ [exec.then](https://wg21.link/exec.then) <code>execution::then</code>, <code>execution::upon_error</code>, <code>execution::upon_stopped</code>: [<code>then.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/then.hpp)

### 🔴✅✅ [exec.let](https://wg21.link/exec.let) <code>execution::let_value</code>, <code>execution::let_error</code>, <code>execution::let_stopped</code>: [<code>let.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/let.hpp)

- 🔴 [exec.let](https://wg21.link/exec.let) the implementation predates the changes from P4354R0

### ✅✅🔴 [exec.bulk](https://wg21.link/exec.bulk) <code>execution::bulk</code>, <code>execution::bulk_chunked</code>, and <code>execution::bulk_unchunked</code>: [<code>bulk.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/bulk.hpp)

### ✅✅✅ [exec.when.all](https://wg21.link/exec.when.all) <code>execution::when_all</code>: [<code>when_all.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/when_all.hpp), <code>execution::when_all_with_variant</code>: [<code>when_all_with_variant.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/when_all_with_variant.hpp)

- 🔴 [exec.adapt.general p3.2](https://wg21.link/exec.adapt.general#3.2) verify single child env

### ✅✅✅ [exec.into.variant](https://wg21.link/exec.into.variant) <code>execution::into_variant</code>: [<code>into_variant.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/into_variant.hpp)
### ✅✅🔴 [exec.stopped.opt](https://wg21.link/exec.stopped.opt) <code>execution::stopped_as_optional</code>: [<code>stopped_as_optional.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stopped_as_optional.hpp)
### ✅✅🔴 [exec.stopped.err](https://wg21.link/exec.stopped.err) <code>execution::stopped_as_error</code>: [<code>stopped_as_error.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stopped_as_error.hpp)

- 🚧 [exec.adapt.general p3.2](https://wg21.link/exec.adapt.general#3.2) verify single child env

### ✅✅🔴 [exec.associate](https://wg21.link/exec.associate) <code>execution::associate</code>: [<code>associate.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/associate.hpp)

- 🚧 [exec.adapt.general p3.2](https://wg21.link/exec.adapt.general#3.2) verify single child env

### ✅✅🔴 [exec.stop.when](https://wg21.link/exec.stop.when) Exposition-only <code><i>execution::stop_when</i></code>: [<code>stop_when.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_when.hpp)

- 🚧 [exec.adapt.general p3.2](https://wg21.link/exec.adapt.general#3.2) verify single child env

### ✅✅✅ [exec.spawn.future](https://wg21.link/exec.spawn.future) <code>execution::spawn_future</code>: [<code>spawn_future.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/spawn_future.hpp)

- 🚧 [exec.adapt.general p3.2](https://wg21.link/exec.adapt.general#3.2) verify single child env

## ✅✅🔴 [exec.consumers](https://wg21.link/exec.consumers) Sender consumers
### ✅✅🔴 [exec.sync.wait](https://wg21.link/exec.sync.wait) <code>this_thread::sync_wait</code>: [<code>sync_wait.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sync_wait.hpp)
### ✅✅✅ [exec.sync.wait.var](https://wg21.link/exec.sync.wait.var) <code>this_thread::sync_wait_with_variant</code>: [<code>sync_wait_with_variant.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sync_wait_with_variant.hpp)
### ✅✅🔴 [exec.spawn](https://wg21.link/exec.spawn) <code>execution::spawn</code>: [<code>spawn.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/spawn.hpp)
## ✅✅🔴 [exec.cmplsig](https://wg21.link/exec.cmplsig) Completion signatures

- ✅✅✅ [exec.cmplsig p4](https://wg21.link/exec.cmplsig#4) <code><i>completion-signature</i></code>: [<code>completion_signature.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/completion_signature.hpp)
- ✅✅🔴 [exec.cmplsig p5](https://wg21.link/exec.cmplsig#5) <code><i>indirect-meta-apply</i></code>: [<code>indirect_meta_apply.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/indirect_meta_apply.hpp)
- ✅✅🔴 [exec.cmplsig p5](https://wg21.link/exec.cmplsig#5) <code><i>always-true</i></code>: [<code>gather_signatures.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/gather_signatures.hpp)
- ❎❎🔴 [exec.cmplsig p6](https://wg21.link/exec.cmplsig#6) <code><i>META-APPLY</i></code>: [<code>gather_signatures.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/gather_signatures.hpp)
- ✅✅✅ [exec.cmplsig p6](https://wg21.link/exec.cmplsig#6) <code><i>gather-signatures</i></code>: [<code>gather_signatures.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/gather_signatures.hpp)
- ✅✅✅ [exec.cmplsig p8](https://wg21.link/exec.cmplsig#8) <code>completion_signatures</code>: [<code>completion_signatures.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/completion_signatures.hpp)
- ✅✅🔴 [exec.cmplsig p9](https://wg21.link/exec.cmplsig#9) <code>completion_signatures::<i>count-of</i></code>: [<code>completion_signatures.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/completion_signatures.hpp)
- ✅✅🔴 [exec.cmplsig p8](https://wg21.link/exec.cmplsig#8) <code>completion_signatures::<i>for-each</i></code>: [<code>completion_signatures.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/completion_signatures.hpp)
- ✅✅✅ [exec.cmplsig p8](https://wg21.link/exec.cmplsig#8) <code>value_types_of_t</code>: [<code>value_types_of_t.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/value_types_of_t.hpp)
- ✅✅✅ [exec.cmplsig p8](https://wg21.link/exec.cmplsig#8) <code>error_types_of_t</code>: [<code>error_types_of_t.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/error_types_of_t.hpp)
- ✅✅✅ [exec.cmplsig p8](https://wg21.link/exec.cmplsig#8) <code>sends_stopped</code>: [<code>sends_stopped.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sends_stopped.hpp)

## ✅✅✅ [exec.envs](https://wg21.link/exec.envs) Queryable utilities
### ✅✅✅ [exec.prop](https://wg21.link/exec.prop) Class template <code>prop</code>: [<code>prop.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/prop.hpp)
### ✅✅✅ [exec.env](https://wg21.link/exec.env) Class template <code>env</code>: [<code>env.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/env.hpp)
## ✅✅✅ [exec.ctx](https://wg21.link/exec.ctx) Execution contexts
### ✅✅✅ [exec.run.loop](https://wg21.link/exec.run.loop) <code>execution::run_loop</code>
#### ✅✅✅ [exec.run.loop.general](https://wg21.link/exec.run.loop.general) General: [<code>run_loop.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/run_loop.hpp)
#### ✅✅❎ [exec.run.loop.types](https://wg21.link/exec.run.loop.types) Associated types
#### ✅✅❎ [exec.run.loop.ctor](https://wg21.link/exec.run.loop.ctor) Constructor and destructor
#### ✅✅❎ [exec.run.loop.members](https://wg21.link/exec.run.loop.members) Member functions
## ✅✅🔴 [exec.coro.util](https://wg21.link/exec.coro.util) Coroutine utilities
### ✅✅✅ [exec.as.awaitable](https://wg21.link/exec.as.awaitable) <code>execution::as_awaitable</code>

- ✅✅✅ [exec.as.awaitable p1](https://wg21.link/exec.as.awaitable#1) <code><i>awaitable-sender</i></code>: [<code>awaitable_sender.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/awaitable_sender.hpp)
- ✳️✳️✳️ [exec.as.awaitable p1](https://wg21.link/exec.as.awaitable#1) <code><i>has-queryable-await-completion-adaptor</i></code>: 🚨 this name appears to be is unused
- ✅✅✅ [exec.as.awaitable p2](https://wg21.link/exec.as.awaitable#2) <code><i>sender-awaitable</i></code>: : [<code>sender_awaitable.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender_awaitable.hpp)
- ✅✅✅ [exec.as.awaitable p7](https://wg21.link/exec.as.awaitable#7) <code>as_awaitable</code>: : [<code>as_awaitable.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/as_awaitable.hpp)
- ✅✅✅ [exec.as.awaitable p8](https://wg21.link/exec.as.awaitable#8) <code><i>adapt-for-await-completion</i></code>: : [<code>as_awaitable.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/as_awaitable.hpp)

### ✅✅🔴 [exec.with.awaitable.senders](https://wg21.link/exec.with.awaitable.senders) <code>execution::with_awaitable_senders</code>: [<code>with_awaitable_senders.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/with_awaitable_senders.hpp)
### ✅✅✅ [exec.affine](https://wg21.link/exec.affine) <code>execution::affine</code>: [<code>affine.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/affine.hpp)
### ✅✅🔴 [exec.inline.scheduler](https://wg21.link/exec.inline.scheduler) <code>execution::inline_scheduler</code>: [<code>inline_scheduler.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/inline_scheduler.hpp)
### ✅✅🔴 [exec.task.scheduler](https://wg21.link/exec.task.scheduler) <code>execution::task_scheduler</code>: [<code>task_scheduler.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/task_scheduler.hpp)
### ✅✅🔴 [exec.task](https://wg21.link/exec.task) <code>execution::task</code>
#### ✅✅🔴 [task.overview](https://wg21.link/task.overview) <code>task</code> overview
#### ✅✅🔴 [task.class](https://wg21.link/task.class) Class template <code>task</code>
#### ✅✅🔴 [task.members](https://wg21.link/task.members) <code>task</code> members
#### ✅✅🔴 [task.state](https://wg21.link/task.state) Class template <code>task::state</code>
#### ✅✅🔴 [task.promise](https://wg21.link/task.promise) Class template <code>task::promise_type</code>
## ✅✅✅ [exec.scope](https://wg21.link/exec.scope) Execution scope utilities
### ✅✅✅ [exec.scope.concepts](https://wg21.link/exec.scope.concepts) Execution scope concepts

- ✅✅✅ [exec.scope.concepts p1](https://wg21.link/exec.scope.concepts#1) <code>scope_association</code>: [<code>scope_association.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/scope_association.hpp)
- ✅✅✅ [exec.scope.concepts p3](https://wg21.link/exec.scope.concepts#3) <code>scope_token</code>: [<code>scope_token.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/scope_token.hpp)

### ✅✅✅ [exec.counting.scopes](https://wg21.link/exec.counting.scopes) Counting scopes
#### ✅✅✅ [exec.counting.scopes.general](https://wg21.link/exec.counting.scopes.general) General

- ✅✅✅ [exec.counting.scopes.general p3](https://wg21.link/exec.counting.scopes.general#3) <code><i>scope-join-t</i></code>: [<code>counting_scope_join.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/counting_scope_join.hpp)
- ✅✅✅ [exec.counting.scopes.general p3](https://wg21.link/exec.counting.scopes.general#3) <code><i>scope-state-type</i></code>: [<code>counting_scope_base.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/counting_scope_base.hpp)
- ✅✅❎ [exec.counting.scopes.general p5](https://wg21.link/exec.counting.scopes.general#5) <code><i>association-t</i></code>: [<code>counting_scope_base.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/counting_scope_base.hpp): <code>counting_scope_base::assoc_t</code>

#### ✅✅✅ [exec.scope.simple.counting](https://wg21.link/exec.scope.simple.counting) Simple Counting Scope
##### ✅✅✅ [exec.scope.simple.counting.general](https://wg21.link/exec.scope.simple.counting.general) <code>simple_counting_scope</code>: [<code>simple_counting_scope.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/simple_counting_scope.hpp)
##### ✅✅✅ [exec.simple.counting.ctor](https://wg21.link/exec.simple.counting.ctor) Constructor and Destructor
##### ✅✅✅ [exec.simple.counting.mem](https://wg21.link/exec.simple.counting.mem) Members
##### ✅✅❎ [exec.simple.counting.token](https://wg21.link/exec.simple.counting.token) Token
#### ✅✅✅ [exec.scope.counting](https://wg21.link/exec.scope.counting) Counting Scope: <code>execution::counting_scope</code>: [<code>counting_scope.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/counting_scope.hpp)
## ✅✅🔴 [exec.par.scheduler](https://wg21.link/exec.par.scheduler) Parallel scheduler: <code>execution::parallel_scheduler</code>, <code>execution::get_parallel_scheduler</code>: [<code>parallel_scheduler.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/parallel_scheduler.hpp)
## ✅✅✅ [exec.parschedrepl](https://wg21.link/exec.parschedrepl) Namespace <code>parallel_scheduler_replacement</code>
### ❎❎❎ [exec.parschedrepl.general](https://wg21.link/exec.parschedrepl.general) General
### ✅✅✅ [exec.parschedrepl.recvproxy](https://wg21.link/exec.parschedrepl.recvproxy) Receiver proxies: <code>receiver_proxy</code>, <code>bulk_item_receiver_proxy</code>: [<code>parallel_scheduler_replacement.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/parallel_scheduler_replacement.hpp)
### ✅✅✅ [exec.parschedrepl.query](https://wg21.link/exec.parschedrepl.query) <code>query_parallel_scheduler_backend</code>: [<code>parallel_scheduler_replacement.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/parallel_scheduler_replacement.hpp)
### ✅✅✅ [exec.parschedrepl.psb](https://wg21.link/exec.parschedrepl.psb) Class <code>parallel_scheduler_backend</code>: [<code>parallel_scheduler_replacement.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/parallel_scheduler_replacement.hpp)

# 🚧🚧🔴 [thread.stoptoken](https://wg21.link/thread.stoptoken) Stop tokens
## ❎❎❎ [thread.stoptoken.intro](https://wg21.link/thread.stoptoken.intro) Introduction
## 🚧🚧🔴 [thread.stoptoken.syn](https://wg21.link/thread.stoptoken.syn) Header <code>&lt;stop_token&gt;</code> synopsis

- 🚧🚧🔴 [<code>nostopstate_t</code>](https://wg21.link/thread.stoptoken.syn): [<code>nostopstate.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/nostopstate.hpp)
- 🚧🚧🔴 [<code>nostopstate</code>](https://wg21.link/thread.stoptoken.syn): [<code>nostopstate.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/nostopstate.hpp)
- 🚧🚧🔴 [<code>stop_callback_for_t&lt;T, CallbackFn&gt;</code>](https://wg21.link/thread.stoptoken.syn): [<code>stop_callback_for_t.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_callback_for_t.hpp)

## 🚧🚧🔴 [stoptoken.concepts](https://wg21.link/stoptoken.concepts) Stop token concepts

- 🚧🚧🔴 [<code><i>stoppable-callback-for</i>&lt;CallbackFn, Token, Initializer&gt;</code>](https://wg21.link/stoptoken.concepts): [<code>stop_callback_for_t.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_callback_for_t.hpp)
- 🚧🚧✅ [<code>stoppable_token&lt;Token&gt;</code>](https://wg21.link/stoptoken.concepts): [<code>stoppable_token.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stoppable_token.hpp)
- 🚧🚧✅ [<code>unstoppable_token&lt;Token&gt;</code>](https://wg21.link/stoptoken.concepts): [<code>unstoppable_token.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/unstoppable_token.hpp)
- 🚧🚧🔴 [<code><i>stoppable-source</i>&lt;Source&gt;</code>](https://wg21.link/stoptoken.concepts): [<code>stoppable_source.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stoppable_source.hpp)

## 🚧🚧🔴 [stoptoken](https://wg21.link/stoptoken) Class <code>stop_token</code>: [<code>stop_source.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_source.hpp)
### 🚧🚧🔴 [stoptoken.general](https://wg21.link/stoptoken.general) General
### 🚧🚧🔴 [stoptoken.mem](https://wg21.link/stoptoken.mem) Member functions
## 🚧🚧🔴 [stopsource](https://wg21.link/stopsource) Class <code>stop_source</code>: [<code>stop_source.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_source.hpp)
### 🚧🚧🔴 [stopsource.general](https://wg21.link/stopsource.general) General
### 🚧🚧🔴 [stopsource.cons](https://wg21.link/stopsource.cons) Constructors, copy, and assignment
### 🚧🚧🔴 [stopsource.mem](https://wg21.link/stopsource.mem) Member functions
## 🚧🚧🔴 [stopcallback](https://wg21.link/stopcallback) Class template <code>stop_callback</code>: [<code>stop_source.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_source.hpp)
### 🚧🚧🔴 [stopcallback.general](https://wg21.link/stopcallback.general) General
### 🚧🚧🔴 [stopcallback.cons](https://wg21.link/stopcallback.cons) Constructors and destructor
## 🚧🚧✅ [stoptoken.never](https://wg21.link/stoptoken.never) Class <code>never_stop_token</code>: [<code>never_stop_token.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/never_stop_token.hpp)
## 🚧🚧🔴 [stoptoken.inplace](https://wg21.link/stoptoken.inplace) Class <code>inplace_stop_token</code>: [<code>inplace_stop_source.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/inplace_stop_source.hpp)
### 🚧🚧🔴 [stoptoken.inplace.general](https://wg21.link/stoptoken.inplace.general) General
### 🚧🚧🔴 [stoptoken.inplace.mem](https://wg21.link/stoptoken.inplace.mem) Member functions
## 🚧🚧🔴 [stopsource.inplace](https://wg21.link/stopsource.inplace) Class <code>inplace_stop_source</code>: [<code>inplace_stop_source.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/inplace_stop_source.hpp)
### 🚧🚧🔴 [stopsource.inplace.general](https://wg21.link/stopsource.inplace.general) General
### 🚧🚧🔴 [stopsource.inplace.cons](https://wg21.link/stopsource.inplace.cons) Constructors
### 🚧🚧🔴 [stopsource.inplace.mem](https://wg21.link/stopsource.inplace.mem) Member functions
## 🚧🚧🔴 [stopcallback.inplace](https://wg21.link/stopcallback.inplace) Class template <code>inplace_stop_callback</code>: [<code>inplace_stop_source.hpp</code>](https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/inplace_stop_source.hpp)
### 🚧🚧🔴 [stopcallback.inplace.general](https://wg21.link/stopcallback.inplace.general) General
### 🚧🚧🔴 [stopcallback.inplace.cons](https://wg21.link/stopcallback.inplace.cons) Constructors and destructor
