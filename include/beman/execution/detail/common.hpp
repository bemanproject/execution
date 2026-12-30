// include/beman/execution/detail/common.hpp                        -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_BEMAN_EXECUTION_DETAIL_COMMON
#define INCLUDED_BEMAN_EXECUTION_DETAIL_COMMON

// ----------------------------------------------------------------------------

#if defined(disabled__cpp_deleted_function)
#define BEMAN_EXECUTION_DELETE(msg) delete (msg)
#else
#define BEMAN_EXECUTION_DELETE(msg) delete
#endif
#if defined(__GNUC__) && !defined(__clang__)
#define BEMAN_SPECIALIZE_EXPORT
#else
#define BEMAN_SPECIALIZE_EXPORT template <>
#endif

#ifndef BEMAN_EXECUTION_WITH_DEFAULT_PARALLEL_SCHEDULER_BACKEND
#define BEMAN_EXECUTION_WITH_DEFAULT_PARALLEL_SCHEDULER_BACKEND 1
#endif

#if __has_cpp_attribute(msvc::no_unique_address)
#define BEMAN_EXECUTION_NO_UNIQUE_ADDRESS msvc::no_unique_address
#else
#define BEMAN_EXECUTION_NO_UNIQUE_ADDRESS no_unique_address
#endif

#ifdef __cpp_exceptions
#define BEMAN_EXECUTION_TRY try
#define BEMAN_EXECUTION_CATCH(e) catch (e)
#define BEMAN_EXECUTION_FUNCTION_TRY try
#define BEMAN_EXECUTION_FUNCTION_CATCH(b) catch b
#define BEMAN_EXECUTION_THROW(...) throw __VA_ARGS__
#define BEMAN_EXECUTION_RETHROW(ep) ::std::rethrow_exception(ep)
#else
#define BEMAN_EXECUTION_TRY if constexpr (true)
#define BEMAN_EXECUTION_CATCH(e) else
#define BEMAN_EXECUTION_FUNCTION_TRY
#define BEMAN_EXECUTION_FUNCTION_CATCH(b)
#define BEMAN_EXECUTION_THROW(...) ::std::terminate()
#define BEMAN_EXECUTION_RETHROW(ep) ::std::terminate()
#endif

#if defined(__cpp_exceptions) && defined(__cpp_constexpr_exceptions) && 202411L <= __cpp_constexpr_exceptions
#define BEMAN_EXECUTION_HAS_CONSTEXPR_EXCEPTIONS 1
#endif

#define BEMAN_EXECUTION_TRY_EVAL(rcvr, expr)                                                    \
    do {                                                                                        \
        BEMAN_EXECUTION_TRY { (expr); }                                                         \
        BEMAN_EXECUTION_CATCH(...) {                                                            \
            if constexpr (!noexcept((expr))) {                                                  \
                ::beman::execution::set_error(::std::move((rcvr)), ::std::current_exception()); \
            }                                                                                   \
        }                                                                                       \
    } while (false)

// ----------------------------------------------------------------------------
/*!
 * \mainpage Asynchronous Operation Support
 *
 * This project implements the C++ support for asynchronous operations,
 * knows as _sender/receiver_ or `std::execution`.
 *
 * There are a few ingredients to using `std::execution`:
 *
 * - Sender algorithms to composes work into an asynchronous workflow.
 * - Something holding and starting senders like `sync_wait()`
 *   or `counting_scope`.
 * - A coroutine binding like `task` to make sender composition
 *   easier for typical use cases.
 * - Some tools like a sender-aware `concurrent_queue`.
 * - Senders describing some asynchronous work. Sadly, there are
 *   currently no such senders are proposed.
 */

/*!
 * \namespace beman
 * \brief Namespace for Beman projects http://github.com/bemanproject/beman
 * \headerfile beman/execution.hpp <beman/execution.hpp>
 */
namespace beman {
/*!
 * \namespace beman::execution
 * \brief Namespace for asynchronous operations and their vocabulary.
 *
 * \details
 * The beman::execution namespace contains various components for
 * accessing asynchronous operations.
 *
 * \headerfile beman/execution.hpp <beman/execution.hpp>
 */
namespace execution {

/*!
 * \namespace beman::execution::detail
 * \brief Namespace for implementation details related to beman::execution
 * \internal
 */
namespace detail {

/*!
 * \namespace beman::execution::detail::pipeable
 * \brief Namespace for ADL isolation of sender adaptor closure pipe operators.
 *
 * \details
 * The operator| overloads for sender adaptor closures are placed in this
 * namespace so they are only found via argument-dependent lookup when one
 * of the arguments derives from sender_adaptor_closure.
 * \internal
 */
namespace pipeable {}
} // namespace detail
} // namespace execution
} // namespace beman

// ----------------------------------------------------------------------------

#endif // INCLUDED_BEMAN_EXECUTION_DETAIL_COMMON
