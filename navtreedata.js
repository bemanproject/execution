/*
 @licstart  The following is the entire license notice for the JavaScript code in this file.

 The MIT License (MIT)

 Copyright (C) 1997-2020 by Dimitri van Heesch

 Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 and associated documentation files (the "Software"), to deal in the Software without restriction,
 including without limitation the rights to use, copy, modify, merge, publish, distribute,
 sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all copies or
 substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

 @licend  The above is the entire license notice for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "beman::execution", "index.html", [
    [ "Asynchronous Operation Support", "index.html", null ],
    [ "Contributing to <span class=\"tt\">beman::execution</span>", "md_docs_2contributing.html", null ],
    [ "Implementation Status", "md_docs_2implementation-status.html", [
      [ "🔴✅🔴 <a href=\"https://wg21.link/exec\">exec</a> Execution control library", "md_docs_2implementation-status.html#autotoc_md2", [
        [ "✅✅✅ <a href=\"https://wg21.link/exec.general\">exec.general</a> General", "md_docs_2implementation-status.html#autotoc_md3", null ],
        [ "✅✅✅ <a href=\"https://wg21.link/exec.queryable\">exec.queryable</a> Query and queryables", "md_docs_2implementation-status.html#autotoc_md4", [
          [ "❎❎❎ <a href=\"https://wg21.link/exec.queryable.general\">exec.queryable.general</a> General", "md_docs_2implementation-status.html#autotoc_md5", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.queryable.concept\">exec.queryable.concept</a> Queryable concept", "md_docs_2implementation-status.html#autotoc_md6", null ]
        ] ],
        [ "❎❎❎ <a href=\"https://wg21.link/exec.async.ops\">exec.async.ops</a> Asynchronous operations", "md_docs_2implementation-status.html#autotoc_md7", null ],
        [ "✅✅🔴 <a href=\"https://wg21.link/execution.syn\">execution.syn</a> Header <code>&lt;execution&gt;</code> synopsis", "md_docs_2implementation-status.html#autotoc_md8", null ],
        [ "✅✅🔴 <a href=\"https://wg21.link/exec.queries\">exec.queries</a> Queries", "md_docs_2implementation-status.html#autotoc_md9", [
          [ "✅✅✅ <a href=\"https://wg21.link/exec.queries.expos\">exec.queries.expos</a> Query utilities", "md_docs_2implementation-status.html#autotoc_md10", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.fwd.env\">exec.fwd.env</a> <code>forwarding_query</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/forwarding_query.hpp\"><code>forwarding_query.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md11", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.allocator\">exec.get.allocator</a> <code>get_allocator</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_allocator.hpp\"><code>get_allocator.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md12", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.get.scheduler.allocator\">exec.get.scheduler.allocator</a> <code>get_scheduler_allocator</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_scheduler_allocator.hpp\"><code>get_scheduler_allocator.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md13", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.stop.token\">exec.get.stop.token</a> <code>get_stop_token</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_stop_token.hpp\"><code>get_stop_token.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md14", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.env\">exec.get.env</a> <code>execution::get_env</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_env.hpp\"><code>get_env.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md15", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.domain\">exec.get.domain</a> <code>execution::get_domain</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_domain.hpp\"><code>get_domain.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md16", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.scheduler\">exec.get.scheduler</a> <code>execution::get_scheduler</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_scheduler.hpp\"><code>get_scheduler.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md17", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.start.scheduler\">exec.get.start.scheduler</a> <code>execution::get_start_scheduler</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_start_scheduler.hpp\"><code>get_start_scheduler.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md18", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.delegation.scheduler\">exec.get.delegation.scheduler</a> <code>execution::get_delegation_scheduler</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_delegation_scheduler.hpp\"><code>get_delegation_scheduler.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md19", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.fwd.progress\">exec.get.fwd.progress</a> <code>execution::get_forward_progress_guarantee</code>", "md_docs_2implementation-status.html#autotoc_md20", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.compl.sched\">exec.get.compl.sched</a> <code>execution::get_completion_scheduler</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_completion_scheduler.hpp\"><code>get_completion_scheduler.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md21", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.compl.domain\">exec.get.compl.domain</a> <code>execution::get_completion_domain</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_completion_domain.hpp\"><code>get_completion_domain.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md22", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.get.await.adapt\">exec.get.await.adapt</a> <code>execution::get_await_completion_adaptor</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_await_completion_adaptor.hpp\"><code>get_await_completion_adaptor.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md23", null ]
        ] ],
        [ "✅✅✅ <a href=\"https://wg21.link/exec.sched\">exec.sched</a> Schedulers", "md_docs_2implementation-status.html#autotoc_md24", null ],
        [ "✅✅✅ <a href=\"https://wg21.link/exec.recv\">exec.recv</a> Receivers", "md_docs_2implementation-status.html#autotoc_md25", [
          [ "✅✅✅ <a href=\"https://wg21.link/exec.recv.concepts\">exec.recv.concepts</a> Receiver concepts", "md_docs_2implementation-status.html#autotoc_md26", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.set.value\">exec.set.value</a> <code>execution::set_value</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/set_value.hpp\"><code>set_value.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md27", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.set.error\">exec.set.error</a> <code>execution::set_error</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/set_error.hpp\"><code>set_error.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md28", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.set.stopped\">exec.set.stopped</a> <code>execution::set_stopped</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/set_stopped.hpp\"><code>set_stopped.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md29", null ]
        ] ],
        [ "✅✅✅ <a href=\"https://wg21.link/exec.opstate\">exec.opstate</a> Operation states", "md_docs_2implementation-status.html#autotoc_md30", [
          [ "✅✅✅ <a href=\"https://wg21.link/exec.opstate.general\">exec.opstate.general</a> General: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/operation_state.hpp\"><code>operation_state.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md31", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.opstate.start\">exec.opstate.start</a> <code>execution::start</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/start.hpp\"><code>start.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md32", null ]
        ] ],
        [ "🔴✅🔴 <a href=\"https://wg21.link/exec.snd\">exec.snd</a> Senders", "md_docs_2implementation-status.html#autotoc_md33", [
          [ "❎❎❎ <a href=\"https://wg21.link/exec.snd.general\">exec.snd.general</a> General", "md_docs_2implementation-status.html#autotoc_md34", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.snd.expos\">exec.snd.expos</a> Exposition-only entities", "md_docs_2implementation-status.html#autotoc_md35", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.snd.concepts\">exec.snd.concepts</a> Sender concepts", "md_docs_2implementation-status.html#autotoc_md36", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.awaitable\">exec.awaitable</a> Awaitable helpers", "md_docs_2implementation-status.html#autotoc_md37", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.domain.indeterminate\">exec.domain.indeterminate</a> <code>execution::indeterminate_domain</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/indeterminate_domain.hpp\"><code>indeterminate_domain.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md38", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.domain.default\">exec.domain.default</a> <code>execution::default_domain</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/default_domain.hpp\"><code>default_domain.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md39", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.snd.transform\">exec.snd.transform</a> <code>execution::transform_sender</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/transform_sender.hpp\"><code>transform_sender.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md40", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.snd.apply\">exec.snd.apply</a> <code>execution::apply_sender</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/apply_sender.hpp\"><code>apply_sender.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md41", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.getcomplsigs\">exec.getcomplsigs</a> <code>execution::get_completion_signatures</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/get_completion_signatures.hpp\"><code>get_completion_signatures.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md42", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.connect\">exec.connect</a> <code>execution::connect</code>", "md_docs_2implementation-status.html#autotoc_md43", null ]
        ] ],
        [ "✅✅✅ <a href=\"https://wg21.link/exec.factories\">exec.factories</a> Sender factories", "md_docs_2implementation-status.html#autotoc_md44", [
          [ "✅✅✅ <a href=\"https://wg21.link/exec.schedule\">exec.schedule</a> <code>execution::schedule</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/schedule.hpp\"><code>schedule.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md45", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.just\">exec.just</a> <code>execution::just</code>, <code>execution::just_error</code>, <code>execution::just_stopped</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/just.hpp\"><code>just.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md46", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.read.env\">exec.read.env</a> <code>execution::read_env</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/read_env.hpp\"><code>read_env.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md47", null ]
        ] ],
        [ "🔴✅🔴 <a href=\"https://wg21.link/exec.adapt\">exec.adapt</a> Sender adaptors", "md_docs_2implementation-status.html#autotoc_md48", [
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.adapt.general\">exec.adapt.general</a> General", "md_docs_2implementation-status.html#autotoc_md49", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.adapt.obj\">exec.adapt.obj</a> Closure objects: <code>execution::sender_adaptor_closure</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sender_adaptor_closure.hpp\"><code>sender_adaptor_closure.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md50", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.write.env\">exec.write.env</a> <code>execution::write_env</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/write_env.hpp\"><code>write_env.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md51", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.unstoppable\">exec.unstoppable</a> <code>execution::unstoppable</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/unstoppable.hpp\"><code>unstoppable.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md52", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.starts.on\">exec.starts.on</a> <code>execution::starts_on</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/starts_on.hpp\"><code>starts_on.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md53", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.continues.on\">exec.continues.on</a> <code>execution::continues_on</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/continues_on.hpp\"><code>continues_on.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md54", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.schedule.from\">exec.schedule.from</a> <code>execution::schedule_from</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/schedule_from.hpp\"><code>schedule_from.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md55", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.on\">exec.on</a> <code>execution::on</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/on.hpp\"><code>on.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md56", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.then\">exec.then</a> <code>execution::then</code>, <code>execution::upon_error</code>, <code>execution::upon_stopped</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/then.hpp\"><code>then.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md57", null ],
          [ "🔴✅✅ <a href=\"https://wg21.link/exec.let\">exec.let</a> <code>execution::let_value</code>, <code>execution::let_error</code>, <code>execution::let_stopped</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/let.hpp\"><code>let.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md58", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.bulk\">exec.bulk</a> <code>execution::bulk</code>, <code>execution::bulk_chunked</code>, and <code>execution::bulk_unchunked</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/bulk.hpp\"><code>bulk.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md59", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.when.all\">exec.when.all</a> <code>execution::when_all</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/when_all.hpp\"><code>when_all.hpp</code></a>, <code>execution::when_all_with_variant</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/when_all_with_variant.hpp\"><code>when_all_with_variant.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md60", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.into.variant\">exec.into.variant</a> <code>execution::into_variant</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/into_variant.hpp\"><code>into_variant.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md61", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.stopped.opt\">exec.stopped.opt</a> <code>execution::stopped_as_optional</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stopped_as_optional.hpp\"><code>stopped_as_optional.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md62", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.stopped.err\">exec.stopped.err</a> <code>execution::stopped_as_error</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stopped_as_error.hpp\"><code>stopped_as_error.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md63", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.associate\">exec.associate</a> <code>execution::associate</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/associate.hpp\"><code>associate.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md64", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.stop.when\">exec.stop.when</a> Exposition-only <code><em>execution::stop_when</em></code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_when.hpp\"><code>stop_when.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md65", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.spawn.future\">exec.spawn.future</a> <code>execution::spawn_future</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/spawn_future.hpp\"><code>spawn_future.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md66", null ]
        ] ],
        [ "✅✅🔴 <a href=\"https://wg21.link/exec.consumers\">exec.consumers</a> Sender consumers", "md_docs_2implementation-status.html#autotoc_md67", [
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.sync.wait\">exec.sync.wait</a> <code>this_thread::sync_wait</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sync_wait.hpp\"><code>sync_wait.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md68", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.sync.wait.var\">exec.sync.wait.var</a> <code>this_thread::sync_wait_with_variant</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/sync_wait_with_variant.hpp\"><code>sync_wait_with_variant.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md69", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.spawn\">exec.spawn</a> <code>execution::spawn</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/spawn.hpp\"><code>spawn.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md70", null ]
        ] ],
        [ "✅✅🔴 <a href=\"https://wg21.link/exec.cmplsig\">exec.cmplsig</a> Completion signatures", "md_docs_2implementation-status.html#autotoc_md71", null ],
        [ "✅✅✅ <a href=\"https://wg21.link/exec.envs\">exec.envs</a> Queryable utilities", "md_docs_2implementation-status.html#autotoc_md72", [
          [ "✅✅✅ <a href=\"https://wg21.link/exec.prop\">exec.prop</a> Class template <code>prop</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/prop.hpp\"><code>prop.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md73", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.env\">exec.env</a> Class template <code>env</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/env.hpp\"><code>env.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md74", null ]
        ] ],
        [ "✅✅✅ <a href=\"https://wg21.link/exec.ctx\">exec.ctx</a> Execution contexts", "md_docs_2implementation-status.html#autotoc_md75", [
          [ "✅✅✅ <a href=\"https://wg21.link/exec.run.loop\">exec.run.loop</a> <code>execution::run_loop</code>", "md_docs_2implementation-status.html#autotoc_md76", [
            [ "✅✅✅ <a href=\"https://wg21.link/exec.run.loop.general\">exec.run.loop.general</a> General: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/run_loop.hpp\"><code>run_loop.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md77", null ],
            [ "✅✅❎ <a href=\"https://wg21.link/exec.run.loop.types\">exec.run.loop.types</a> Associated types", "md_docs_2implementation-status.html#autotoc_md78", null ],
            [ "✅✅❎ <a href=\"https://wg21.link/exec.run.loop.ctor\">exec.run.loop.ctor</a> Constructor and destructor", "md_docs_2implementation-status.html#autotoc_md79", null ],
            [ "✅✅❎ <a href=\"https://wg21.link/exec.run.loop.members\">exec.run.loop.members</a> Member functions", "md_docs_2implementation-status.html#autotoc_md80", null ]
          ] ]
        ] ],
        [ "✅✅🔴 <a href=\"https://wg21.link/exec.coro.util\">exec.coro.util</a> Coroutine utilities", "md_docs_2implementation-status.html#autotoc_md81", [
          [ "✅✅✅ <a href=\"https://wg21.link/exec.as.awaitable\">exec.as.awaitable</a> <code>execution::as_awaitable</code>", "md_docs_2implementation-status.html#autotoc_md82", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.with.awaitable.senders\">exec.with.awaitable.senders</a> <code>execution::with_awaitable_senders</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/with_awaitable_senders.hpp\"><code>with_awaitable_senders.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md83", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.affine\">exec.affine</a> <code>execution::affine</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/affine.hpp\"><code>affine.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md84", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.inline.scheduler\">exec.inline.scheduler</a> <code>execution::inline_scheduler</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/inline_scheduler.hpp\"><code>inline_scheduler.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md85", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.task.scheduler\">exec.task.scheduler</a> <code>execution::task_scheduler</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/task_scheduler.hpp\"><code>task_scheduler.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md86", null ],
          [ "✅✅🔴 <a href=\"https://wg21.link/exec.task\">exec.task</a> <code>execution::task</code>", "md_docs_2implementation-status.html#autotoc_md87", [
            [ "✅✅🔴 <a href=\"https://wg21.link/task.overview\">task.overview</a> <code>task</code> overview", "md_docs_2implementation-status.html#autotoc_md88", null ],
            [ "✅✅🔴 <a href=\"https://wg21.link/task.class\">task.class</a> Class template <code>task</code>", "md_docs_2implementation-status.html#autotoc_md89", null ],
            [ "✅✅🔴 <a href=\"https://wg21.link/task.members\">task.members</a> <code>task</code> members", "md_docs_2implementation-status.html#autotoc_md90", null ],
            [ "✅✅🔴 <a href=\"https://wg21.link/task.state\">task.state</a> Class template <code>task::state</code>", "md_docs_2implementation-status.html#autotoc_md91", null ],
            [ "✅✅🔴 <a href=\"https://wg21.link/task.promise\">task.promise</a> Class template <code>task::promise_type</code>", "md_docs_2implementation-status.html#autotoc_md92", null ]
          ] ]
        ] ],
        [ "✅✅✅ <a href=\"https://wg21.link/exec.scope\">exec.scope</a> Execution scope utilities", "md_docs_2implementation-status.html#autotoc_md93", [
          [ "✅✅✅ <a href=\"https://wg21.link/exec.scope.concepts\">exec.scope.concepts</a> Execution scope concepts", "md_docs_2implementation-status.html#autotoc_md94", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.counting.scopes\">exec.counting.scopes</a> Counting scopes", "md_docs_2implementation-status.html#autotoc_md95", [
            [ "✅✅✅ <a href=\"https://wg21.link/exec.counting.scopes.general\">exec.counting.scopes.general</a> General", "md_docs_2implementation-status.html#autotoc_md96", null ],
            [ "✅✅✅ <a href=\"https://wg21.link/exec.scope.simple.counting\">exec.scope.simple.counting</a> Simple Counting Scope", "md_docs_2implementation-status.html#autotoc_md97", [
              [ "✅✅✅ <a href=\"https://wg21.link/exec.scope.simple.counting.general\">exec.scope.simple.counting.general</a> <code>simple_counting_scope</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/simple_counting_scope.hpp\"><code>simple_counting_scope.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md98", null ],
              [ "✅✅✅ <a href=\"https://wg21.link/exec.simple.counting.ctor\">exec.simple.counting.ctor</a> Constructor and Destructor", "md_docs_2implementation-status.html#autotoc_md99", null ],
              [ "✅✅✅ <a href=\"https://wg21.link/exec.simple.counting.mem\">exec.simple.counting.mem</a> Members", "md_docs_2implementation-status.html#autotoc_md100", null ],
              [ "✅✅❎ <a href=\"https://wg21.link/exec.simple.counting.token\">exec.simple.counting.token</a> Token", "md_docs_2implementation-status.html#autotoc_md101", null ]
            ] ],
            [ "✅✅✅ <a href=\"https://wg21.link/exec.scope.counting\">exec.scope.counting</a> Counting Scope: <code>execution::counting_scope</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/counting_scope.hpp\"><code>counting_scope.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md102", null ]
          ] ]
        ] ],
        [ "✅✅🔴 <a href=\"https://wg21.link/exec.par.scheduler\">exec.par.scheduler</a> Parallel scheduler: <code>execution::parallel_scheduler</code>, <code>execution::get_parallel_scheduler</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/parallel_scheduler.hpp\"><code>parallel_scheduler.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md103", null ],
        [ "✅✅✅ <a href=\"https://wg21.link/exec.parschedrepl\">exec.parschedrepl</a> Namespace <code>parallel_scheduler_replacement</code>", "md_docs_2implementation-status.html#autotoc_md104", [
          [ "❎❎❎ <a href=\"https://wg21.link/exec.parschedrepl.general\">exec.parschedrepl.general</a> General", "md_docs_2implementation-status.html#autotoc_md105", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.parschedrepl.recvproxy\">exec.parschedrepl.recvproxy</a> Receiver proxies: <code>receiver_proxy</code>, <code>bulk_item_receiver_proxy</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/parallel_scheduler_replacement.hpp\"><code>parallel_scheduler_replacement.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md106", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.parschedrepl.query\">exec.parschedrepl.query</a> <code>query_parallel_scheduler_backend</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/parallel_scheduler_replacement.hpp\"><code>parallel_scheduler_replacement.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md107", null ],
          [ "✅✅✅ <a href=\"https://wg21.link/exec.parschedrepl.psb\">exec.parschedrepl.psb</a> Class <code>parallel_scheduler_backend</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/parallel_scheduler_replacement.hpp\"><code>parallel_scheduler_replacement.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md108", null ]
        ] ]
      ] ],
      [ "🚧🚧🔴 <a href=\"https://wg21.link/thread.stoptoken\">thread.stoptoken</a> Stop tokens", "md_docs_2implementation-status.html#autotoc_md109", [
        [ "❎❎❎ <a href=\"https://wg21.link/thread.stoptoken.intro\">thread.stoptoken.intro</a> Introduction", "md_docs_2implementation-status.html#autotoc_md110", null ],
        [ "🚧🚧🔴 <a href=\"https://wg21.link/thread.stoptoken.syn\">thread.stoptoken.syn</a> Header <code>&lt;stop_token&gt;</code> synopsis", "md_docs_2implementation-status.html#autotoc_md111", null ],
        [ "🚧🚧🔴 <a href=\"https://wg21.link/stoptoken.concepts\">stoptoken.concepts</a> Stop token concepts", "md_docs_2implementation-status.html#autotoc_md112", null ],
        [ "🚧🚧🔴 <a href=\"https://wg21.link/stoptoken\">stoptoken</a> Class <code>stop_token</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_source.hpp\"><code>stop_source.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md113", [
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stoptoken.general\">stoptoken.general</a> General", "md_docs_2implementation-status.html#autotoc_md114", null ],
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stoptoken.mem\">stoptoken.mem</a> Member functions", "md_docs_2implementation-status.html#autotoc_md115", null ]
        ] ],
        [ "🚧🚧🔴 <a href=\"https://wg21.link/stopsource\">stopsource</a> Class <code>stop_source</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_source.hpp\"><code>stop_source.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md116", [
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stopsource.general\">stopsource.general</a> General", "md_docs_2implementation-status.html#autotoc_md117", null ],
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stopsource.cons\">stopsource.cons</a> Constructors, copy, and assignment", "md_docs_2implementation-status.html#autotoc_md118", null ],
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stopsource.mem\">stopsource.mem</a> Member functions", "md_docs_2implementation-status.html#autotoc_md119", null ]
        ] ],
        [ "🚧🚧🔴 <a href=\"https://wg21.link/stopcallback\">stopcallback</a> Class template <code>stop_callback</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/stop_source.hpp\"><code>stop_source.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md120", [
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stopcallback.general\">stopcallback.general</a> General", "md_docs_2implementation-status.html#autotoc_md121", null ],
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stopcallback.cons\">stopcallback.cons</a> Constructors and destructor", "md_docs_2implementation-status.html#autotoc_md122", null ]
        ] ],
        [ "🚧🚧✅ <a href=\"https://wg21.link/stoptoken.never\">stoptoken.never</a> Class <code>never_stop_token</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/never_stop_token.hpp\"><code>never_stop_token.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md123", null ],
        [ "🚧🚧🔴 <a href=\"https://wg21.link/stoptoken.inplace\">stoptoken.inplace</a> Class <code>inplace_stop_token</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/inplace_stop_source.hpp\"><code>inplace_stop_source.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md124", [
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stoptoken.inplace.general\">stoptoken.inplace.general</a> General", "md_docs_2implementation-status.html#autotoc_md125", null ],
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stoptoken.inplace.mem\">stoptoken.inplace.mem</a> Member functions", "md_docs_2implementation-status.html#autotoc_md126", null ]
        ] ],
        [ "🚧🚧🔴 <a href=\"https://wg21.link/stopsource.inplace\">stopsource.inplace</a> Class <code>inplace_stop_source</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/inplace_stop_source.hpp\"><code>inplace_stop_source.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md127", [
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stopsource.inplace.general\">stopsource.inplace.general</a> General", "md_docs_2implementation-status.html#autotoc_md128", null ],
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stopsource.inplace.cons\">stopsource.inplace.cons</a> Constructors", "md_docs_2implementation-status.html#autotoc_md129", null ],
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stopsource.inplace.mem\">stopsource.inplace.mem</a> Member functions", "md_docs_2implementation-status.html#autotoc_md130", null ]
        ] ],
        [ "🚧🚧🔴 <a href=\"https://wg21.link/stopcallback.inplace\">stopcallback.inplace</a> Class template <code>inplace_stop_callback</code>: <a href=\"https://github.com/bemanproject/execution/blob/main/include/beman/execution/detail/inplace_stop_source.hpp\"><code>inplace_stop_source.hpp</code></a>", "md_docs_2implementation-status.html#autotoc_md131", [
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stopcallback.inplace.general\">stopcallback.inplace.general</a> General", "md_docs_2implementation-status.html#autotoc_md132", null ],
          [ "🚧🚧🔴 <a href=\"https://wg21.link/stopcallback.inplace.cons\">stopcallback.inplace.cons</a> Constructors and destructor", "md_docs_2implementation-status.html#autotoc_md133", null ]
        ] ]
      ] ]
    ] ],
    [ "Introduction by Example", "md_docs_2intro__examples.html", null ],
    [ "Supporting Modules", "md_docs_2modules.html", [
      [ "History of Adding Module Support", "md_docs_2modules.html#autotoc_md136", [
        [ "Use <span class=\"tt\">export using</span>", "md_docs_2modules.html#autotoc_md137", null ],
        [ "Generate Module Friendly Code: <span class=\"tt\">mk-module.py</span>", "md_docs_2modules.html#autotoc_md138", null ],
        [ "Retry <span class=\"tt\">export using</span>", "md_docs_2modules.html#autotoc_md139", null ],
        [ "<span class=\"tt\">import std;</span>", "md_docs_2modules.html#autotoc_md140", null ]
      ] ],
      [ "Changes Needed to Support Modules", "md_docs_2modules.html#autotoc_md141", null ],
      [ "Scanning and Building", "md_docs_2modules.html#autotoc_md142", null ],
      [ "Modules vs. Testing", "md_docs_2modules.html#autotoc_md143", null ],
      [ "Conclusion", "md_docs_2modules.html#autotoc_md144", null ]
    ] ],
    [ "std::execution Overview", "md_docs_2overview.html", [
      [ "Terms", "md_docs_2overview.html#autotoc_md146", null ],
      [ "Concepts", "md_docs_2overview.html#autotoc_md147", null ],
      [ "Queries", "md_docs_2overview.html#autotoc_md148", null ],
      [ "Customization Point Objects", "md_docs_2overview.html#autotoc_md149", null ],
      [ "Senders", "md_docs_2overview.html#autotoc_md150", [
        [ "Sender Factories", "md_docs_2overview.html#autotoc_md151", null ],
        [ "Sender Adaptors", "md_docs_2overview.html#autotoc_md152", null ],
        [ "Sender Consumers", "md_docs_2overview.html#autotoc_md153", null ]
      ] ],
      [ "Schedulers", "md_docs_2overview.html#autotoc_md154", null ],
      [ "Scopes", "md_docs_2overview.html#autotoc_md155", null ],
      [ "Helpers", "md_docs_2overview.html#autotoc_md156", null ],
      [ "Stop Token", "md_docs_2overview.html#autotoc_md157", null ],
      [ "Exposition Only", "md_docs_2overview.html#autotoc_md158", null ]
    ] ],
    [ "Questions", "md_docs_2questions.html", null ],
    [ "Resources Related to <span class=\"tt\">beman::execution</span>", "md_docs_2resources.html", null ],
    [ "Spec Deviations", "md_docs_2todo-spec-deviations.html", [
      [ "<span class=\"tt\">make-sender</span> is missing its fourth Mandates clause", "md_docs_2todo-spec-deviations.html#autotoc_md162", null ],
      [ "<span class=\"tt\">sched_env</span>'s <span class=\"tt\">get_domain</span> query has an extra fallback not in the spec", "md_docs_2todo-spec-deviations.html#autotoc_md163", null ],
      [ "<span class=\"tt\">default-implsget-state</span> isn't unconditionally <span class=\"tt\">noexcept</span>", "md_docs_2todo-spec-deviations.html#autotoc_md164", null ],
      [ "<span class=\"tt\">default-implsconnect</span> creates a cyclic dependency", "md_docs_2todo-spec-deviations.html#autotoc_md165", null ],
      [ "<span class=\"tt\">not_a_sender</span> doesn't properly check for not being a dependent sender", "md_docs_2todo-spec-deviations.html#autotoc_md166", null ],
      [ "<span class=\"tt\">not_a_scheduler</span> is a <span class=\"tt\">scheduler</span>", "md_docs_2todo-spec-deviations.html#autotoc_md167", null ],
      [ "<span class=\"tt\">stopped_as_optional::check_types</span> isn't quite right", "md_docs_2todo-spec-deviations.html#autotoc_md168", null ],
      [ "<span class=\"tt\">dependent_sender</span> logic in the spec seems wrong", "md_docs_2todo-spec-deviations.html#autotoc_md169", null ],
      [ "<span class=\"tt\">stopped_as_optional</span> and <span class=\"tt\">stopped_as_error</span> are dependent with a non-dependent child", "md_docs_2todo-spec-deviations.html#autotoc_md170", null ],
      [ "<span class=\"tt\">inline_attrs</span> prefers <span class=\"tt\">get_start_scheduler</span> over <span class=\"tt\">get_scheduler</span>", "md_docs_2todo-spec-deviations.html#autotoc_md171", null ]
    ] ],
    [ "Namespaces", "namespaces.html", [
      [ "Namespace List", "namespaces.html", "namespaces_dup" ],
      [ "Namespace Members", "namespacemembers.html", [
        [ "All", "namespacemembers.html", null ],
        [ "Functions", "namespacemembers_func.html", null ],
        [ "Variables", "namespacemembers_vars.html", null ],
        [ "Typedefs", "namespacemembers_type.html", null ]
      ] ]
    ] ],
    [ "Concepts", "concepts.html", "concepts" ],
    [ "Classes", "annotated.html", [
      [ "Class List", "annotated.html", "annotated_dup" ],
      [ "Class Index", "classes.html", null ],
      [ "Class Hierarchy", "hierarchy.html", "hierarchy" ]
    ] ],
    [ "Files", "files.html", [
      [ "File List", "files.html", "files_dup" ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
"affine_8hpp_source.html",
"md_docs_2implementation-status.html#autotoc_md121",
"set__stopped_8hpp_source.html"
];

var SYNCONMSG = 'click to disable panel synchronization';
var SYNCOFFMSG = 'click to enable panel synchronization';
var LISTOFALLMEMBERS = 'List of all members';