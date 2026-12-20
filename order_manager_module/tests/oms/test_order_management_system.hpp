/**============================================================================
Name        : test_order_management_system.hpp
Created on  : 10.12.2026
Author      : Andrei Tokmakov
============================================================================**/

#pragma once

#include "order_management/order_management_system.hpp"

namespace trading::tests
{
    class TestOrderManagementSystem
    {
    public:
        explicit TestOrderManagementSystem(order_management::OrderManagementSystem& oms) noexcept :
            oms { oms }
        {
        }

        [[nodiscard]]
        const order_management::Order* findOrder(const OrderId orderId) const noexcept
        {
            const auto iterator = oms.orders.find(orderId);
            if (iterator == oms.orders.end()) {
                return nullptr;
            }

            return &iterator->second;
        }

        [[nodiscard]]
        std::size_t orderCount() const noexcept
        {
            return oms.orders.size();
        }

        [[nodiscard]]
        OrderId nextOrderId() const noexcept
        {
            return oms.nextOrderIdValue;
        }

        [[nodiscard]]
        bool isOrderOpen(const OrderId orderId) const noexcept
        {
            const order_management::Order* order = findOrder(orderId);
            return order != nullptr && order_management::OrderManagementSystem::isOpen(*order);
        }

        [[nodiscard]]
        const position::Position* findPosition(const InstrumentId instrument) const noexcept
        {
            return oms.positionManager.find(instrument);
        }

        void processStrategyCommand(const order_management::StrategyOrderCommand& command) const
        {
            oms.process(command);
        }

        void processExecutionResult(const execution::ExecutionResult& result) const
        {
            oms.process(result);
        }

    private:
        order_management::OrderManagementSystem& oms;
    };
}