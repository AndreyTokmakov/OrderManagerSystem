/**============================================================================
Name        : condition_variable_queue.hpp
Created on  : 25.08.2026
Author      : Andrei Tokmakov
Description : Mutex and condition-variable based Queue implementation.
============================================================================**/

#pragma once

#include "queue.hpp"

#include <condition_variable>
#include <deque>
#include <mutex>
#include <utility>

namespace trading::concurrency
{
    template<typename T>
    class ConditionVariableQueue final : public Queue<T>
    {
    public:
        void push(T value) override
        {
            {
                std::lock_guard lock { mutex };
                if (closed)
                    return;
                values.push_back(std::move(value));
            }
            condition.notify_one();
        }

        [[nodiscard]]
        bool tryPop(T& value) override
        {
            std::lock_guard lock { mutex };

            if (values.empty())
                return false;

            value = std::move(values.front());
            values.pop_front();

            return true;
        }

        [[nodiscard]]
        bool waitPop(T& value) override
        {
            std::unique_lock lock { mutex };
            condition.wait(lock, [this] {
                return closed || !values.empty();
            });

            if (values.empty())
                return false;

            value = std::move(values.front());
            values.pop_front();

            return true;
        }

        [[nodiscard]]
        bool waitPop(T& value, std::chrono::milliseconds timeout) override
        {
            std::unique_lock lock { mutex };

            if (!condition.wait_for(lock, timeout, [this] {
                return closed || !values.empty();
            })) {
                return false;
            }

            if (values.empty()) {
                return false;
            }

            value = std::move(values.front());
            values.pop_front();

            return true;
        }

        void close() noexcept override
        {
            {
                std::lock_guard lock { mutex };
                closed = true;
            }
            condition.notify_all();
        }

        [[nodiscard]]
        bool isClosed() const noexcept override
        {
            std::lock_guard lock { mutex };
            return closed;
        }

        [[nodiscard]]
        bool empty()const noexcept override
        {
            std::lock_guard lock { mutex };
            return values.empty();
        }
    private:
        mutable std::mutex mutex;
        std::condition_variable condition;
        std::deque<T> values;
        bool closed { false };
    };
}
