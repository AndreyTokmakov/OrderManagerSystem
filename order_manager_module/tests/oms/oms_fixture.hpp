/**============================================================================
Name        : oms_fixture.hpp
Created on  : 10.12.2026
Author      : Andrei Tokmakov
Description : OMS test fixture
============================================================================**/

#pragma once

#include "order_management/order_management_system.hpp"
#include "test_order_management_system.hpp"

#include <chrono>
#include <stdexcept>
#include <thread>
#include <utility>

namespace trading::tests
{
    class OmsFixture
    {
    public:
        using Timeout = std::chrono::milliseconds;

        OmsFixture() : OmsFixture(config::Config {}) {
        }

        explicit OmsFixture(const config::Config& cfg) :
            config { cfg },
            oms {
                config,
                strategyOrderCmdQueue,
                executionResultQueue,
                executionCommandQueue,
                strategyEventsQueue
            },
            accessor { oms }
        {
            oms.start();
        }

        ~OmsFixture()
        {
            finish();
        }

        OmsFixture(const OmsFixture&) = delete;
        OmsFixture& operator=(const OmsFixture&) = delete;

        void sendStrategyCommand(const order_management::StrategyOrderCommand& command)
        {
            strategyOrderCmdQueue.push(command);
        }

        void sendExecutionResult(execution::ExecutionResult result)
        {
            executionResultQueue.push(std::move(result));
        }

        [[nodiscard]]
        strategy::StrategyEvent popStrategyEvent()
        {
            strategy::StrategyEvent event {};

            if (!waitForPop(strategyEventsQueue, event, Timeout { 1000 })) {
                throw std::runtime_error { "Expected StrategyEvent was not published" };
            }

            return event;
        }

        [[nodiscard]]
        execution::ExecutionCommand popExecutionCommand()
        {
            execution::ExecutionCommand command {};

            if (!waitForPop(executionCommandQueue, command, Timeout { 1000 })) {
                throw std::runtime_error { "Expected ExecutionCommand was not published" };
            }

            return command;
        }

        [[nodiscard]]
        bool hasExecutionCommand() const noexcept
        {
            return !executionCommandQueue.empty();
        }

        [[nodiscard]]
        bool hasStrategyEvent() const noexcept
        {
            return !strategyEventsQueue.empty();
        }

        void stop()
        {
            finish();
        }

        void finish()
        {
            if (stopped) {
                return;
            }

            strategyOrderCmdQueue.close();
            executionResultQueue.close();

            oms.stop();

            stopped = true;
        }

        [[nodiscard]]
        const order_management::Order* findOrder(const OrderId orderId) const
        {
            return accessor.findOrder(orderId);
        }

        [[nodiscard]]
        const position::Position* findPosition(const InstrumentId instrument) const
        {
            return accessor.findPosition(instrument);
        }

        [[nodiscard]]
        std::size_t orderCount() const
        {
            return accessor.orderCount();
        }

        [[nodiscard]]
        OrderId nextOrderId() const
        {
            return accessor.nextOrderId();
        }

        [[nodiscard]]
        bool isOrderOpen(const OrderId orderId) const
        {
            return accessor.isOrderOpen(orderId);
        }

    private:
        template<typename Queue, typename T>
        [[nodiscard]]
        static bool waitForPop(Queue& queue, T& value, const Timeout timeout)
        {
            const auto deadline = std::chrono::steady_clock::now() + timeout;

            do {
                if (queue.tryPop(value)) {
                    return true;
                }

                std::this_thread::yield();
            } while (std::chrono::steady_clock::now() < deadline);

            return queue.tryPop(value);
        }

        config::Config config {};

        common::CVQueue<order_management::StrategyOrderCommand> strategyOrderCmdQueue {};
        common::CVQueue<execution::ExecutionResult> executionResultQueue {};
        common::CVQueue<execution::ExecutionCommand> executionCommandQueue {};
        common::CVQueue<strategy::StrategyEvent> strategyEventsQueue {};

        order_management::OrderManagementSystem oms;
        TestOrderManagementSystem accessor;

        bool stopped {};
    };
}