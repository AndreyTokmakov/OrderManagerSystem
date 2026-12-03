/**============================================================================
Name        : queue.hpp
Created on  : 25.08.2026
Author      : Andrei Tokmakov
Description : Queue abstraction used for inter-thread communication.
============================================================================**/

#pragma once

#include <chrono>

namespace trading::concurrency
{
    template<typename T>
    class Queue
    {
    public:
        virtual ~Queue() = default;

        virtual void push(T value) = 0;

        [[nodiscard]]
        virtual bool tryPop(T& value) = 0;

        [[nodiscard]]
        virtual bool waitPop(T& value) = 0;

        [[nodiscard]]
        virtual bool waitPop(T& value, std::chrono::milliseconds timeout) = 0;

        [[nodiscard]]
        virtual bool empty()const noexcept = 0;

        virtual void close() noexcept = 0;

        [[nodiscard]]
        virtual bool isClosed() const noexcept = 0;
    };
}
