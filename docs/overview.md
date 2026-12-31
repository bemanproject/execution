# std::execution Overview
<!-- SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception -->

This page provides an overview of the components in `std::execution`. The documentation on this page doesn't represent all details of the specification. However, it should capture enough details to be a suitable resource to determine how the various components are used.

For each of the components a summary view is provided. To get more details expand the respective section.
## Terms
This section defines a few terms used throughout the description on this page. The terms aren't taken from the specification and are, thus, somewhat informal.

<details>
<summary>completion signal</summary>
<a id="completion-signals"></a>
When an asynchronous operation completes it <i>signals</i> its completion by calling a completion function on a <code><a href="#receiver">receiver</a></code>:

- <code><a href="#set_value">std::execution::set_value</a>(<i>receiver</i>, <i>args</i>...)</code> is called when an operation completes successfully. A call to this completion function is referred to as <i>value completion signal</i>.
- <code><a href="#set_error">std::execution::set_error</a>(<i>receiver</i>, <i>error</i>)</code> is called when an operation fails to deliver its success results. A call to this completion function is referred to as <i>error completion signal</i>.
- <code><a href="#set_stopped">std::execution::set_stopped</a>(<i>receiver</i>)</code> is called when an operation was cancelled. A call to this completion function is referred to as <i>cancellation completion signal</i>.
- Collectively the value, error, and cancellation completion signals are referred to as <i>completion signal</i>. Note that any <code><a href="#start">start</a></code>ed asynchronous operation triggers exactly one completion signal.
</details>

<details>
<summary>environment</summary>
<a id="environment"></a>

The term <i>environment</i> refers to the bag of properties associated with an <code><i>object</i></code> by the call <code><a href="#get_env">std::execution::get_env</a>(<i>object</i>)</code>. By default the environment for objects is empty (<code><a href="#env">std::execution::env&lt;&gt;</a></code>). In particular, environments associated with <code><a href="#receiver">receiver</a></code>s are used to provide access to properties like the <a href="#get_stop_token">stop token</a>, <a href="#get_scheduler">scheduler</a>, or <a href="#get_allocator">allocator</a> associated with the <code><a href="#receiver">receiver</a></code>. The various properties associated with an object are accessed via <a href="#queries">queries</a>.
</details>

## Concepts
This section lists the concepts from `std::execution`.

<details>
<summary><code>inlinable_receiver&lt;<i>Rcvr</i>, <i>Child</i>&gt;</code></summary>
<a id="inlinable_receiver"></a>
The concept <code>inlinable_receiver&lt;<i>Rcvr</i>, <i>Child</i>&gt;</code> detects if a
receiver of type <code><i>Rcvr</i></code> can be obtained from a <code><i>Child</i></code>
pointer using <code><i>Rcvr</i>::make_receiver_for(<i>child</i>)</code>. It is unspecified if any of the standard library receivers is an <code>inlinable_receiver</code>.
</details>

<details>
<summary><code>operation_state&lt;<i>State</i>&gt;</code></summary>
<a id="operation_state"></a>

Operation states represent asynchronous operations ready to be <code><a href="#start">start</a></code>ed or executing. Operation state objects are normally neither movable nor copyable. Once <code><a href="#start">start</a></code>ed the object needs to be kept alive until a <a href="#completion-signals">completion signal</a> is received. Users don't interact with operation states explicitly except when implementing new sender algorithms.

Required members for <code><i>State</i></code>:

- The type `operation_state_concept` is an alias for `operation_state_tag` or a type derived thereof.
- <code><i>state</i>.<a href="#start">start</a>() & noexcept</code>

<blockquote>
<details>
<summary>Example</summary>

This example shows a simple operation state object which immediately completes successfully without any values (as <code><a href="#just">just</a>()</code> would do). Normally <code><a href="#start">start</a>()</code> initiates an asynchronous operation completing at some point later.

```c++
template <std::execution::receiver Receiver>
struct example_state
{
    using operation_state_concept = std::execution::operation_state_tag;
    std::remove_cvref_t<Receiver> receiver;

    auto start() & noexcept {
        std::execution::set_value(std::move(this->receiver));
    }
};

static_assert(std::execution::operation_state<example_state<SomeReceiver>>);
```
</details>
</blockquote>
</details>

<details>
<summary><code>receiver&lt;<i>Receiver</i>&gt;</code></summary>
<a id="receiver"></a>

Receivers are used to receive <a href="#completion-signals">completion signals</a>:
when an asynchronous operation completes the corresponding <a href="#completion-signals">completion signal</a>
is called with the appropriate arguments. In addition receivers provide access to the
<a href="#environment">environment</a> for the operation via the <a href="#get_env"><code>get_env</code></a> method.
Users don't interact with receivers explicitly except when implementing new sender algorithms.

Required members for <code><i>Receiver</i></code>:

- The type `receiver_concept` is an alias for `receiver_tag` or a type derived thereof.
- Rvalues of type <code><i>Receiver</i></code> are movable.
- Lvalues of type <code><i>Receiver</i></code> are copyable (if a <code><i>Receiver</i></code> is only passed via an rvalue, the type doesn't need to be copyable).
- <code><a href="#get_env">std::execution::get_env</a>(<i>receiver</i>)</code> returns an object. By default this operation returns <code><a href="#env">std::execution::env&lt;&gt;</a></code>.

Typical members for <code><i>Receiver</i></code>:

- <code><a href="#get_env">get_env</a>() const noexcept</code>
- <code><a href="#set_value">set_value</a>(args...) &amp;&amp; noexcept -&gt; void</code>
- <code><a href="#set_error">set_error</a>(error) &amp;&amp; noexcept -&gt; void</code>
- <code><a href="#set_stopped">set_stopped</a>() &amp;&amp; noexcept -&gt; void</code>

<blockquote>
<details>
<summary>Example</summary>

The example receiver prints the name of each of the received <a href="#completion-signals">completion signals</a> before forwarding it to a receiver. It forwards the request for an environment (<code><a href="#get_env">get_env</a></code>) to the nested receiver. This example is resembling a receiver as it would be used by a sender injecting logging of received signals.

```c++
template <std::execution::receiver NestedReceiver>
struct example_receiver
{
    using receiver_concept = std::execution::receiver_tag;
    std::remove_cvref_t<NestedReceiver> nested;

    auto get_env() const noexcept {
        return std::execution::get_env(this->nested);
    }
    template <typename... A>
    auto set_value(A&&... a) && noexcept -> void {
        std::cout << "set_value\n";
        std::execution::set_value(std::move(this->nested), std::forward<A>(a)...);
    }
    template <typename E>
    auto set_error(E&& e) && noexcept -> void {
        std::cout << "set_error\n";
        std::execution::set_error(std::move(this->nested), std::forward<E>(e));
    }
    auto set_stopped() && noexcept -> void {
        std::cout << "set_stopped\n";
        std::execution::set_stopped(std::move(this->nested));
    }
};

static_assert(std::execution::receiver<example_receiver<SomeReceiver>>);
```
</details>
</blockquote>
</details>

<details>
<summary><code>receiver_of&lt;<i>Receiver, Completions</i>&gt;</code></summary>
<a id="receiver_of"></a>

The concept <code>receiver_of&lt;<i>Receiver, Completions</i>&gt;</code> tests whether <code><a href="#receiver">std::execution::receiver</a>&lt;<i>Receiver</i>&gt;</code> is true and if an object of type <code><i>Receiver</i></code> can be invoked with each of the <a href="#completion-signals">completion signals</a> in <code><i>Completions</i></code>.

<blockquote>
<details>
<summary>Example</summary>

The example defines a simple <code><a href="#receiver">receiver</a></code> and tests whether it models `receiver_of` with different <a href="#completion-signals">completion signals</a> in <code><i>Completions</i></code>
(note that not all cases are true).

```c++
struct example_receiver
{
    using receiver_concept = std::execution::receiver_tag;

    auto set_value(int) && noexcept -> void {}
    auto set_stopped() && noexcept -> void {}
};


// matching the exact signals models receiver_of:
static_assert(std::execution::receiver_of<example_receiver,
    std::execution::completion_signatures<
        std::execution::set_value_t(int),
        std::execution::set_stopped_t()
    >>);
// providing a superset of signals models receiver_of:
static_assert(std::execution::receiver_of<example_receiver,
    std::execution::completion_signatures<
        std::execution::set_value_t(int)
    >>);
// providing only a subset of signals doesn't model receiver_of:
static_assert(not std::execution::receiver_of<example_receiver,
    std::execution::completion_signatures<
        std::execution::set_value_t(),
        std::execution::set_value_t(int)
    >>);

```
</details>
</blockquote>
</details>

<details>
<summary><code>scheduler&lt;<i>Scheduler</i>&gt;</code></summary>
<a id="scheduler"></a>

Schedulers are used to specify the execution context where the asynchronous work is to be executed. A scheduler is a lightweight handle providing a <code><a href="#schedule">schedule</a></code> operation yielding a <code><a href="#sender">sender</a></code> with a value <a href="#completion-signals">completion signal</a> without parameters. The completion is on the respective execution context.

Requirements for <code><i>Scheduler</i></code>:
- The type <code><i>Scheduler</i>::scheduler_concept</code> is an alias for `scheduler_tag` or a type derived thereof.
- <code><a href="#schedule">schedule</a>(<i>scheduler</i>) -&gt; <a href="#sender">sender</a></code>
- The <a href="#get_completion_scheduler">value completion scheduler</a> of the <code><a href="#sender">sender</a></code>'s <a href="#environment">environment</a> is the <code><i>scheduler</i></code>:

    <code><i>scheduler</i> == std::execution::get_completion_scheduler&lt;std::execution::set_value_t&gt;(
       std::execution::get_env(std::execution::schedule(<i>scheduler</i>))
    )</code>

- <code>std::equality_comparable&lt;<i>Scheduler</i>&gt;</code>
- <code>std::copy_constructible&lt;<i>Scheduler</i>&gt;</code>
- <code>std::execution::get_forward_progress_guarantee(<i>scheduler</i>) -&gt; std::execution::forward_progress_guarantee</code>
</details>

<details>
<summary><code>scope_association&lt;<i>Assoc</i>&gt;</code></summary>
<a id="scope_association"></a>

The concept <code>scope_association&lt;<i>Assoc</i>&gt;</code> determines if
<code><i>Assoc</i></code> supports the operations necessary to be used as a
scope association. The syntactic requirements on <code><i>Assoc</i></code>
(checked by the concept) are:

- The type <code><i>Assoc</i></code> has to be default initializable.
- The type <code><i>Assoc</i></code> has to be <code>nothrow</code> move constructible.
- The type <code><i>Assoc</i></code> has to be <code>nothrow</code> move assignable.
- The type <code><i>Assoc</i></code> has to be movable.
- Objects of the type <code><i>Assoc</i></code> have <code>nothrow</code> conversion to <code>bool</code>.
- <code>const</code> objects of the type <code><i>Assoc</i></code> have a member <code>try_associate()</code> returning an object of type <code><i>Assoc</i></code>.

In addition to the syntactic requirements, a scope association has some
semantic requirements which won't be checked by the concept. In the below let
<code><i>a</i></code> be a non-<code>const</code> object of type <code><i>Assoc</i></code> and let <code><i>ca</i></code> be a `const` object of type <code><i>Assoc</i></code>:

- An object of type <code><i>Assoc</i></code> is <i>engaged</i> if it owns an association with a scope.
- <code>static_cast&lt;bool&gt;(<i>ca</i>)</code> is <code>true</code> if and only if <code><i>ca</i></code> is engaged.
- A default constructed object is not engaged, i.e., <code>static_cast&lt;bool&gt;(<i>Assoc</i>()) == false</code>.
- No two objects of type <code><i>Assoc</i></code> own the same association.
- Destroying an engaged object releases the association.
- Move construction transfers the association to the newly constructed object, i.e., the original object is disengaged after the move construction.
- Move assignment to an object <code><i>a</i></code> releases the association of <code><i>a</i></code> and transfers the association from the source to <code><i>a</i></code>, i.e., the original object is disengaged after the move assignment.
- If <code><i>ca</i></code> is engaged, <code><i>ca</i>.try_associate()</code> can return an object owning a new association with the same scope <code><i>ca</i></code> is associated with. Whether a new association can be created depends on the scope's state.
- If <code><i>ca</i></code> is not engaged, <code><i>ca</i>.try_associate()</code> returns a non-engaged object.

</details>

<details>
<summary><code>scope_token&lt;<i>Token</i>&gt;</code></summary>
<a id="scope_token"></a>

The concept <code>scope_token&lt;<i>Token</i>&gt;</code> tests if <code><i>Token</i></code> is
a _scope token_. Each scope token is associated with an _associated scope_ and it can be used
to create associations between senders and the associated scope. Let <code><i>ct</i></code> be
a <code>const</code> object of type <code><i>Token</i></code>:

- The type <code><i>Token</i></code> has to be <code>copyable</code>.
- Using <code><i>ct</i>.try_associate()</code> creates a <a href="#scope_association">scope association</a>.
- Using <code><i>ct</i>.wrap(<i>sndr</i>)</code> creates a new sender.

The following semantic requirements for a scope token are not checked by the concept:

- No exceptions are thrown from copy or move construction or copy or move assignment.
- If the result of <code><i>ct</i>.try_associate()</code> is engaged, it is a new association with the scope associated with <code><i>ct</i></code>. Whether the operation returns an engaged object depends on the state of the scope associated with <code><i>ct</i></code>.
- If <code><i>sndr</i></code> is a <a href="#sender"><code>sender</code></a>, then the result of <code><i>ct</i>.wrap(<i>sndr</i>)</code> is a <a href="#sender"><code>sender</code></a> with the same completion signatures as <code><i>sndr</i></code> for all environments <code><i>E</i></code> for which <code><a href="#sender_in">sender_in</a>&lt;decltype((<i>sndr</i>)), <i>E</i>&gt;</code> is <code>true</code>.

</details>

<details>
<summary><code>sender&lt;<i>Sender</i>&gt;</code></summary>
<a id="sender"></a>

Senders represent asynchronous work. They may get composed from multiple senders to model a workflow. Senders can't be run directly. Instead, they are passed to a <a href="#sender-consumers">sender consumer</a> which <code><a href="#connect">connect</a></code>s the sender to a <code><a href="#receiver">receiver</a></code> to produce an <code><a href="#operation_state">operation_state</a></code> which may get started. When using senders to represent work the inner workings shouldn't matter. They do become relevant when creating sender algorithms.

Requirements for <code><i>Sender</i></code>:
- The type <code><i>Sender</i>::sender_concept</code> is an alias for <code>sender_tag</code> or a type derived thereof or <code><i>Sender</i></code> is a suitable <i>awaitable</i>.
- <code><a href="#get_env">std::execution::get_env</a>(<i>sender</i>)</code> is valid. By default this operation returns <code><a href="#env">std::execution::env&lt;&gt;</a></code>.
- Rvalues of type <code><i>Sender</i></code> can be moved.
- Lvalues of type <code><i>Sender</i></code> can be copied.

Typical members for <code><i>Sender</i></code>:
- <code><a href="#get_env">get_env</a>() const noexcept</code>
- <code>static consteval <a href="#get_completion_signatures">get_completion_signatures&lt;Sender, Env...&gt;</a>() noexcept -&gt; <a href="#completion_signatures">std::execution::completion_signatures</a>&lt;...&gt;</code>
- <code><a href="#connect">connect</a>(<a href="#receiver">receiver</a>) -&gt; <a href="#operation_state">operation_state</a></code>

<blockquote>
<details>
<summary>Example</summary>
The example shows a sender implementing an operation similar to <code><a href="#just">just</a>(<i>value</i>)</code>.

```c++
struct example_sender
{
    template <std::execution::receiver Receiver>
    struct state
    {
        using operation_state_concept = std::execution::operation_state_tag;
        std::remove_cvref_t<Receiver> receiver;
        int                           value;
        auto start() & noexcept {
            std::execution::set_value(
                std::move(this->receiver),
                this->value
            );
        }
    };
    using sender_concept = std::execution::sender_tag;
    template <typename...>
    static consteval auto get_completion_signatures() {
        return std::execution::completion_signatures<std::execution::set_value_t(int)>();
    }

    int value{};
    template <std::execution::receiver Receiver>
    auto connect(Receiver&& receiver) const -> state<Receiver> {
        return { std::forward<Receiver>(receiver), this->value };
    }
};

static_assert(std::execution::sender<example_sender>);
```
</details>
</blockquote>
</details>

<details>
<summary><code>sender_in&lt;<i>Sender, Env</i> = std::execution::env&lt;&gt;&gt;</code></summary>
<a id="sender_in"></a>

The concept <code>sender_in&lt;<i>Sender, Env</i>&gt;</code> tests whether <code><i>Sender</i></code> is a <code><a href="#sender">sender</a></code>, <code><i>Env</i></code> is a destructible type, and <code><a href="#get_completion_signatures">std::execution::get_completion_signatures&lt;<i>Sender</i>, <i>Env</i>&gt;</a>()</code> yields a specialization of <code><a href="#completion_signatures">std::execution::completion_signatures</a></code>.
</details>

<details>
<summary><code><i>sender_to</i>&lt;<i>Sender, Receiver</i>&gt;</code></summary>
<a id="sender_to"></a>

The concept <code><i>sender_to</i>&lt;<i>Sender, Receiver</i>&gt;</code> tests if <code><a href="#sender_in">std::execution::sender_in</a>&lt;<i>Sender</i>, <a href="#env_of_t">std::execution::env_of_t</a>&lt;<i>Receiver</i>&gt;&gt;</code> is true, and if <code><i>Receiver</i></code> can receive all <a href="#completion-signals">completion signals</a> which can be sent by <code><i>Sender</i></code>, and if <code><i>Sender</i></code> can be <code><a href="#connect">connect</a></code>ed to <code><i>Receiver</i></code>.

To determine if <code><i>Receiver</i></code> can receive all <a href="#completion-signals">completion signals</a> from <code><i>Sender</i></code> it checks that for each <code><i>Signature</i></code> in <code><a href="#get_completion_signatures">std::execution::get_completion_signatures</a>&lt;<i>Sender</i>, <a href="#env_of_t">std::execution::env_of_t</a>&lt;<i>Receiver</i>&gt;&gt;()</code> the test <code><a href="#receiver_of">std::execution::receiver_of</a>&lt;<i>Receiver</i>, <a href="#completion_signatures">completion_signatures</a>&lt;<i>Signature</i>&gt;&gt;</code> yields true. To determine if <code><i>Sender</i></code> can be <code><a href="#connect">connect</a></code>ed to <code><i>Receiver</i></code> the concept checks if <code><a href="#connect">connect</a>(std::declval&lt;<i>Sender</i>&gt;(), std::declval&lt;<i>Receiver</i>&gt;())</code> is a valid expression.
</details>

<details>
<summary><code>stoppable_token&lt;<i>Token</i>&gt;</code></summary>
<a id="stoppable_token"></a>
A <code>stoppable_token&lt;<i>Token</i>&gt;</code>, e.g., obtained via <code><a href="#get_stop_token">std::get_stop_token</a>(<i>env</i>)</code> is used to support cancellation of asynchronous operations. Using <code><i>token</i>.stop_requested()</code> an active operation can poll whether it was requested to cancel. An inactive operation waiting for a notification can use an object of a specialization of the template <code><i>Token</i>::callback_type</code> to get notified when cancellation is requested.

Required members for <code><i>Token</i></code>:

- <code><i>Token</i>::callback_type&lt;<i>Callback</i>&gt;</code> can be specialized with a <code>std::invocable&lt;<i>Callback</i>&gt;</code> type.
- <code><i>token</i>.stop_requested() const noexcept -&gt; bool</code>
- <code><i>token</i>.stop_possible() const noexcept -&gt; bool</code>
- <code>std::copyable&lt;<i>Token</i>&gt;</code>
- <code>std::equality_comparable&lt;<i>Token</i>&gt;</code>
<blockquote>
<details>
<summary>Example: concept use</summary>

```c++
static_assert(std::stoppable_token<std::never_stop_token>);
static_assert(std::stoppable_token<std::stop_token>);
static_assert(std::stoppable_token<std::inplace_stop_token>);
```
</details>

<details>
<summary>Example: polling</summary>
This example shows a sketch of using a <code>stoppable_token&lt;<i>Token</i>&gt;</code> to cancel an active operation. The computation in this example is represented as <code>sleep_for</code>.

```c++
void compute(std::stoppable_token auto token)
{
    using namespace std::chrono::literals;
    while (not token.stop_requested()) {
         std::this_thread::sleep_for(1s);
    }
}
```
</details>

<details>
<summary>Example: inactive</summary>

This example shows how an <code><a href="#operation_state">operation_state</a></code> can use the <code>callback_type</code> together with a <code><i>token</i></code> to get notified when cancellation is requested. The functions `work_start(s)` and `work_stop(s)` are meant to cause some work to get started/stopped. Once `work_start(s)` was invoked, `s.complete(stopped)` has to be invoked with an indication on whether the work got stopped (otherwise it is assumed to have been completed). Note that `work_stop(s)` may be called before `work_start(s)` is called (because stop may have been requested before the work got started).

```c++
template <std::execution::receiver Receiver>
struct example_state
{
    struct on_stop
    {
        example_state* state;
        auto operator()() noexcept {
            std::exchange(this->state, nullptr)->stop();
        }
        ~on_stop() { if (state) --this->state->outstanding; }
    };
    using operation_state_concept = std::execution::operation_state_tag;
    using env = std::execution::env_of_t<Receiver>;
    using token = std::stop_token_of_t<env>;
    using callback = std::stop_callback_for_t<token, on_stop>;
    std::remove_cvref_t<Receiver> receiver;
    std::optional<callback>       cancel{};
    std::atomic<std::size_t>      outstanding{};
    auto start() & noexcept {
        auto token = std::get_stop_token(std::execution::get_env(this->receiver));
        bool stop_possible = token.stop_possible();
        this->outstanding = stop_possible? 2u: 1u;
        if (stop_possible) {
            this->cancel.emplace(token, this);
            if (this->outstanding == 1u) {
                // stop requested before work got started
                std::execution::set_stopped(std::move(this->receiver));
                return;
            }
        }
        work_start(*this);
    }
    auto stop() noexcept {
        work_stop(*this);
        if (--this->outstanding == 0u)
            // work_stop(*this) already caused the work to stop
            std::execution::set_stopped(std::move(this->receiver));
    }
    auto complete(bool stopped) noexcept {
        this->cancel.reset();
        if (--this->outstanding == 0u) {
            // the last outstanding work => complete
            if (stopped)
                std::execution::set_stopped(std::move(this->receiver));
            else
                std::execution::set_value(std::move(this->receiver));
        }
    }
};
```
</details>
</blockquote>
</details>

<details>
<summary><code>unstoppable_token&lt;<i>Token</i>&gt;</code></summary>
<a id="unstoppable_token"></a>
The concept <code>unstoppable_token&lt;<i>Token</i>&gt;</code> is modeled by a <code><i>Token</i></code> if <code>stoppable_token&lt;<i>Token</i>&gt;</code> is true and it can statically be determined that both <code><i>token</i>.stop_requested()</code> and <code><i>token</i>.stop_possible()</code> are <code>constexpr</code> expressions yielding <code>false</code>. This concept is used to avoid extra work when using stop tokens which will never indicate that cancellations are requested.
<blockquote>
<details>
<summary>Example</summary>
The concept yields <code>true</code> for the <code><a href="#never_stop_token">std::never_stop_token</a></code>:

```c++
static_assert(std::unstoppable_token<std::never_stop_token>);
static_assert(not std::unstoppable_token<std::stop_token>);
static_assert(not std::unstoppable_token<std::inplace_stop_token>);
```
</details>
</blockquote>
</details>

## Queries
The queries are used to obtain properties associated with an object.

<details>
<summary>Example defining a query on an environment</summary>
This example shows how to define an environment class which provides a <a href="#get_allocator"><code>get_allocator</code></a> query. The object stores a <code>std::pmr::memory_resource*</code> and returns a correspondingly initialized <code>std::pmr::polymorphic_allocator&lt;&gt;</code>.

```c++
struct alloc_env {
   std::pmr::memory_resource* res{std::pmr::new_delete_resource()};

   auto query(get_allocator_t const&) const noexcept {
       return std::pmr::polymorphic_allocator<>(this->res);
   }
};
```
</details>

<details>
<summary><code>forwarding_query(<i>query</i>) -&gt; bool</code></summary>
<a id="forwarding_query"></a>
<b>Default</b>: <code>false</code>
<br/>
The expression <code>forwarding_query(<i>query</i>)</code> is a <code>constexpr</code> query used to determine if the query <code><i>query</i></code> should be forwarded when wrapping an environment. The expression is required to be a core constant expression if <code><i>query</i></code> is a core constant expression.

The result of the expression is determined as follows:
<ol>
    <li>The result is the value of the expression <code><i>query</i>.query(forwarding_query)</code> if this expression is valid and <code>noexcept</code>.</li>
    <li>The result is <code>true</code> if the type of <code><i>query</i></code> is <code>public</code>ly derived from <code>forwarding_query_t</code>.</li>
    <li>Otherwise the result is <code>false</code>.</li>
</ol>
<blockquote>
<details>
<summary>Example</summary>
When defining a custom query <code><i>custom</i></code> it is desirable to allow the query getting forwarded. It is necessary to explicitly define the result of <code>forwarding_query(<i>custom</i>)</code>. The result can be defined by providing a corresponding <code>query</code> member function. When using this approach the function isn't allowed to throw, needs to return <code>bool</code>, and needs to be a core constant expression:

```c++
struct custom_t {
    // ...
    constexpr bool query(forwarding_query_t const&) const noexcept {
        return true;
    }
};
inline constexpr custom_t custom{};
```

Alternatively, the query can be defined as forwarding by deriving publicly from <code>forwarding_query_t</code>:

```c++
struct custom_t: forwarding_query_t {
    // ...
};
```
</details>
</blockquote>
</details>

<details>
<summary><code>get_allocator(<i>env</i>) -&gt; <i>allocator</i></code></summary>
<a id="get_allocator"></a>
<b>Default</b>: <i>none</i>
<br/>
The expression <code>get_allocator(<i>env</i>)</code> returns an <code><i>allocator</i></code> for any memory allocations in the respective context. If <code><i>env</i></code> doesn't support this query any attempt to access it will result in a compilation error. The value of the expression <code>get_allocator(<i>env</i>)</code> is the result of <code>as_const(<i>env</i>).query(get_allocator)</code> if
<ul>
   <li>the expression is valid;</li>
   <li>the expression is <code>noexcept</code>;</li>
   <li>the result of the expression satisfies <code><i>simple-allocator</i></code>.</li>
</ul>
Otherwise the expression is ill-formed.
<blockquote>
<details>
<summary>Example</summary>
This example shows how to define an environment class which provides a <a href="#get_allocator"><code>get_allocator</code></a> query. The object stores a <code>std::pmr::memory_resource*</code> and returns a correspondingly initialized <code>std::pmr::polymorphic_allocator&lt;&gt;</code>.

```c++
struct alloc_env {
   std::pmr::memory_resource* res{std::pmr::new_delete_resource()};

   auto query(get_allocator_t const&) const noexcept {
       return std::pmr::polymorphic_allocator<>(this->res);
   }
};
```
</details>
</blockquote>
</details>

<details>
<summary><code>get_await_completion_adaptor(<i>queryable</i>) -&gt; <i>awaiter</i></code></summary>
<a id="get_await_completion_adaptor"></a>
If the expression <code>get_await_completion_adaptor(<i>queryable</i>)</code> is valid it yields an awaiter depending on the <code><i>queryable</i></code>. This query is used while getting an awaiter from a sender.
</details>

<details>
<summary><code>get_completion_domain&lt;<i>Tag</i>&gt;(<i>attrs</i>) -&gt; <i>domain</i></code></summary>
<a id="get_completion_domain"></a>
<b>Default</b>: <i>none</i>
<br/>
The expression <code>get_completion_domain&lt;Tag&gt;(<i>attrs</i>)</code> yields the completion domain for the completion signal <code>Tag</code> associated with <code><i>attrs</i></code>. This query can be used to determine the domain a sender <code><i>sender</i></code> completes on for a given completion signal <code>Tag</code> by using <code>get_completion_domain&lt;Tag&gt;(<a href="#get_env">get_env</a>(<i>sender</i>), ev...)</code>. The value of the expression is
<ol>
   <li>equivalent to <code>as_const(<i>attrs</i>).query(get_completion_domain&lt;Tag&gt;, ev...)</code> if
   <code>Tag</code> is one of the types <code>set_value_t</code>, <code>set_error_t</code>, or <code>set_stopped_t</code> and the expression is valid;</li>
   <li>equivalent to <code>get_completion_domain&lt;set_value_t&gt;(<i>attrs</i>, ev...)</code> if <code>Tag</code> is <code>void</code> and the expression is valid;</li>
   <li>equivalent to <code><i>TRY-QUERY</i>(get_completion_scheduler&lt;Tag&gt;(attrs, ev...), get_completion_domain&lt;<a href="#set_value">set_value_t</a>&gt;, ev...)</code> if this expression is well-formed;</li>
   <li>equivalent to <code>default_domain()</code> if <code>scheduler&lt;decltype(attrs)&gt;</code> is <code>true</code> and <code>0u &lt; sizeof...(ev)</code>;</li>
   <li>ill-formed otherwise.</li>
</ol>
</details>

<details>
<summary><code>get_completion_scheduler&lt;<i>Tag</i>&gt;(<i>q</i>, <i>env</i>...) -&gt; <i>scheduler</i></code></summary>
<a id="get_completion_scheduler"></a>
<b>Default</b>: <i>none</i>
<br/>
The expression <code>get_completion_scheduler&lt;Tag&gt;(<i>q</i>, <i>env</i>...)</code> yields the completion scheduler for the completion signal <code>Tag</code> associated with <code><i>q</i></code>. This query can be used to determine the scheduler a sender <code><i>sender</i></code> completes on for a given completion signal <code>Tag</code> by using <code>get_completion_scheduler&lt;Tag&gt;(get_env(<i>sender</i>), <i>env</i>...)</code>. The value of the expression is equivalent to <code>as_const(<i>q</i>).query(get_completion_scheduler&lt;Tag&gt;, <i>env</i>...)</code> if
<ol>
   <li><code>Tag</code> is one of the types <code>set_value_t</code>, <code>set_error_t</code>, or <code>set_stopped_t</code>;</li>
   <li>this expression is valid;</li>
   <li>this expression is <code>noexcept</code>;</li>
   <li>the expression's type satisfies <code>scheduler</code>.</li>
</ol>
Otherwise the expression is invalid.
</details>

<details>
<summary><code>get_completion_signatures&lt;<i>Sender</i>, <i>Env</i>&gt;()</code></summary>
<a id="get_completion_signatures"></a>
The expression <code>get_completion_signatures&lt;<i>Sender</i>, <i>Env</i>&gt;()</code> returns an object whose type is a specialization of <a href="#completion_signatures"><code>completion_signatures</code></a> defining the possible completion signatures of the sender type <code><i>Sender</i></code> when connected to a <a href="#receiver"><code><i>receiver</i></code></a> whose <a href="#environment">environment</a> <code>get_env(<i>receiver</i>)</code> returns an object of type <code><i>Env</i></code>. A <a href="#sender"><code>sender</code></a> defines the result of this query by defining a <code>static consteval</code> member function <code>get_completion_signatures</code>.

To determine the result the <code><i>sender</i></code> is first transformed using <code>transform_sender(<i>sender</i>, <i>env</i>)</code> to get <code><i>new-sender</i></code> with type <code><i>New-Sender-Type</i></code>. With that the result type is
<ol>
    <li>the type of <code>std::remove_cvref_t&lt;<i>New-Sender-Type</i>&gt;::template get_completion_signatures&lt;<i>New-Sender-Type</i>, decltype(<i>env</i>)&gt;()</code> if this expression is valid;</li>
    <li><code>completion_signatures&lt;set_value_t(<i>T</i>), set_error_t(exception_ptr), set_stopped_t()&gt;</code> if <code><i>New-Sender-Type</i></code> is an awaitable type which would yield an object of type <code><i>T</i></code> when it is <code>co_await</code>ed;</li>
    <li>invalid otherwise.</li>
</ol>
<blockquote>
<details>
<summary>Example</summary>
Even when a <a href="#sender"><code>sender</code></a> doesn't need to compute the completion signatures based on an <a href="#environment">environment</a> it is necessary to provide <code>get_completion_signatures</code> member function, for example:

```c++
struct sender {
    using sender_concept = std::execution::sender_tag;
    template <typename...>
    static consteval auto get_completion_signatures() {
        return std::execution::completion_signatures<
            std::execution::set_value_t(int),
            std::execution::set_error_t(std::error_code),
            std::execution::set_stopped_t()
        >{};
    }
    // ...
};
```
</details>
</blockquote>
</details>

<details>
<summary><code>get_delegation_scheduler(<i>env</i>) -&gt; <i>scheduler</i></code></summary>
<a id="get_delegation_scheduler"></a>
The expression <code>get_delegation_scheduler(<i>env</i>)</code> yields the scheduler associated with <code><i>env</i></code> which is used for forward progress delegation. The value of the expression is equivalent to <code>as_const(<i>env</i>).query(get_delegation_scheduler)</code> if
<ol>
   <li>this expression is valid;</li>
   <li>this expression is <code>noexcept</code>;</li>
   <li>the expression's type satisfies <code>scheduler</code>.</li>
</ol>
Otherwise the expression is invalid.
</details>

<details>
<summary><code>get_domain(<i>env</i>) -&gt; <i>domain</i></code></summary>
<a id="get_domain"></a>
The expression <code>get_domain(<i>env</i>)</code> yields the domain associated with <code><i>env</i></code>. The value of the expression is equivalent to <code>D()</code> where <code>D</code> is the type of the expression
<ol>
   <li><code>auto(as_const(<i>env</i>).query(get_domain))</code> if this expression is valid;</li>
   <li>otherwise, <code>get_completion_domain&lt;set_value_t&gt;(get_start_scheduler(env), <i>HIDE-SCHED</i>(env))</code> if this expression is valid;</li>
   <li><code>default_domain()</code> (except <code><i>env</i></code> is evaluated).</li>
</ol>
</details>

<details>
<summary><code>get_env(<i>queryable</i>) -&gt; <i>env</i></code></summary>
<a id="get_env"></a>
<b>Default</b>: <a href="#env"><code>env&lt;&gt;</code></a>
<br/>
The expression <code>get_env(<i>queryable</i>)</code> is used to get the environment <code><i>env</i></code> associated with <code><i>queryable</i></code>. To provide a non-default environment for a <code><i>queryable</i></code> a <code>get_env</code> member needs to be defined. If <code><i>queryable</i></code> doesn't provide the <code>get_env</code> query an object of type <code><a href="#env">env&lt;&gt;</a></code> is returned.
The value of the expression is <ol>
   <li>the result of <code>as_const(<i>queryable</i>).get_env()</code> if this expression is valid and <code>noexcept</code>.</li>
   <li><code>env&lt;&gt;</code> otherwise.</li>
</ol>
<blockquote>
<details>
<summary>Example</summary>
The example defines an <a href="#environment">environment</a> class <code>env</code> which stores a pointer to the relevant data and is returned as the <a href="#environment">environment</a> for the type <code>queryable</code>:

```c++
struct data { /*...*/ };

struct env { data* d; /* ... */ };

struct queryable {
    data* d;
    // ...
    env get_env() const noexcept { return { this->d }; }
};
```

Note that the `get_env` member is both `const` and `noexcept`.
</details>
</blockquote>
</details>

<details>
<summary><code>get_forward_progress_guarantee(<i>scheduler</i>) -&gt; forward_progress_guarantee</code></summary>
<a id="get_forward_progress_guarantee"></a>
The expression <code>get_forward_progress_guarantee(<i>scheduler</i>)</code> yields the forward progress guarantee of the <i>scheduler</i>'s execution agent. The value of the expression is equivalent to <code>as_const(<i>scheduler</i>).query(get_forward_progress_guarantee)</code> if
<ol>
   <li>this expression is valid;</li>
   <li>this expression is <code>noexcept</code>;</li>
   <li>the expression's type is <code>forward_progress_guarantee</code>.</li>
</ol>
Otherwise the expression is invalid.
</details>

<details>
<summary><code>get_scheduler(<i>env</i>) -&gt; <i>scheduler</i></code></summary>
<a id="get_scheduler"></a>
The expression <code>get_scheduler(<i>env</i>)</code> yields the scheduler associated with <code><i>env</i></code>. The value of the expression is equivalent to <code>as_const(<i>env</i>).query(get_scheduler)</code> if
<ol>
   <li>this expression is valid;</li>
   <li>this expression is <code>noexcept</code>;</li>
   <li>the expression's type satisfies <code>scheduler</code>.</li>
</ol>
Otherwise the expression is invalid.
</details>

<details>
<summary><code>get_start_scheduler(<i>env</i>) -&gt; <i>scheduler</i></code></summary>
<a id="get_start_scheduler"></a>
The expression <code>get_start_scheduler(<i>env</i>)</code> yields the scheduler associated with <code><i>env</i></code>. The value of the expression is equivalent to <code>as_const(<i>env</i>).query(get_start_scheduler)</code> if
<ol>
   <li>this expression is valid;</li>
   <li>this expression is <code>noexcept</code>;</li>
   <li>the expression's type satisfies <code>scheduler</code>.</li>
</ol>
Otherwise the expression is invalid.

If the expression <code>get_start_scheduler(get_env(<i>rcvr</i>))</code>
is well-formed it should yield the scheduler the operation state resulting
from <code>connect(<i>sndr</i>, <i>rcvr</i>)</code> gets <code>start</code>ed on.
</details>

<details>
<summary><code>get_stop_token(<i>env</i>) -&gt; <i>stoppable_token</i></code></summary>
<a id="get_stop_token"></a>
The expression <code>get_stop_token(<i>env</i>)</code> yields the stop token associated with <code><i>env</i></code>. The value is the result of the expression <code>as_const(<i>env</i>).query(get_stop_token)</code> if
<ul>
   <li>the expression is valid;</li>
   <li>the expression is <code>noexcept</code>;</li>
   <li>the expression satisfies <code>stoppable_token</code>.</li>
</ul>
Otherwise the value is <code>never_stop_token{}</code>.
</details>

## Customization Point Objects

<details>
<summary><code>connect(<i>sender</i>, <i>receiver</i>) -&gt; <i>operation_state</i></code></summary>
<a id="connect"></a>
The expression <code>connect(<i>sender</i>, <i>receiver</i>)</code> combines <code><i>sender</i></code> and <code><i>receiver</i></code> into an operation state <code><i>state</i></code>. When this <code><i>state</i></code> gets started using <code>start(<i>state</i>)</code> the operation represented by <code><i>sender</i></code> gets started and reports its completion to <code><i>receiver</i></code> or an object copied or moved from <code><i>receiver</i></code>. While the operation state <code><i>state</i></code> isn't started it can be destroyed but once it got started it needs to stay valid until one of the completion signals is called on <code><i>receiver</i></code>.
</details>

<details>
<summary><code>set_error(<i>receiver</i>, <i>error</i>) noexcept -&gt; void</code></summary>
<a id="set_error"></a>
The expression <code>set_error(<i>receiver</i>, <i>error</i>)</code> invokes the <code>set_error</code> completion signal on <code><i>receiver</i></code> with the argument <code><i>error</i></code>, i.e., it invokes <code>std::move(<i>receiver</i>).set_error(<i>error</i>)</code>.
</details>

<details>
<summary><code>set_stopped(<i>receiver</i>) noexcept -&gt; void</code></summary>
<a id="set_stopped"></a>
The expression <code>set_stopped(<i>receiver</i>)</code> invokes the <code>set_stopped</code> completion signal on <code><i>receiver</i></code>, i.e., it invokes <code>std::move(<i>receiver</i>).set_stopped()</code>.
</details>

<details>
<summary><code>set_value(<i>receiver</i>, <i>value</i>...) noexcept -&gt; void</code></summary>
<a id="set_value"></a>
The expression <code>set_value(<i>receiver</i>, <i>value</i>...)</code> invokes the <code>set_value</code> completion signal on <code><i>receiver</i></code> with the argument(s) <code><i>value</i>...</code>, i.e., it invokes <code>std::move(<i>receiver</i>).set_value(<i>value</i>...)</code>.
</details>

<details>
<summary><code>start(<i>state</i>) noexcept -&gt; void</code></summary>
<a id="start"></a>
The expression <code>start(<i>state</i>)</code> starts the execution of the <code>operation_state</code> object <code><i>state</i></code>. Once this expression started executing the object <code><i>state</i></code> is required to stay valid at least until one of the completion signals of <code><i>state</i></code>'s <code>receiver</code> is invoked. Once started exactly one of the completion signals is eventually called.
</details>

## Senders

### Sender Factories

Sender factories create a sender which forms the start of a graph of lazy work items.

<details>
<summary><code>just(<i>value...</i>) -&gt; <i>sender-of</i>&lt;set_value_t(<i>Value...</i>)&gt;</code></summary>
<a id="just"></a>
The expression <code>just(<i>value...</i>)</code> creates a sender which sends <code><i>value...</i></code> on the <code>set_value</code> (success) channel when started (note that <code><i>value...</i></code> can be empty).

<b>Completions</b>
<ul>
<li><code>set_value_t(std::remove_cvref_t&lt;decltype(<i>value</i>)&gt;...)</code></li>
</ul>
</details>

<details>
<summary><code>just_error(<i>error</i>) -&gt; <i>sender-of</i>&lt;set_error_t(<i>Error</i>)&gt;</code></summary>
<a id="just_error"></a>
The expression <code>just_error(<i>error</i>)</code> creates a sender which sends <code><i>error</i></code> on the <code>set_error</code> (failure) channel when started.

<b>Completions</b>
<ul>
<li><code>set_error_t(std::remove_cvref_t&lt;decltype(<i>error</i>)&gt;)</code></li>
</ul>
</details>

<details>
<summary><code>just_stopped() -&gt; <i>sender-of</i>&lt;set_stopped_t()&gt;</code></summary>
<a id="just_stopped"></a>
The expression <code>just_stopped()</code> creates a sender which sends a completion on the <code>set_stopped</code> (cancellation) channel when started.

<b>Completions</b>
<ul>
<li><code>set_stopped_t()</code></li>
</ul>
</details>

<details>
<summary><code>read_env(<i>query</i>) -&gt; <i>sender-of</i>&lt;set_value_t(<i>query-result</i>)&gt;</code></summary>
<a id="read_env"></a>
The expression <code>read_env(<i>query</i>)</code> creates a sender which sends the result of <code><i>query</i></code>ing the environment of the <code><i>receiver</i></code> it gets connected to on the <code>set_value</code> channel when started. Put differently, it calls <code>set_value(move(<i>receiver</i>), <i>query</i>(get_env(<i>receiver</i>)))</code>. For example, in a coroutine it may be useful to extract the stop token associated with the coroutine which can be done using <code>read_env</code>:

```c++
auto token = co_await read_env(get_stop_token);
```

<b>Completions</b>
<ul>
<li><code>set_value_t(decltype(<i>query</i>(get_env(<i>receiver</i>))))</code></li>
</ul>
</details>

<details>
<summary><code>schedule(<i>scheduler</i>) -&gt; <i>sender-of</i>&lt;set_value_t()&gt;</code></summary>
<a id="schedule"></a>
The expression <code>schedule(<i>scheduler</i>)</code> creates a sender which upon success completes on the <code>set_value</code> channel without any arguments running on the execution context associated with <code><i>scheduler</i></code>. Depending on the scheduler it is possible that the sender can complete with an error if the scheduling fails or using <code>set_stopped()</code> if the operation gets cancelled before it is successful.

<b>Completions</b>
<ul>
<li><code>set_value_t()</code> upon success</li>
<li><code>set_error_t(<i>Error</i>)</code> upon failure if <code><i>scheduler</i></code> may fail</li>
<li><code>set_stopped_t()</code> upon cancellation if <code><i>scheduler</i></code> supports cancellation</li>
</ul>
</details>

### Sender Adaptors
The sender adaptors take one or more senders and adapt their respective behavior to complete with a corresponding result. The description uses the informal function <code><i>completions-of</i>(<i>sender</i>)</code> to represent the completion signatures which <code><i>sender</i></code> produces. Also, completion signatures are combined using <code>+</code>: the result is the deduplicated set of the combined completion signatures.

<details>
<summary><code>affine(<i>sender</i>) -&gt; <i>sender-of</i>&lt;<i>completions-of</i>(<i>sender</i>)&gt;</code></summary>
<a id="affine"></a>
The expression <code>affine(<i>sender</i>)</code> creates a sender which completes on the same scheduler it was started on, even if <code><i>sender</i></code> changes the scheduler. The scheduler to resume on is determined using <code>get_start_scheduler(get_env(<i>rcvr</i>))</code> where <code><i>rcvr</i></code> is the receiver the sender is <code>connect</code>ed to. The scheduler <code><i>sched</i></code> returned from <code>get_start_scheduler(get_env(<i>rcvr</i>))</code> has to be infallible, i.e., the completion signatures of <code>schedule(<i>sched</i>)</code> only contain <code>set_value_t()</code>.

The primary use of <code>affine</code> is implementing scheduler affinity for <code>task</code>.
</details>

<details>
<summary><code>associate(<i>sndr</i>, <i>token</i>) -&gt; <i>sender</i></code></summary>
<a id="associate"></a>
</details>

<details>
<summary><code>bulk(<i>sndr</i>, <i>policy</i>, <i>shape</i>, <i>fun</i>) -&gt; <i>sender</i></code></summary>
<a id="bulk"></a>

When <code><i>sndr</i></code> completes successfully, the algorithm <code>bulk</code> invokes <code><i>fun</i>(<i>index</i>, <i>args</i>...)</code> with each value in the range <code>[0...<i>shape</i>)</code>:

<ol>
   <li><code><i>index</i></code> is the index to process.</li>
  <li><code><i>args</i>...</code> are the values <code><i>sndr</i></code> completed with.</li>
</ol>

The parameter <code><i>policy</i></code> indicates whether the invocations of <code><i>fun</i></code> can be concurrent. When <code><i>sndr</i></code> completes with <code>set_error</code> or <code>set_stopped</code>, <code>bulk</code> completes correspondingly.

The default implementation of <code>bulk</code> is identical to <code>bulk_chunked</code>: it invokes <code><i>fun</i></code> without any scheduling where <code><i>sndr</i></code> completed. Schedulers may customize <code>bulk</code> to suit the needs of the scheduler.

<b>Completions</b>
<ul>
   <li>The completions of <code><i>sndr</i></code>.</li>
   <li><code><a href="#set_error">set_error</a></code> with an error argument for any errors the scheduler may produce.</li>
   <li><code><a href="#set_error">set_error</a>(std::exception_ptr)</code> if any of invocations of <code><i>fun</i></code> isn't <code>noexcept</code>.</li>
</ul>
<details>
<summary>Example</summary>

The example defines a <code>print</code> function used as argument to <code>bulk</code> which prints its arguments and the thread ID where it executes. The work graph constructed starts work on a parallel schedule. The work consists of a value send to <code>bulk</code>. The <code>std::par</code> argument indicates that the <code>10</code> invocations can be concurrent.

```c++
auto print([](auto&&... v){
        std::println("idx={} arg={} thread={}", v..., std::this_thread::get_id());
    });
ex::sync_wait(
    ex:starts_on(
        ex::get_parallel_scheduler(),
        ex::just(42) | ex::bulk(std::par, 10, print)
    )
);
```
</details>
</details>

<details>
<summary><code>bulk_chunked(<i>sndr</i>, <i>policy</i>, <i>shape</i>, <i>fun</i>) -&gt; <i>sender</i></code></summary>
<a id="bulk_chunked"></a>

The algorithm <code>bulk_chunked</code> behaves like [<code>bulk</code>](#bulk). The "<code>chunked</code>" indicates that a scheduler specializing this algorithm should process the indices in chunks.
</details>

<details>
<summary><code>bulk_unchunked(<i>sndr</i>, <i>policy</i>, <i>shape</i>, <i>fun</i>) -&gt; <i>sender</i></code></summary>
<a id="bulk_unchunked"></a>

The algorithm <code>bulk_unchunked</code> behaves like [<code>bulk</code>](#bulk). The "<code>unchunked</code>" indicates that a scheduler specializing this algorithm should process the indices individually.
</details>

<details>
<summary><code>continues_on(<i>sender</i>, <i>scheduler</i>) -&gt; <i>sender-of</i>&lt;<i>completions-of</i>(<i>sender</i>) + <i>completions-of</i>(schedule(<i>scheduler</i>))&gt;</code></summary>
<a id="continues_on"></a>
The expression <code>continues_on(<i>sender</i>, <i>scheduler</i>)</code> creates a sender <code><i>cs</i></code> which starts <code><i>sender</i></code> when started. The results from <code><i>sender</i></code> are stored. Once <code><i>sender</i></code> completes, <code>schedule(<i>scheduler</i>)</code> is <code>start</code>ed and <code><i>cs</i></code> completes with the stored results on that execution context.

<b>Completions</b>
<ul>
<li><code><i>completions-of</i>(<i>sender</i>)</code></li>
<li><code><i>completions-of</i>(schedule(<i>scheduler</i>))</code></li>
</ul>
</details>

<details>
<summary><code>into_variant(<i>sender</i>) -&gt; <i>sender-of</i>&lt;set_value_t(std::variant&lt;<i>Tuple</i>...&gt;)&gt;</code></summary>
<a id="into_variant"></a>
The expression <code>into_variant(<i>sender</i>)</code> creates a sender which transforms the results of possibly multiple <code>set_value</code> completions of <code><i>sender</i></code> into one <code>set_value</code> completion representing the different upstream results as different options of a <code>variant&lt;<i>Tuple</i>...&gt;</code> where each <code><i>Tuple</i></code> is a <code>tuple</code> of values initialized with the respective arguments passed to <code>set_value</code>. The order of options in the <code>variant</code> isn't specified.
</details>

<details>
<summary><code>let_error(<i>upstream</i>, <i>fun</i>) -&gt; <i>sender</i></code></summary>
<a id="let_error"></a>
The expression <code>let_error(<i>upstream</i>, <i>fun</i>)</code> yields a sender <code><i>sndr</i></code> which uses an error completion (<code>set_error</code>) of <code><i>upstream</i></code> as an argument to invoke <code><i>fun</i></code> which has to return another sender <code><i>inner-sndr</i></code> and the completion of <code><i>inner-sndr</i></code> becomes the completion of <code><i>sndr</i></code>. If this invocation results in an exception <code><i>sndr</i></code> completes with an error completion with the result of <code>std::current_exception</code>. If <code><i>upstream</i></code> completes successfully (<code>set_value</code>) or with a cancellation (<code>set_stopped</code>) this completion becomes the completion of <code><i>sndr</i></code>.
</details>

<details>
<summary><code>let_stopped(<i>upstream</i>, <i>fun</i>) -&gt; <i>sender</i></code></summary>
<a id="let_stopped"></a>
The expression <code>let_stopped(<i>upstream</i>, <i>fun</i>)</code> yields a sender <code><i>sndr</i></code> which uses a cancellation completion (<code>set_stopped</code>) of <code><i>upstream</i></code> to invoke <code><i>fun</i></code> which has to return another sender <code><i>inner-sndr</i></code> and the completion of <code><i>inner-sndr</i></code> becomes the completion of <code><i>sndr</i></code>. If this invocation results in an exception <code><i>sndr</i></code> completes with an error completion with the result of <code>std::current_exception</code>. If <code><i>upstream</i></code> completes successfully (<code>set_value</code>) or with an error (<code>set_error</code>) this completion becomes the completion of <code><i>sndr</i></code>.
</details>

<details>
<summary><code>let_value(<i>upstream</i>, <i>fun</i>) -&gt; <i>sender</i></code></summary>
<a id="let_value"></a>
The expression <code>let_value(<i>upstream</i>, <i>fun</i>)</code> yields a sender <code><i>sndr</i></code> which uses a successful completion (<code>set_value</code>) of <code><i>upstream</i></code> as arguments to invoke <code><i>fun</i></code> which has to return another sender <code><i>inner-sndr</i></code> and the completion of <code><i>inner-sndr</i></code> becomes the completion of <code><i>sndr</i></code>. If this invocation results in an exception <code><i>sndr</i></code> completes with an error completion with the result of <code>std::current_exception</code>. If <code><i>upstream</i></code> completes with a cancellation (<code>set_stopped</code>) or with an error (<code>set_error</code>) this completion becomes the completion of <code><i>sndr</i></code>.
</details>

<details>
<summary><code>on(<i>sched</i>, <i>sndr</i>)</code>, <code>on(<i>sndr</i>, <i>sched</i>, <i>closure</i>)</code></summary>
<a id="on"></a>
The <code>on</code> algorithm is a pipeable sender adaptor. Let <code><i>on-sender</i></code> be
<ul>
  <li><code><i>sndr</i></code> when the form <code>on(<i>sched</i>, <i>sndr</i>)</code> is used;</li>
  <li><code><i>closure</i>(<i>sndr</i>)</code> when the form <code>on(<i>sndr</i>, <i>sched</i>, <i>closure</i>)</code> is used.</li>
</ul>
The sender <code><i>on-sender</i></code> is started on <code><i>sched</i></code>'s execution context.
The <code>on</code> algorithm completes on the original scheduler (obtained using <code>get_start_scheduler</code>) with the result of the <code><i>on-sender</i></code>.
</details>

<details>
<summary><code>schedule_from(<i>sender</i>) -&gt; <i>sender</i></code></summary>
<a id="schedule_from"></a>
The expression <code>schedule_from(<i>sender</i>)</code> yields a
sender which behaves like <code><i>sender</i></code>. The purpose of the <code>schedule_from</code>
is to allow schedulers to customize how to transition off the execution context.
</details>

<details>
<summary><code>spawn(<i>sndr</i>, <i>token</i>) -&gt; void</code></summary>
<a id="spawn"></a>

TODO
</details>

<details>
<summary><code>spawn_future(<i>sndr</i>, <i>token</i>) -&gt; <i>sender</i></code></summary>
<a id="spawn_future"></a>

TODO
</details>

<details>
<summary><code>starts_on(<i>scheduler</i>, <i>sender</i>) -&gt; <i>sender</i></code></summary>
<a id="starts_on"></a>
The expression <code>starts_on(<i>scheduler</i>, <i>sender</i>)</code> yields a sender
which starts <code><i>sender</i></code> on the <code><i>scheduler</i></code>'s context, i.e.,
it starts <code>schedule(<i>scheduler</i>)</code> and then starts <code><i>sender</i></code>
where the scheduler's sender completes.
</details>

<details>
<summary><code>stopped_as_error(<i>sndr</i>)</code></summary>
<a id="stopped_as_error"></a>

TODO
</details>

<details>
<summary><code>stopped_as_optional(<i>sndr</i>)</code></summary>
<a id="stopped_as_optional"></a>

TODO
</details>

<details>
<summary><code>then(<i>upstream</i>, <i>fun</i>) -&gt; <i>sender</i></code></summary>
<a id="then"></a>
The expression <code>then(<i>upstream</i>, <i>fun</i>)</code> yields a sender <code><i>sndr</i></code> which on successful completion of <code><i>upstream</i></code> (<code>set_value</code>) calls <code><i>fun</i></code> with the arguments passed to <code>set_value</code> and yields the function return as its own result. If the function throws or <code><i>upstream</i></code> completes with an error (<code>set_error</code>) the exception or the error becomes <code><i>sndr</i></code>'s result. If <code><i>upstream</i></code> completes with a cancellation (<code>set_stopped</code>) <code><i>sndr</i></code> also completes with <code>set_stopped</code>.
</details>

<details>
<summary><code>unstoppable(<i>sender</i>) -&gt; <i>sender</i></code></summary>
<a id="unstoppable"></a>
The expression <code>unstoppable(<i>sender</i>)</code> yields a sender which
passes its receiver's environment to <code><i>sender</i></code> except that
the <code>get_stop_token</code> query returns <code>never_stop_token</code>:
the resulting sender behaves like <code><i>sender</i></code> except that it
is unstoppable.
</details>

<details>
<summary><code>upon_error(<i>upstream</i>, <i>fun</i>) -&gt; <i>sender</i></code></summary>
<a id="upon_error"></a>
The expression <code>upon_error(<i>upstream</i>, <i>fun</i>)</code> yields a sender <code><i>sndr</i></code> which passes an error completion (<code>set_error</code>) of <code><i>upstream</i></code> to <code><i>fun</i></code> and uses the result of this function invocation for its own successful (<code>set_value</code>) completion. If the function invocation throws <code>std::current_exception()</code> becomes <code><i>sndr</i></code>'s error (<code>set_error</code>) completion. The success (<code>set_value</code>) and cancellation (<code>set_stopped</code>) completions of <code><i>upstream</i></code> are forwarded.
</details>

<details>
<summary><code>upon_stopped(<i>upstream</i>, <i>fun</i>) -&gt; <i>sender</i></code></summary>
<a id="upon_stopped"></a>
The expression <code>upon_stopped(<i>upstream</i>, <i>fun</i>)</code> yields a sender <code><i>sndr</i></code> which invokes <code><i>fun</i></code> when the <code><i>upstream</i></code> completes with cancellation (<code>set_stopped</code>) and uses the result of this function invocation for its own successful (<code>set_value</code>) completion. If the function invocation throws <code>std::current_exception()</code> becomes <code><i>sndr</i></code>'s error (<code>set_error</code>) completion. The success (<code>set_value</code>) and error (<code>set_error</code>) completions of <code><i>upstream</i></code> are forwarded.
</details>

<details>
<summary><code>when_all(<i>sender</i>...) -&gt; <i>sender</i></code></summary>
<a id="when_all"></a>
The expression <code>when_all(<i>sender</i>...)</code> yields a sender <code><i>sndr</i></code> which completes successfully (<code>set_value</code>) when all nested senders <code><i>sender</i>...</code> completed successfully using the results of the nested senders in order. If any of the senders completes with an error (<code>set_error</code>) or a cancellation (<code>set_stopped</code>) the first such completion becomes the completion of <code><i>sndr</i></code> once all nested senders completed. A stop is requested for the stop source(s) whose token was passed to the nested senders.
</details>

<details>
<summary><code>when_all_with_variant(<i>sender</i>...) -&gt; <i>sender</i></code></summary>
<a id="when_all_with_variant"></a>
</details>

<details>
<summary><code>write_env(<i>sender</i>, <i>env</i>) -&gt; <i>sender</i></code></summary>
<a id="write_env"></a>
The expression <code>write_env(<i>sender</i>, <i>env</i>)</code> creates a sender
which passes a receiver to <code><i>sender</i></code> which combines the environment
<code><i>env</i></code> with the receiver's environment. The
queries from <code><i>env</i></code> take precedence over those from the receiver's environment.
<blockquote>
<details>
<summary>Example</summary>

This example shows using `write_env` providing an environment with an allocator:

```c++
std::pmr::monotonic_buffer_resource        mbr;
std::pmr::polymorphic_allocator<std::byte> mbr_alloc(&mbr);
std::execution::sync_wait(
      std::execution::read_env(std::get_allocator)
    | std::execution::then([&](auto alloc){ assert(mbr_alloc == alloc); })
    | std::execution::write_env(std::execution::env{std::execution::prop{std::get_allocator, mbr_alloc}})
);
```

Note that `write_env` affects the sender passed as first argument or, when using
`|`, the sender before the `|`.
</details>
</blockquote>
</details>


### Sender Consumers

<details>
<summary><code>sync_wait(<i>sender</i>) -&gt; std::optional&lt;std::tuple&lt;T...&gt;&gt;</code></summary>
<a id="sync_wait"></a>
</details>

<details>
<summary><code>sync_wait_with_variant(<i>sender</i>) -&gt; std::optional&lt;std::variant&lt;std::tuple&lt;T...&gt;...&gt;&gt;</code></summary>
<a id="sync_wait_with_variant"></a>
</details>

## Schedulers

- `inline_scheduler`
- `parallel_scheduler`

<details>
<summary><code>parallel_scheduler_replacement::bulk_item_receiver_proxy</code></summary>
<a id="bulk_item_receiver_proxy"></a>

The class <code>bulk_item_receiver_proxy</code> publicly derives from <a href="#receiver_proxy"><code>receiver_proxy</code></a>.
It adds one member:

<dl>
<dt><code>virtual void execute(std::size_t begin, std::size_t end) noexcept = 0</code></dt>
<dd>
The member <code>execute</code> is invoked on the corresponding execution context to
process the indices in the range <code>[begin, end)</code>. This member may be
invoked concurrently on the same object.
</dd>
</dl>
</details>

<details>
<summary><code>parallel_scheduler_replacement::parallel_scheduler_backend</code></summary>
<a id="parallel_scheduler_backend"></a>

The class <code>parallel_scheduler_replacement::parallel_scheduler_backend</code> defines an abstract interface used to implement <a href="#parallel_scheduler"><code>parallel_scheduler</code></a>. Implementations of its member functions invoke members on a <a href="#receiver_proxy"><code>receiver_proxy</code></a> or a <a href="#bulk_item_receiver_proxy"><code>bulk_item_receiver_proxy</code></a> on the execution context represented by the <code>parallel_scheduler_backend</code> object. It has the following members:

<dl>
  <dt><code>virtual ~parallel_scheduler_backend() = default</code></dt>
  <dd>It has a <code>virtual</code> destructor.</dd>
  <dt><code>virtual void schedule(<a href="#receiver_proxy">receiver_proxy</a>&amp; <i>rcvr</i>, span&lt;byte&gt; <i>buffer</i>) noexcept = 0</code></dt>
  <dd>The member <code>schedule</code> is a pure <code>virtual</code> member function used to invoke <code><i>rcvr</i>.set_value()</code> on the corresponding execution context when successful,
  <code><i>rcvr</i>.set_error(<i>ex_ptr</i>)</code> upon error, or <code><i>rcvr</i>.set_stopped()</code> upon cancellation of the operation. Exactly one of the completion functions is invoked. The object referenced by <code><i>rcvr</i></code> and the memory referenced by <code><i>buffer</i></code> remain valid until the completion function is called. The memory referenced by <code><i>buffer</i></code> may be used to avoid allocating memory if it provides enough memory.</dd>
  <dt><code>virtual void schedule_bulk_chunked(size_t <i>n</i>, <a href="#bulk_item_receiver_proxy">bulk_item_receiver_proxy</a>&amp; <i>rcvr</i>, span&lt;byte&gt; <i>buffer</i>) noexcept = 0</code></dt>
  <dd>The member <code>schedule_bulk_chunked</code> is a pure <code>virtual</code> member function to start processing <code><i>c</i></code> chunks of indices on the execution context. The number of chunks <code><i>c</i></code> is chosen by the implementation. For each <code><i>k</i></code> in the range of <code>[0, <i>c</i>)</code> the implementation invokes <code><i>rcvr</i>.execute(<i>i<sub>k</sub></i>, <i>i<sub>k</sub></i> + <i>s<sub>k</sub></i>)</code> with <code>0 &lt; <i>s<sub>k</sub></i></code> on the corresponding execution context such that the union of the non-overlapping ranges <code>[<i>i<sub>k</sub></i>, <i>i<sub>k</sub></i> + <i>s<sub>k</sub></i>)</code> is a subset of <code>[0, <i>n</i>)</code>. If the call completes successfully, i.e., it completes with <code><i>rcvr</i>.set_value()</code> it is exactly the set <code>[0, <i>n</i>)</code>. The invocations can be concurrent. When successful the function completes with an invocation of <code><i>rcvr</i>.set_value()</code> on the corresponding execution context. Upon encountering an error the function invokes <code><i>rcvr</i>.set_error(ex_ptr)</code> on some execution context. Upon cancellation the function invokes <code><i>rcvr</i>.set_stopped()</code> on some execution context. Exactly one of the completion functions is invoked. The object referenced by <code><i>rcvr</i></code> and the memory referenced by <code><i>buffer</i></code> remain valid until the completion function is called (i.e., any invocation of <code>execute</code> happens before any invocation of a completion function). The memory referenced by <code><i>buffer</i></code> may be used to avoid allocating memory if it provides enough memory.</dd>
  <dt><code>virtual void schedule_bulk_unchunked(size_t <i>n</i>, <a href="#bulk_item_receiver_proxy">bulk_item_receiver_proxy</a>&amp;, span&lt;byte&gt; <i>buffer</i>) noexcept = 0</code></dt>
  <dd>The member <code>schedule_bulk_unchunked</code> is a pure <code>virtual</code> member function to start processing <code><i>n</i></code> indices on the execution context. For each <code><i>k</i></code> in the range of <code>[0, <i>n</i>)</code> implementations invoke <code><i>rcvr</i>.execute(<i>k</i>, <i>k</i> + 1)</code> at most once. The invocations happen on the corresponding execution context. The invocations can be concurrent. When successful the function invokes <code>execute(<i>k</i>, <i>k</i> + 1)</code> exactly once for each <code><i>k</i></code> in the range <code>[0, n)</code> and completes with an invocation of <code><i>rcvr</i>.set_value()</code> on the corresponding execution context. Upon encountering an error the function invokes <code><i>rcvr</i>.set_error(ex_ptr)</code> on some execution context. Upon cancellation the function invokes <code><i>rcvr</i>.set_stopped()</code> on some execution context. Exactly one of the completion functions is invoked. The object referenced by <code><i>rcvr</i></code> and the memory referenced by <code><i>buffer</i></code> remain valid until the completion function is called (i.e., any invocation of <code>execute</code> happens before any invocation of a completion function). The memory referenced by <code><i>buffer</i></code> may be used to avoid allocating memory if it provides enough memory.</dd>
</dl>
<details>
<summary>Example</summary>
The example defines a specialization of <code>parallel_scheduler_backend</code> using one thread. It replaces the <a href="#query_parallel_scheduler_backend"><code>std::execution::parallel_scheduler_replacement::query_parallel_scheduler_backend</code></a> causing <a href="#get_parallel_scheduler"><code>get_parallel_scheduler()</code></a> to return a <a href="#parallel_scheduler"><code>parallel_scheduler</code></a> backed by an object of the custom <code>backend</code> class.

```c++
namespace {
template <typename... Args>
auto trace(std::format_string<Args...> fmt, Args&&... args) -> void {
    auto line(std::format(fmt, std::forward<Args>(args)...));
    line += '\n';
    std::cout.write(line.data(), std::streamsize(line.size())).flush();
}

class backend final: public ex::parallel_scheduler_replacement::parallel_scheduler_backend {
    using receiver_proxy           = ex::parallel_scheduler_replacement::receiver_proxy;
    using bulk_item_receiver_proxy = ex::parallel_scheduler_replacement::bulk_item_receiver_proxy;

  public:
    // This parallel scheduler isn't particularly parallel; it uses a single thread for scheduled
    // work. The std::span<std::byte> is a buffer used by scheduled work to store temporary data:
    // it could be used to hold an operation state and avoid the spawn.
    auto schedule(receiver_proxy& rcvr, std::span<std::byte>) noexcept -> void override final {
        submit(rcvr, []() noexcept {});
    }
    auto schedule_bulk_chunked(std::size_t shape, bulk_item_receiver_proxy& rcvr, std::span<std::byte>) noexcept
        -> void override final {
        submit(rcvr, [&rcvr, shape]() noexcept { if (0u < shape) { rcvr.execute(0, shape); } });
    }
    auto schedule_bulk_unchunked(std::size_t shape, bulk_item_receiver_proxy& rcvr, std::span<std::byte>) noexcept
        -> void override final {
        submit(rcvr, [&rcvr, shape]() noexcept {
            for (std::size_t i{}; i != shape; ++i) {
                rcvr.execute(i, i + 1u);
            }
        });
    }
    ~backend() override final {
        trace("destroying backend");
        scope.request_stop();
        ex::sync_wait(scope.join());
        loop.finish();
        thread.join();
        trace("backend destroyed");
    }

  private:
    auto submit(receiver_proxy& rcvr, auto work) -> void {
        ex::spawn(ex::starts_on(this->loop.get_scheduler(),
                                ex::just() | ex::then([&rcvr, work = std::move(work)]() noexcept {
                                    work();
                                    rcvr.set_value();
                                })) |
                      ex::upon_stopped([&rcvr]() noexcept { rcvr.set_stopped(); }),
                  scope.get_token());
    }
    void               run() { loop.run(); }
    ex::counting_scope scope;
    ex::run_loop       loop;
    std::thread        thread{[this] { run(); }};
};
} // namespace

namespace beman::execution::parallel_scheduler_replacement {
auto query_parallel_scheduler_backend() -> std::shared_ptr<parallel_scheduler_backend> {
    static auto rc{std::make_shared<backend>()};
    return rc;
}
} // namespace beman::execution::parallel_scheduler_replacement
```
</details>
</details>

<details>
<summary><code>std::shared_ptr&lt;parallel_scheduler_backend&gt; parallel_scheduler_replacement::query_parallel_scheduler_backend()</code></summary>
<a id="query_parallel_scheduler_backend"></a>

The function <code>query_parallel_scheduler_backend</code> is a replaceable function, similar to
<code>::operator new</code> and <code>::operator delete</code>. It can be customized to cause
<a href="#get_parallel_scheduler"><code>get_parallel_scheduler()</code></a> to return a <a href="#parallel_scheduler"><code>parallel_scheduler</code></a> which is backed by a custom backend.
</details>

<details>

<summary><code>parallel_scheduler_replacement::receiver_proxy</code></summary>
<a id="receiver_proxy"></a>
The class <code>receiver_proxy</code> defines an interface used by type-erased schedulers like <a href="#parallel_scheduler"><code>parallel_scheduler</code></a> and <a href="#task_scheduler"><code>task_scheduler</code></a> via the <a href="#parallel_scheduler_backend"><code>parallel_scheduler_backend</code></a>. It has the following members:

<dl>
<dt><code>virtual ~receiver_proxy() = default</code></dt>
<dd>The class defines a <code>virtual</code> destructor.</dd>
<dt><code>virtual void set_value() noexcept = 0</code></dt>
<dd>This member is used by the caller to complete successfully.</dd>
<dt><code>virtual void set_error(std::exception_ptr ep) noexcept = 0</code></dt>
<dd>
This member is used by the caller to complete with an error signal. The argument <code>ep</code>
can be used to indicate the error.
</dd>
<dt><code>virtual void set_stopped() noexcept = 0</code></dt>
<dd>This member is used by the caller to complete with a stopped signal.</dd>
<dt><code>template &lt;typename P, typename Q&gt; std::optional&lt;P&gt; try_query(Q) const noexcept</code></dt>
<dd>
The member <code>try_query</code> can be used to access environment properties associated
with a <code>receiver_proxy</code> object: if the object supports the query <code>Q</code>
with the type <code>P</code> an <code>std::optional&lt;P&gt;</code> with a corresponding
value is returned. Otherwise the <code>std::optional&lt;P&gt;</code> is empty.
The set of supported properties and their types is implementation defined.
The only guaranteed property is <a href="#get_stop_token"><code>get_stop_token_t</code></a> with type
<a href="#inplace_stop_token"><code>inplace_stop_token</code></a>.
</dd>
</dl>
</details>

- `task_scheduler`

## Scopes

<details>
<summary><code>simple_counting_scope</code></summary>
<a id="simple_counting_scope"></a>

A <code>simple_counting_scope</code> maintains a count of
<a href="#scope_association">associations</a>.
There are a few operations involving a <code>simple_counting_scope</code>:

<ol>
<li>It can be default constructed. It can't be copied, moved, or assigned.</li>
<li>It can be destroyed in an appropriate state (essentially, the scope was never used or <code>join()</code> has completed; see below). Destroying a <code>simple_counting_scope</code> when inappropriate results in <code>std::terminate()</code> being invoked.</li>
<li>The member <code>get_token()</code> yields a <a href="#scope_token"><code>scope_token</code></a> which can be used to associate objects with the scope, e.g., using the <a href="#spawn"><code>spawn</code></a> algorithm.</li>
<li>Invoking the member <code>close()</code> causes any further attempt to create a new association for the <code>simple_counting_scope</code> to fail.</li>
<li>The member <code>join()</code> yields a <a href="#sender"><code>sender</code></a> which, when <a href="#start"><code>start</code>ed</a>, completes when the <code>simple_counting_scope</code> doesn't have any more associations. <a href="#start"><code>start</code>ing</a> such a sender does not <code>close</code> a scope although once it completes, i.e., when there are no associations anymore (which may be immediate), the scope won't accept any new associations.</li>
</ol>

Once there was any association used with a scope <code>s</code>, it can only be destroyed once a <a href="#sender"><code>sender</code></a> returned from <code>s.join()</code> was <a href="#connect"><code>connect</code>ed</a> to a <a href="#receiver"><code>receiver</code></a>, the resulting <a href="#operation_state"><code>operation_state</code></a> was <a href="#start"><code>start</code>ed</a>, and the operation completed: this signal indicates that <code>s</code> doesn't hold any further association.

Note that associations will also fail if there are already <code>simple_counting_scope::max_associations</code> outstanding associations, i.e., there are three conditions for new associations being unavailable for a <code>simple_counting_scope s</code>:

<ol>
<li><code>s.close()</code> was invoked.</li>
<li>The result of <code>s.join()</code> was <a href="#start"><code>start</code>ed</a> and the operation completed.</li>
<li><code>s</code> currently manages <code>s.max_associations</code> associations.</li>
</ol>

Using any of the operations <code>get_token</code>, <code>join</code>, <a href="#start"><code>start</code>ing</a> the corresponding <a href="#sender"><code>sender</code></a>, <code>close</code>, and associating/disassociating objects on a <code>simple_counting_scope</code> object does not introduce a data race, i.e., these operations behave as atomic operations. The <a href="#sender"><code>sender</code></a> returned from <code>join()</code> either completes immediately when <a href="#start"><code>start</code>ed</a> or it completes on the <a href="#scheduler"><code>scheduler</code></a> obtained by applying <a href="#get_start_scheduler"><code>get_start_scheduler</code></a> to the <a href="#receiver"><code>receiver</code></a>'s environment (unless the scheduling operation fails, in which case it completes with that error or a stopped signal).

</details>

<details>
<summary><code>counting_scope</code></summary>
<a id="counting_scope"></a>

A <code>counting_scope</code> behaves like a <a href="#simple_counting_scope"><code>simple_counting_scope</code></a> except that it adds stop support, e.g., for shutdown:

<ul>
<li>Its <a href="#scope_token">scope token</a> (returned from <code>get_token()</code>) provides a <code>wrap(<i>sndr</i>)</code> member function which adds an environment providing a <a href="#get_stop_token"><code>get_stop_token</code></a> query yielding a <a href="#stoppable_token"><code>stoppable_token</code></a> combining the <a href="#stoppable_token">stop tokens</a> from the <a href="#receiver"><code>receiver</code></a>'s environment and the scope (a <a href="#simple_counting_scope"><code>simple_counting_scope</code></a>'s <a href="#scope_token">scope token</a> <code>wrap</code> member returns its argument unchanged).</li>
<li>The member <code>request_stop()</code> causes a stop request on the <a href="#stoppable_token">stop token</a> provided by the scope. Note that <code>request_stop()</code> does not <code>close()</code> the scope and the stop request is permanent. <code>request_stop()</code> doesn't introduce a data race.</li>
</ul>

A reasonable use of the member functions on a <code>counting_scope s</code> could be:

<ol>
<li>Start relevant work using, e.g., <code><a href="#spawn">spawn</a>(<i><a href="#sender">sndr</a></i>, s.get_token())</code>.</li>
<li>Once relevant work was <a href="#spawn"><code>spawn</code>ed</a> a <a href="#sender"><code>sender</code></a> returned from <code>s.join()</code> is <a href="#start"><code>start</code>ed</a>. If there is no associated work, <a href="#start"><code>start</code>ing</a> the <code>join <a href="#sender">sender</a></code> immediately moves <code>s</code> into a state not allowing any further associations.</li>
<li>The shutdown sequence is started using <code>s.close()</code> to avoid new work getting associated with <code>s</code>.</li>
<li><code>s.request_stop()</code> is invoked to cancel outstanding work.</li>
<li>The completion of the <code>join <a href="#sender">sender</a></code> is awaited before <code>s</code> can be destroyed.</li>
</ol>

</details>

## Helpers

- `apply_sender`

<details>
<summary><code>as_awaitable(<i>expr</i>, <i>promise</i>)</code></summary>
<a id="as_awaitable"></a>
The expression <code>as_awaitable(<i>expr</i>, <i>promise</i>)</code> tries to
create an awaitable from <code><i>expr</i></code> and <code><i>promise</i></code>. It
tries the following transformations:
<ol>
<li><code><i>expr</i>.as_awaitable(<i>promise</i>)</code> if this expression is well-formed; otherwise</li>
<li><code><i>adapt-for-await-completion</i>(transform_sender(<i>expr</i>, get_env(<i>promise</i>)))</code> if this expression is well-formed; otherwise</li>
<li><code><i>expr</i></code> if <code><i>GET-AWAITER</i>(<i>expr</i>)</code> is an awaiter for <code><i>promise</i></code>; otherwise</li>
<li><code><i>sender-awaitable</i>{<i>adapt-for-await-completion</i>(transform_sender(<i>expr</i>, get_env(<i>promise</i>))), <i>promise</i>}</code> if this expression is well-formed; otherwise</li>
<li><code><i>expr</i></code></li>
</ol>
</details>

<details>
<summary><code>completion_signatures&lt;<i>Sig</i>...&gt;</code></summary>
<a id="completion_signatures"></a>
The template specialization <code>completion_signatures&lt;<i>Sig</i>...&gt;</code> is a list
of completion signatures used to declare and compute the result types of senders.

It has two exposition-only member templates:
<ol>
<li><code><i>count-of</i>(<i>tag</i>)</code> providing a constant expression with the count of <code><i>tag</i></code> completions.</li>
<li><code><i>for-each</i>(<i>fun</i>)</code> invoking <code><i>fun</i></code> with a pointer to each of the completion signatures <code><i>Sig</i>...</code>. The function is used to verify the completion signature types.</li>
</ol>
</details>

- `completion_signatures_t`
- `connect_result_t`
- `default_domain`

<details>
<summary><code>dependent_sender_error</code></summary>
<a id="dependent_sender_error"></a>

The class <code>dependent_sender_error</code> is derived from <code>std::exception</code> without any further additions.
</details>

<details>
<summary><code>env&lt;Ev...&gt;</code></summary>
<a id="env"></a>
The expression <code>env(<i>ev</i>...)</code> creates an environment by combining the environments
<code><i>ev</i>...</code>. If multiple of the environments support an identical query, the first
one from the first environment is used.
</details>

- <a id="env_of_t"></a>`env_of_t`

<details>
<summary><code>error_types_of_t&lt;<i>Sndr</i>, <i>Env</i> = env&lt;&gt;, <i>Variant</i> = <i>variant-or-empty</i>&gt;</code></summary>
<a id="error_types_of_t"></a>
The template specialization <code>error_types_of_t&lt;<i>Sndr</i>, <i>Env</i>, <i>Variant</i>&gt;</code> gets <code><i>Sndr</i></code> error completion signatures when using the environment <code><i>Env</i></code>. The result is represented as a <code><i>Variant</i>&lt;<i>E</i>...&gt;</code> where <code><i>E</i>...</code> is the list of argument types to the completion signatures.
</details>

- `operation_state_tag`

<details>
<summary><code>prop&lt;Query, Value&gt;</code></summary>
<a id="prop"></a>
The expression <code>prop(<i>query</i>, <i>value</i>)</code> creates an object which can
be queried for query <code><i>query</i></code> which results in <code><i>value</i></code>.

</details>

- `receiver_tag`

<details>
<summary><code>run_loop</code></summary>
<a id="run_loop"></a>
The class <code>run_loop</code> provides a scheduler to execute work on. It is used
to implement <code>sync_wait(<i>sndr</i>)</code>. The <code>public</code> methods on
an object <code><i>loop</i></code> of type <code>run_loop</code> are:
<ul>
<li><code><i>loop</i>.get_scheduler()</code> to get a scheduler scheduling work on <code><i>loop</i></code>.</li>
<li><code><i>loop</i>.finish()</code> to request <code><i>loop</i></code> to exit processing work items. Note that <code>run_loop</code> doesn't maintain a stop source, i.e., when this operation is invoked the work doesn't get cancelled.</li>
<li><code><i>loop</i>.run()</code> to have the current thread execute work items scheduled on <code><i>loop</i></code>. The thread will continue processing work items as long as <code><i>loop</i>.finish()</code> wasn't called or there is work scheduled on <code><i>loop</i></code>.</li>
</ul>
</details>

- `scheduler_tag`
- `schedule_result_t`
- `sender_adaptor_closure`
- `sender_tag`

<details>
<summary><code>constexpr bool sends_stopped&lt;<i>Sndr</i>, <i>Env</i> = env&lt;&gt;&gt;</code></summary>
<a id="sends_stopped"></a>
The Boolean variable <code>sends_stopped&lt;<i>Sndr</i>, <i>Env</i>&gt;</code> is <code>true</code> if the completion signatures of <code><i>Sndr</i></code> when using the environment <code><i>Env</i></code> contain a cancellation signature (<code>set_stopped_t()</code>).
</details>

- `stop_token_of_t`

<details>
<summary><code>tag_of_t&lt;Sndr&gt;</code></summary>
<a id="tag_of_t"></a>
<ul>
   <li>if <code>auto&amp;&amp;[tag, data, children...] = sndr;</code> is well-formed the type <code>decltype(auto(tag))</code>;</li>
   <li>otherwise ill-formed.</li>
</ul>
</details>

- `transform_sender`

<details>
<summary><code>value_types_of_t&lt;<i>Sndr</i>, <i>Env</i> = env&lt;&gt;, <i>Tuple</i> = <i>decayed-tuple</i>, <i>Variant</i> = <i>variant-or-empty</i>&gt;</code></summary>
<a id="value_types_of_t"></a>
The template specialization <code>value_types_of_t&lt;<i>Sndr</i>, <i>Env</i>, <i>Tuple</i>, <i>Variant</i>&gt;</code> gets <code><i>Sndr</i></code> success completion signatures when using the environment <code><i>Env</i></code>. The resulting type is a <code><i>Variant</i></code> of <code><i>Tuple</i></code> elements where each <code><i>Tuple</i></code> represents the argument types of one of the value completion signatures.
</details>

- `with_awaitable_senders`

## Stop Token
- <a id="never_stop_token"></a> `never_stop_token`
- `stop_token`
- `inplace_stop_token`

## Exposition Only

<details>
<summary><code><i>adapt-for-await-completion</i>(<i>s</i>)</code></summary>
<a id="adapt-for-await-completion"></a>
The expression is equivalent to <code>get_await_completion_adaptor(get_env(s))(s)</code> except
that <code><i>s</i></code> is evaluated only once.
</details>

<details>
<summary><code><i>as-except-ptr</i>(err)</code></summary>
<a id="as-except-ptr"></a>
Turns <code>err</code> smartly into an <code>exception_ptr</code>:
<ol>
<li>if <code>same_as&lt;decay_t&lt;decltype(err)&gt;, exception_ptr&gt;</code> ⇒ <code>err</code></li>
<li>else if <code>same_as&lt;decay_t&lt;decltype(err)&gt;, error_code&gt;</code> ⇒ <code>make_exception_ptr(system_error(err))</code></li>
<li>else <code>make_exception_ptr(err)</code></li>
</ol>
</details>

<details>
<summary><code><i>awaitable-sender</i>&lt;Sndr, Promise&gt;</code></summary>
<a id="awaitable-sender"></a>
The concept check <code><i>awaitable-sender</i>&lt;Sndr, Promise&gt;</code> determines
if the <code>Sndr</code> could work with the environment provided by <code>Promise</code>
and if <code>Promise</code> supports a suitable <code>unhandled_stopped()</code> method.
</details>

<details>
<summary><code><i>call-with-default</i>(<i>fn</i>, <i>def</i>, <i>args...</i>)</code></summary>
<a id="call-with-default"></a>

The function <code><i>call-with-default</i>(<i>fn</i>, <i>def</i>, <i>args...</i>)</code> returns

<ol>
<li>the result of <code><i>fn</i>(<i>args...</i>)</code> if this expression is valid,</li>
<li>the result of <code><i>def</i></code> otherwise</li>
</ol>

The <code>noexcept</code> of the function call is what <code>noexcept(<i>result-expr</i>)</code> yields.
</details>

<details>
<summary><code>concept <i>class-type</i>&lt;T&gt;</code></summary>
<a id="class-type"></a>
Determines if the type <code>T</code> is a decayed class type:
<code><i>decays-to</i>&lt;T, T&gt; &amp;&amp; is_class_v&lt;T&gt;</code>
</details>

<details>
<summary><code><i>COMMON-DOMAIN</i>(domains...)</code></summary>
<a id="COMMON-DOMAIN"></a>
The expression <code><i>COMMON-DOMAIN</i>(domains...)</code> is

<ul>
  <li><code>common_type_t&lt;decltype(auto(domains))...&gt;()</code> if this expression is valid</li>
  <li>otherwise, <code>indeterminate_domain&lt;decltype(auto(domains))...&gt;()</code> with duplicates removed from the template arguments</li>
</ul>
</details>

<details>
<summary><code><i>COMPL-DOMAIN</i>&lt;Tag&gt;(sndr, ev...)</code></summary>
<a id="COMPL-DOMAIN"></a>
The expression <code><i>COMPL-DOMAIN</i>&lt;Tag&gt;(sndr, ev...)</code> gets <code>sndr</code>'s completion
domain given the optional environment <code>ev...</code>:

<ul>
  <li><code>get_completion_domain&lt;Tag&gt;(get_env(sndr), ev...)</code> if this expression is well-formed,</li>
  <li><code>indeterminate_domain()</code> otherwise.</li>
</ul>
</details>

<details>
<summary><code>concept <i>completion-signature</i>&lt;Signature&gt;</code></summary>
<a id="completion-signature"></a>
This concept determines if the type <code>Signature</code> is a completion signature, i.e.,
if it has one of these three forms:
<ol>
<li><code>set_value_t(T...)</code></li>
<li><code>set_error_t(T)</code></li>
<li><code>set_stopped_t()</code></li>
</ol>
</details>

<details>
<summary><code><i>connect-awaitable-promise</i></code></summary>
<a id="connect-awaitable-promise"></a>

The class <code><i>connect-awaitable-promise</i></code> is a promise type intended to be used for a task type (<a href="#operation-state-task"><i>operation-state-task</i></a>) which is synthesized for awaiters which are <code><a href="#connect">connect</a></code>ed to a receiver.
</details>

<details>
<summary><code><i>decay-copyable-result-datums</i>(<a href="#completion_signatures"><i>completion-signatures</i></a>)</code></summary>
<a id="decay-copyable-result-datums"></a>

The function <code><i>decay-copyable-result-datums</i>(<a href="#completion_signatures"><i>completion-signatures</i></a>)</code> takes a specialization of <a href="#completion_signatures"><code>completion_signatures</code></a> as argument and throws an exception (making the function invocation a non-`constexpr` one) if any of these argument type <code>T</code> of any signatures isn't constructible from <code>T</code> to <code>decay_t&lt;T&gt;</code>, i.e., an lvalue would need to be copied but can't be copied.
</details>

<details>
<summary><code>concept <i>decays-to</i>&lt;From, To&gt;</code></summary>
<a id="decays-to"></a>
Determines if <code>To</code> is the result of decaying the type <code>From</code>:
<code>same_as&lt;decay_t&lt;From&gt;, To&gt;</code>
</details>

<details>
<summary><code><i>FWD-ENV</i>(env)</code></summary>
<a id="FWD-ENV"></a>
The expression <code><i>FWD-ENV</i>(env)</code> yields a queryable object <code>q</code> supporting only forwardable queries. Let <code>qry</code> be a query object and <code>a...</code> be a possibly empty pack of arguments. Then <code>q.query(qry, a...)</code> is
<ul>
   <li>equivalent to <code>env.query(qry, a...)</code> if <code>forwarding_query(qry)</code> is <code>true</code></li>
   <li>ill-formed if <code>forwarding_query(qry)</code> is <code>false</code></li>
</ul>
</details>

<details>
<summary><code><i>FWD-ENV-T</i>(Env)</code></summary>
<a id="FWD-ENV-T"></a>
The type <code><i>FWD-ENV-T</i>(Env)</code> is <code>decltype(FWD-ENV(declval&lt;Env&gt;()))</code>.
</details>

<details>
<summary><code><i>gather-signatures</i>&lt;<i>Tag</i>, <i>Signatures</i>, <i>Tuple</i>, <i>Variant</i>&gt;</code></summary>
<a id="gather-signatures"></a>
The template specialization <code><i>gather-signatures</i>&lt;<i>Tag</i>, <i>Signatures</i>, <i>Tuple</i>, <i>Variant</i>&gt;</code> represents the completion signatures in the type list <i>Signatures</i> using <code><i>Tag</i></code> (one of <code>set_value_t</code>, <code>set_error_t</code>, or <code>set_stopped_t</code>) as a <code><i>Variant</i></code> of <code><i>Tuple</i></code>s. Each <code><i>Tuple</i></code> has the element types of one of the matching completion signatures.
</details>

<details>
<summary><code>concept <i>has-completions</i>&lt;Rcvr, Completions&gt;</code></summary>
<a id="has-completions"></a>
This concept determines if an object of type <code>Rcvr</code> supports each of the completion signatures in <code>Completions</code>.
</details>

<details>
<summary><code><i>HIDE-SCHED</i>(q)</code></summary>
<a id="HIDE-SCHED"></a>
For a query object <code>tag</code> and arguments <code>a...</code> the
expression <code><i>HIDE-SCHED</i>(q).query(tag, a...)</code> is
<ul>
  <li>ill-formed if <code>decay_t&lt;decltype(tag)&gt;</code> is <code>get_start_scheduler_t</code> or <code>get_domain_t</code></li>
  <li>equivalent to <code>q.query(tag, a...)</code> otherwise</li>
</ul>
</details>

<details>
<summary><code><i>infallible-scheduler</i>&lt;<i>Sched</i>, <i>Env</i>&gt;</code></summary>
<a id="infallible-scheduler"></a>

Determines if <code><i>Sched</i></code> is a scheduler (i.e., <code>scheduler&lt;<i>Sched</i>&gt;</code> is <code>true</code>) and if <code><i>Sched</i></code>'s sender has only a <code>set_value_t()</code> completion signature when used with an environment with an <code>unstoppable_token&lt;Tok&gt;</code> stop token <code>Tok</code>. If the stop token <code>Tok</code> is not <code>unstoppable_token&lt;Tok&gt;</code> the completion signatures can include a <code>set_stopped_t()</code> completion signature in addition to the <code>set_value_t()</code> completion signature.
</details>

<details>
<summary><code><i>is-dependent-sender-helper</i>&lt;<i>Sender</i>&gt;</code></summary>
<a id="is-dependent-sender-helper"></a>

The <code>consteval</code> function template <code><i>is-dependent-sender-helper</i>&lt;<i>Sender</i>&gt;</code> turns a potentially throwing call to <code><a href="#get_completion_signatures">get_completion_signatures</a>&lt;<i>Sender</i>&gt;()</code> into a Boolean constant: if this invocation throws, it returns <code>false</code> otherwise it returns <code>true</code>.

</details>

<details>
<summary><code><i>JOIN-ENV</i>(ev1, ev2)</code></summary>
<a id="JOIN-ENV"></a>
The expression <code><i>JOIN-ENV</i>(ev1, ev2)</code> yields a queryable object <code>env</code> such that for a query <code>qry</code> and a pack of arguments <code>a...</code> the result of the expression <code>env.query(qry, a...)</code> is

<ol>
   <li>equivalent to <code>ev1.query(qry, a...)</code> if this expression is well-formed, otherwise</li>
   <li>equivalent to <code>ev2.query(qry, a...)</code> if this expression is well-formed, otherwise</li>
   <li>ill-formed</li>
</ol>

</details>

<details>
<summary><code><i>make-sender</i>(tag, data = <i>empty</i>{}, child...)</code></summary>
<a id="make-sender"></a>
Creates an object of type <code><i>basic-sender</i>&lt;decltype(tag), decay_t&lt;decltype(data)&gt;, decay_t&lt;decltype(child)&gt;...&gt;</code>
that's direct initialized with the forwarded arguments.
</details>

<details>
<summary><code><i>MAKE-ENV</i>(qry, value)</code></summary>
<a id="MAKE-ENV"></a>
The expression <code><i>MAKE-ENV</i>(qry, value)</code> creates a queryable object <code>env</code> such that for a pack of arguments <code>a...</code> the expression <code>env.query(qry, a...)</code> yields <code>value</code>.
</details>

<details>
<summary><code>constexpr bool <i>MATCHING-SIG</i>&lt;F1, F2&gt;</code></summary>
<a id="MATCHING-SIG"></a>
Determines if the two function signatures <code>F1</code> and <code>F2</code> match:

If <code>same_as&lt;F1, R1(A1...)&gt;</code> and <code>same_as&lt;F2, R2(A2...)&gt;</code> then
<code><i>MATCHING-SIG</i>&lt;F1, F2&gt; == same_as&lt;R1(A1&amp;&amp;...), R2(A2&amp;&amp;...)&gt;</code>.
</details>

<details>
<summary><code>concept <i>movable-value</i>&lt;T&gt;</code></summary>
<a id="movable-value"></a>
Determines if objects of type <code>T</code> are movable, non-array values:
<code>move_constructible&lt;decay_t&lt;T&gt;&gt; &amp;&amp; constructible_from&lt;decay_t&lt;T&gt;, T&gt; &amp;&amp; (!is_array_v&lt;remove_reference_t&lt;T&gt;&gt;)</code>
</details>

<details>
<summary><code><i>not-a-scheduler</i></code></summary>
<a id="not-a-scheduler"></a>

The class <code><i>not-a-scheduler</i></code> is a <a href="#scheduler"><code>scheduler</code></a> without being usable as a scheduler due to the <a href="#scheduler"><code>schedule</code></a> operation returning a <a href="#not-a-sender"><code><i>not-a-sender</i></code></a>. This class is used by sender senders to deal with specific errors.
</details>

<details>
<summary><code><i>not-a-sender</i></code></summary>
<a id="not-a-sender"></a>

The class <code><i>not-a-sender</i></code> is a <a href="#sender"><code>sender</code></a> but with its always throwing <a href="#get_completion_signatures"><code>get_completion_signatures</code></a> it isn't a <a href="#sender_in"><code>sender_in</code></a>. It is used to the result
of <a href="#schedule"><code>schedule</code></a> operation of <a href="#not-a-scheduler"><code><i>not-a-scheduler</i></code></a>.

</details>

<details>
<summary><code><i>operation-state-task</i></code></summary>
<a id="operation-state-task"></a>

The class <code><i>operation-state-task</i></code> provide a <a href="#sender">sender</a> interfrace to an awaitaible: this type gets created to <code>co_await</code> an awaiter, using the type (<a href="#connect-awaitable-promise"><i>connect-awaitable-promise</i></a>) as its promise type.
</details>

<details>
<summary><code><i>overload-set</i>&lt;<i>Fun</i>...&gt;</code></summary>
<a id="overload-set"></a>

The class template <code><i>overload-set</i>&lt;<i>Fun</i>...&gt;</code> turns a set of function objects <code><i>Fun</i>...</code> into a function object whose overload set is made up of the function objects. Only class types are supported: neither function pointers nor member function pointers are supported.

<details>
<summary>Example</summary>

```c++
assert(1 == std::invoke(overload-set{[](auto){ return 1; }, [](int){ return 2; }}, 0l));
assert(2 == std::invoke(overload-set{[](auto){ return 1; }, [](int){ return 2; }}, 0));
```
</details>

</details>

<details>
<summary><code>struct <i>product-type</i>&lt;T...&gt;</code></summary>
<a id="product-type"></a>
The type <code><i>product-type</i>&lt;T...&gt;</code> is a <code>tuple</code>-like type.
Instead of constructors it supports only direct initialization, allowing it to hold
inplace constructed elements. It supports <code>p.get&lt;I&gt;()</code> and <code>p.apply(fun)</code>
member functions.
</details>

<details>
<summary><code><i>query-with-default</i>(tag, env, value)</code></summary>
<a id="query-with-default"></a>
Returns
<ul>
    <li><code>tag(env)</code> if this expression is well-formed</li>
    <li><code>value</code> otherwise</li>
</ul>
</details>

<details>
<summary><code>concept <i>queryable</i>&lt;T&gt;</code></summary>
<a id="queryable"></a>
Determines if objects of type <code>T</code> are queryable:
<code>destructible&lt;T&gt;</code>. The semantic implication is
that using the queryable object behaves as required.
</details>

<details>
<summary><code>concept <i>receiver-of</i>&lt;Rcvr, Signatures&gt;</code></summary>
<a id="receiver-of"></a>
This concept determines if an object of type <code>Rcvr</code> is a receiver (i.e., <code>receiver&lt;Rcvr&gt;</code> is <code>true</code>) and supports each of the completion signatures in <code>Signatures</code>.
</details>

<details>
<summary><code><i>SCHED-ENV</i>(sch)</code></summary>
<a id="SCHED-ENV"></a>
The expression <code><i>SCHED-ENV</i>(sch)</code> yields a queryable <code>o</code> such that
<ul>
  <li>
  <code>get_start_scheduler(o)</code>
  yields <code>sch</code>
  </li>
  <li><code>get_domain(o)</code> is equivalent to <code>sch.query(get_domain)</code></li>
</ul>
</details>

<details>
<summary><code><i>scope-join-t</i></code></summary>
<a id="scope-join-t"></a>
The type <code><i>scope-join-t</i></code> is used with <code><i>basic-sender</i></code>
to create a sender which completes when a counting scope becomes closed and empty.
</details>

<details>
<summary><code><i>scope-state-type</i></code></summary>
<a id="scope-state-type"></a>
The type <code><i>scope-state-type</i></code> is used to represent the state a counting scope is currently in. The values are
<ul>
<li><code><i>unused</i></code></li>
<li><code><i>open</i></code></li>
<li><code><i>open-and-joining</i></code></li>
<li><code><i>closed</i></code></li>
<li><code><i>closed-and-joining</i></code></li>
<li><code><i>unused-and-closed</i></code></li>
<li><code><i>joined</i></code></li>
</ul>
</details>

<details>
<summary><code><i>sender-awaitable</i>&lt;Sndr, Promise&gt;</code></summary>
<a id="sender-awaitable"></a>
The specialization <code><i>sender-awaitable</i>&lt;Sndr, Promise&gt;</code> is an awaiter implemented by getting the result of the <code>Sndr</code> completion.
</details>

<details>
<summary><code>concept <i>sender-for</i>&lt;<i>Sndr</i>, <i>Tag</i>&gt;</code></summary>
<a id="sender-for"></a>

The <code>concept <i>sender-for</i>&lt;<i>Sndr</i>, <i>Tag</i>&gt;</code> if <code><i>Sndr</i></code> uses the tag <code><i>Tag</i></code> (via <code><a href="#tag_of_t">tag_of&lt;</a><i>Sndr</i>&gt;</code>).
</details>

<details>
<summary><code>concept <i>sender-in-of-impl</i>&lt;<i>Sndr</i>, <i>Completion</i>, <i>E</i>...&gt;</code></summary>
<a id="sender-in-of-impl"></a>

The <code>concept <i>sender-in-of-impl</i>&lt;<i>Sndr</i>, <i>Completion</i>, <i>E</i>...&gt;</code> tests whether <code><a href="#sender_in">sender_in</a>&lt;<i>Sndr</i>, <i>E</i>...&gt;</code> is <code>true</code> and <code><i>Sndr</i></code>'s only <a href="#set_value"><code>set_value_t</code></a> completion signature has the signature <code><i>Completion</i></code> when using the environment <code><i>E</i>...</code>.
</details>

<details>
<summary><code>concept <i>sender-in-of</i>&lt;<i>Sndr</i>, <i>E</i>, <i>V</i>...&gt;</code></summary>
<a id="sender-in-of"></a>

The <code>concept <i>sender-in-of</i>&lt;<i>Sndr</i>, <i>E</i>, <i>V</i>...&gt;</code> tests whether <code><a href="#sender_in">sender_in</a>&lt;<i>Sndr</i>, <i>E</i>&gt;</code> is <code>true</code> and <code><i>Sndr</i></code>'s only <a href="#set_value"><code>set_value_t</code></a> completion signature has the signature <a href="#set_value"><code>set_value_t(<i>V</i>...)</code></a> when using the environment <code><i>E</i></code>.

</details>

<details>
<summary><code>concept <i>sender-of</i>&lt;<i>Sndr</i>, <i>V</i>...&gt;</code></summary>
<a id="sender-of"></a>

The <code>concept <i>sender-of</i>&lt;<i>Sndr</i>, <i>V</i>...&gt;</code> tests whether <code><a href="#sender_in">sender_in</a>&lt;<i>Sndr</i>&gt;</code> is <code>true</code> and <code><i>Sndr</i></code>'s only <a href="#set_value"><code>set_value_t</code></a> completion signature has the signature <a href="#set_value"><code>set_value_t(<i>V</i>...)</code></a>.

</details>

<details>
<summary><code>concept <i>simple-allocator</i>&lt;Alloc&gt;</code></summary>
<a id="simple-allocator"></a>

The concept <code><i>simple-allocator</i>&lt;Alloc&gt;</code> determines if
<code>Alloc</code> is a basic allocator. If `alloc` is an object of type
`Alloc`, the following need to be `true`:

<ul>
    <li><code>alloc.allocate(n)</code> has type <code>Alloc::value_type*</code>.</li>
    <li><code>alloc.deallocate(alloc.allocate(n), n)</code> needs to be valid.</li>
    <li>The type <code>Alloc</code> needs to be copy-constructible.</li>
    <li>Two objects of type <code>Alloc</code> need to be equality comparable.</li>
</ul>
</details>

<details>
<summary><code>concept <i>single-sender</i>&lt;Sndr, Env...&gt;</code></summary>
<a id="single-sender"></a>
The test <code><i>single-sender</i>&lt;Sndr, Env...&gt;</code> is <code>true</code> if <code>Sndr</code> has exactly one successful completion signature when using an environment of type <code>Env...</code>.
</details>

<details>
<summary><code><i>single-sender-value-type</i>&lt;Sndr, Env...&gt;</code></summary>
<a id="single-sender-value-type"></a>
The type <code><i>single-sender-value-type</i>&lt;Sndr, Env...&gt;</code> is defined if <code>Sndr</code> has exactly one successful completion signature <code>set_value_t(T...)</code> when using an environment of type <code>Env...</code>. The type is
<ul>
<li><code>T...</code> if <code>1u == sizeof...(T)</code> (i.e., there is one element);</li>
<li><code>void</code> if <code>0u == sizeof...(T)</code> (i.e., there is no element);</li>
<li><code>std::tuple&lt;T...&gt;</code> otherwise.</li>
</ul>
</details>

<details>
<summary><code><i>stop-when</i>(<i>sndr</i>, <i>token</i>)</code></summary>
<a id="stop-when"></a>
</details>

<details>
<summary><code><i>TRY-QUERY</i>(q, tag, a...)</code></summary>
<a id="TRY-QUERY"></a>
Tries to apply the query <code>tag</code> to the queryable object <code>q</code>:
if passing the arguments <code>a...</code> is valid passes these arguments (<code><i>AS-CONST</i>(q).query(tag, a...)</code>), otherwise
queries <code>q</code> for <code>tag</code> without the arguments (<code><i>AS-CONST</i>(q).query(tag)</code>), although the
arguments are evaluated.
</details>

<details>
<summary><code><i>value-signature</i>&lt;<i>A</i>...&gt;</code></summary>
<a id="value-signature"></a>

The type alias <code><i>value-signature</i>&lt;<i>A</i>...&gt;</code> provides the <a href="#set_value"><code>set_value</code></a> signature for the given argument types <code><i>A</i>...</code>, appropriately handling the case where <code><i>A</i></code> is <code><i>cv</i> void</code>.
</details>
<details>
<summary><code>concept <i>valid-completion-for</i>&lt;Signature, Rcvr&gt;</code></summary>
<a id="valid-completion-for"></a>
This concept determines if an object of type <code>Rcvr</code> supports the completion signature <code>Signature</code>.
</details>

<details>
<summary><code>concept <i>valid-specialization</i>&lt;T, Args...&gt;</code></summary>
<a id="valid-specialization"></a>
This concept determines if the class template <code>T</code> can be specialized with arguments <code>Args...</code>, i.e., if <code>T&lt;Args...&gt;</code> is valid.
</details>


<details>
<summary><code>concept <i>simple-allocator</i>&lt;Alloc&gt;</code></summary>

The concept <code><i>simple-allocator</i>&lt;Alloc&gt;</code> determines if
<code>Alloc</code> is a basic allocator. If `alloc` is an object of type
`Alloc`, the following need to be `true`:

<ul>
    <li>`alloc.allocate(n)` has type `Alloc::value_type*`.</li>
    <li>`alloc.deallocate(alloc.allocate(n), n)` needs to be valid.</i>
    <li>The type `Alloc` needs to be copy-constructible.</i>
    <li>Two objects of type `Alloc` need to be equality comparable.</i>
</ul>
</details>
