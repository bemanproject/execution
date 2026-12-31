// include/test/stop_token.hpp -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// ----------------------------------------------------------------------------

#ifndef INCLUDED_TEST_STOP_TOKEN
#define INCLUDED_TEST_STOP_TOKEN

#include <beman/execution/detail/common.hpp>
#include <test/execution.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <concepts>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <optional>
#include <ranges>
#include <thread>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution.detail.immovable;
import beman.execution.detail.stoppable_source;
import beman.execution;
#else
#include <beman/execution/detail/immovable.hpp>
#include <beman/execution/detail/stoppable_source.hpp>
#include <beman/stop_token.hpp>
#endif

// ----------------------------------------------------------------------------

namespace test {
template <::test_std::stoppable_token Token, ::std::invocable Stop>
auto stop_visible(const Token&, Stop) -> void;
template <::test_std::stoppable_token Token, ::std::invocable Stop>
auto stop_callback(const Token&, Stop) -> void;
template <::test_std::stoppable_token Token, ::std::invocable Stop>
auto stop_callback_dtor_deregisters(const Token&, Stop) -> void;
template <::test_std::stoppable_token Token, ::std::invocable Stop>
auto stop_callback_dtor_other_thread(const Token&, Stop) -> void;
template <::test_std::stoppable_token Token, ::std::invocable Stop>
auto stop_callback_dtor_same_thread(Token, Stop) -> void;
template <typename MakeStopSource>
auto stop_callback_concurrent_registration(MakeStopSource) -> void;
template <typename MakeStopSource>
auto stop_callback_dtor_any_position(MakeStopSource) -> void;
template <typename MakeStopSource>
auto stop_callback_dtor_self_with_others(MakeStopSource) -> void;
template <typename MakeStopSource>
auto stop_callback_dtor_other_from_callback(MakeStopSource) -> void;

template <typename MakeStopSource>
auto stop_source(MakeStopSource) -> void;
template <typename MakeStopSource>
auto stop_source_callback_list(MakeStopSource) -> void;
} // namespace test

// ----------------------------------------------------------------------------

template <::test_std::stoppable_token Token, ::std::invocable Stop>
inline auto test::stop_visible(const Token& token, Stop stop) -> void {
    // Plan:
    // - Given a stoppable_token and function to request stop on its associated source.
    // - When setting up a number of copies of the token they all indicate that
    //   stop wasn't requested, yet.
    // - Then requesting stop on the source makes all of them indicating that stop
    //   was requested.
    // Reference: [thread.stoptoken.intro] p3

    std::array<Token, 4> tokens{token, token, token, token};

    auto predicate = [](auto&& t) { return t.stop_requested(); };
    ASSERT((::std::ranges::none_of(tokens, predicate)));
    stop();
    if (token.stop_possible()) {
        ASSERT((::std::ranges::all_of(tokens, predicate)));
    }
}

// ----------------------------------------------------------------------------

template <::test_std::stoppable_token Token, ::std::invocable Stop>
inline auto test::stop_callback(const Token& token, Stop stop) -> void {
    // Plan:
    // - Given a stoppable_token and function to request stop on its associated source.
    // - When registering a callback before and after requesting stop. At that
    // . point the token shall report that stop was required.
    // - Then the callback shall be invoked. The invocation is observed
    //   using a counter in a Data struct. In addition the value of the
    //   token's stop_required value is stored. Verify that each registered
    //   callback is called just once, even if there are additional stop requests.
    // Reference: [thread.stoptoken.intro] p4, [stoptoken.concepts] p2

    struct Data {
        Token         token;
        ::std::size_t count{};
        bool          stop_requested{this->token.stop_requested()};
    };

    struct Callback {
        Data* data;
        explicit Callback(Data* d) : data(d) {}
        auto operator()() {
            ++this->data->count;
            this->data->stop_requested = this->data->token.stop_requested();
        }
    };

    Data data{token};

    ::test_std::stop_callback_for_t<Token, Callback> cb0(token, Callback{&data});
    ASSERT(data.count == 0);
    ASSERT(data.stop_requested == false);
    stop();

    if (token.stop_possible()) {
        ASSERT(data.count == 1);
        ASSERT(data.stop_requested == true);
        stop();
        ASSERT(data.count == 1);

        ::test_std::stop_callback_for_t<Token, Callback> cb1(token, Callback{&data});
        ASSERT(data.count == 2);
        stop();
        ASSERT(data.count == 2);
    }
}

// ----------------------------------------------------------------------------

template <::test_std::stoppable_token Token, ::std::invocable Stop>
auto test::stop_callback_dtor_deregisters(const Token& token, Stop stop) -> void {
    // Plan:
    // - Given a stop token and a function to request stop.
    // - When registering and deregistering a callback (i.e., constructing
    //   and destructing and object).
    // - Then the callback isn't invoked when requesting stop.
    // Reference: [stoptoken.concepts] p3

    struct Callback {
        bool* ptr;
        explicit Callback(bool* p) : ptr(p) {}
        auto operator()() { *this->ptr = true; }
    };

    bool flag{};
    ::std::invoke([token, &flag] {
        ::test_std::stop_callback_for_t<Token, Callback> cb(token, Callback{&flag});
        ASSERT(flag == false);
    });

    stop();
    ASSERT(flag == false);
}

// ----------------------------------------------------------------------------

template <::test_std::stoppable_token Token, ::std::invocable Stop>
inline auto test::stop_callback_dtor_other_thread(const Token& token, Stop stop) -> void {
    // Plan:
    // - Given a stop token and a function to request stop.
    // - When a callback registered with the with a stop token is deregistered
    //   while the callback function is run by a different thread (i.e., another
    //   thread requested stop).
    // - Then the deregistration function shall block until the callback completes.

    // To do the deregistering thread waits on a condition variable which gets notified
    // by the callback function. Once notified the thread destroys the object containing
    // the callback and sets a flag (thread_complete). The callback function sleeps for a bit (yes, I
    // realize that sleeping doesn't constitute a happens-before relationship:
    // suggestions/PRs welcome) before ASSERTing that thread_complete is still false
    // and sets its own flag which is ASSERTed to be true in the other thread.
    // Reference: [stoptoken.concepts] p4

    struct Data {
        ::std::atomic<bool>       thread_complete{};
        ::std::atomic<bool>       dtor_done{};
        ::std::mutex              lock;
        ::std::condition_variable cond;
        bool                      dtor_started{};
    };
    struct Callback {
        Data* data;
        explicit Callback(Data* d) : data(d) {}
        auto operator()() -> void {
            using namespace ::std::chrono_literals;
            {
                ::std::lock_guard guard(this->data->lock);
                this->data->dtor_started = true;
            }
            this->data->cond.notify_one();
            ::std::this_thread::sleep_for(1ms);
            this->data->dtor_done = true;
            ASSERT(this->data->thread_complete == false);
        }
    };

    Data data;

    using CB = ::test_std::stop_callback_for_t<Token, Callback>;
    ::std::unique_ptr<CB> ptr(new CB(token, Callback{&data}));

    ::std::thread thread([&ptr, &data] {
        {
            std::unique_lock guard(data.lock);
            data.cond.wait(guard, [&data] { return data.dtor_started; });
        }

        ptr.reset();
        ASSERT(data.dtor_done);
        data.thread_complete = true;
    });

    stop();

    thread.join();
}

// ----------------------------------------------------------------------------

template <::test_std::stoppable_token Token, ::std::invocable Stop>
inline auto test::stop_callback_dtor_same_thread(Token token, Stop stop) -> void {
    // Plan:
    // - Given a stop token and a function to request stop.
    // - When registering a callback and destroying/deregistering the object
    //   from within the same thread.
    // - Then the deregistration does not block.
    // Reference: [stoptoken.concepts] p4
    struct Base {
        Base()                               = default;
        Base(Base&&)                         = default;
        Base(const Base&)                    = default;
        virtual ~Base()                      = default;
        auto operator=(Base&&) -> Base&      = default;
        auto operator=(const Base&) -> Base& = default;
    };
    struct Callback {
        ::std::unique_ptr<Base>* self;
        explicit Callback(::std::unique_ptr<Base>* s) : self(s) {}
        auto operator()() { this->self->reset(); }
    };
    struct Object : Base {
        ::test_std::stop_callback_for_t<Token, Callback> cb;
        Object(Token token, ::std::unique_ptr<Base>* self) : cb(std::move(token), Callback{self}) {}
    };
    ::std::unique_ptr<Base> ptr;
    ptr.reset(new Object(std::move(token), &ptr));

    ::std::atomic<bool> done{};
    ::std::thread       thread([&done] {
        using namespace ::std::chrono_literals;
        ::std::this_thread::sleep_for(10ms);
        ASSERT(done);
    });

    stop();
    done = true;
    thread.join();
}

// ----------------------------------------------------------------------------

template <typename MakeStopSource>
inline auto test::stop_callback_concurrent_registration(MakeStopSource factory) -> void {
    // Plan:
    // - Given a factory function to create a stoppable-source.
    // - When repeatedly registering a callback while another thread
    //   concurrently requests stop.
    // - Then the callback is invoked exactly once every time: either it is
    //   registered before the stop request and invoked by the stop request,
    //   or the registration observes the stop request and invokes it.
    // Reference: [stoptoken.concepts] p2
    using Source = decltype(factory());
    using Token  = decltype(factory().get_token());
    struct Callback {
        int* calls;
        auto operator()() { ++*this->calls; }
    };

    constexpr int          rounds{10'000};
    ::std::atomic<Source*> pending{};
    ::std::thread          stopper([&] {
        for (int i{}; i != rounds; ++i) {
            Source* source{};
            while (!(source = pending.load(::std::memory_order_acquire))) {
                ::std::this_thread::yield();
            }
            source->request_stop();
            pending.store(nullptr, ::std::memory_order_release);
        }
    });

    for (int i{}; i != rounds; ++i) {
        auto current{factory()};
        int  calls{};
        pending.store(&current, ::std::memory_order_release);
        ::test_std::stop_callback_for_t<Token, Callback> cb(current.get_token(), Callback{&calls});
        while (pending.load(::std::memory_order_acquire)) {
            ::std::this_thread::yield();
        }
        ASSERT(calls == 1);
    }
    stopper.join();
}

// ----------------------------------------------------------------------------

template <typename MakeStopSource>
inline auto test::stop_callback_dtor_any_position(MakeStopSource factory) -> void {
    // Plan:
    // - Given a factory function to create a stoppable-source.
    // - When registering three callbacks and destroying one of them, in turn
    //   the first, the second, and the third one registered.
    // - Then requesting stop invokes each of the remaining callbacks once and
    //   doesn't invoke the destroyed one.
    // Reference: [stoptoken.concepts] p3
    using Token = decltype(factory().get_token());
    struct Callback {
        int* calls;
        auto operator()() { ++*this->calls; }
    };
    using CB = ::test_std::stop_callback_for_t<Token, Callback>;

    for (::std::size_t victim{}; victim != 3u; ++victim) {
        auto                                 source{factory()};
        ::std::array<int, 3>                 calls{};
        ::std::array<::std::optional<CB>, 3> callbacks;
        for (::std::size_t i{}; i != callbacks.size(); ++i) {
            callbacks[i].emplace(source.get_token(), Callback{&calls[i]});
        }
        callbacks[victim].reset();
        source.request_stop();
        for (::std::size_t i{}; i != calls.size(); ++i) {
            ASSERT(calls[i] == (i == victim ? 0 : 1));
        }
    }
}

// ----------------------------------------------------------------------------

template <typename MakeStopSource>
inline auto test::stop_callback_dtor_self_with_others(MakeStopSource factory) -> void {
    // Plan:
    // - Given a factory function to create a stoppable-source.
    // - When registering a callback and then a callback which destroys
    //   itself when it is invoked.
    // - Then requesting stop returns and invokes the other callback once.
    // Reference: [stoptoken.concepts] p4
    using Token = decltype(factory().get_token());
    using CB    = ::test_std::stop_callback_for_t<Token, ::std::function<void()>>;

    auto                source{factory()};
    int                 calls{};
    CB                  other(source.get_token(), [&calls] { ++calls; });
    ::std::optional<CB> self;
    self.emplace(source.get_token(), [&self] { self.reset(); });
    source.request_stop();
    ASSERT(calls == 1);
    ASSERT(not self);
}

// ----------------------------------------------------------------------------

template <typename MakeStopSource>
inline auto test::stop_callback_dtor_other_from_callback(MakeStopSource factory) -> void {
    // Plan:
    // - Given a factory function to create a stoppable-source.
    // - When a callback destroys another callback registered with the same
    //   source, with the destroyed callback registered both before and after
    //   the destroying one, so that it gets destroyed before it runs in at
    //   least one of the cases.
    // - Then requesting stop returns and the destroyed callback is invoked at
    //   most once.
    // Reference: [stoptoken.concepts] p4
    using Token = decltype(factory().get_token());
    using CB    = ::test_std::stop_callback_for_t<Token, ::std::function<void()>>;

    for (bool victim_first : {true, false}) {
        auto                source{factory()};
        int                 calls{};
        ::std::optional<CB> victim;
        ::std::optional<CB> killer;
        auto                register_victim = [&] { victim.emplace(source.get_token(), [&calls] { ++calls; }); };
        if (victim_first) {
            register_victim();
        }
        killer.emplace(source.get_token(), [&victim] { victim.reset(); });
        if (not victim_first) {
            register_victim();
        }
        source.request_stop();
        ASSERT(calls <= 1);
        ASSERT(not victim);
    }
}

// ----------------------------------------------------------------------------

template <typename MakeStopSource>
inline auto test::stop_source(MakeStopSource factory) -> void {
    // Plan:
    // - Given a factory function create a stoppable-source.
    // - Verify what the relevant concepts hold.
    // - Run tests confirming the common requirements (see the called
    //   test functions for their respective plans).
    using Source = decltype(factory());
    static_assert(::test_detail::stoppable_source<Source>);
    static_assert(::test_std::stoppable_token<decltype(factory().get_token())>);

    {
        auto source{factory()};
        ::test::stop_visible(source.get_token(), [&source] { source.request_stop(); });
    }
    {
        auto source{factory()};
        ::test::stop_callback(source.get_token(), [&source] { source.request_stop(); });
    }
    {
        auto source{factory()};
        ::test::stop_callback_dtor_deregisters(source.get_token(), [&source] { source.request_stop(); });
    }
    {
        auto source{factory()};
        ::test::stop_callback_dtor_other_thread(source.get_token(), [&source] { source.request_stop(); });
    }
    {
        auto source{factory()};
        ::test::stop_callback_dtor_same_thread(source.get_token(), [&source] { source.request_stop(); });
    }
    ::test::stop_callback_concurrent_registration(factory);
}

// ----------------------------------------------------------------------------

template <typename MakeStopSource>
inline auto test::stop_source_callback_list(MakeStopSource factory) -> void {
    // Plan:
    // - Given a factory function to create a stoppable-source which can hold
    //   any number of callbacks.
    // - Run tests destroying callbacks while other callbacks are registered
    //   (see the called test functions for their respective plans).
    // - A watchdog fails the test if they don't complete, as the failures
    //   these tests look for are hangs.
    using namespace ::std::chrono_literals;
    ::std::mutex              lock;
    ::std::condition_variable cond;
    bool                      done{};
    ::std::thread             watchdog([&] {
        ::std::unique_lock guard(lock);
        ASSERT(cond.wait_for(guard, 10s, [&done] { return done; }));
    });

    ::test::stop_callback_dtor_any_position(factory);
    ::test::stop_callback_dtor_self_with_others(factory);
    ::test::stop_callback_dtor_other_from_callback(factory);

    {
        ::std::lock_guard guard(lock);
        done = true;
    }
    cond.notify_one();
    watchdog.join();
}

// ----------------------------------------------------------------------------

#endif // INCLUDED_TEST_STOP_TOKEN
