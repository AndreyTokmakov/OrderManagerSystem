/**============================================================================
Name        : mock_order_gateway.hpp
Created on  : 30.11.2026
Author      : Andrei Tokmakov
Description : mock_order_gateway.hpp
============================================================================**/

#pragma once

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>
#include <unordered_map>

#include "order_management/interfaces/order_gateway.hpp"
#include "network/network_runtime.hpp"

namespace trading::exchanges::mock_order_gateway
{
    using order_management::OrderSubmissionResult;
    using order_management::OrderCancellationResult;
    using order_management::OrderReplacementResult;
    using order_management::ErrorCode;
    using order_management::OrderGatewayError;
    using order_management::Order;

    using OrderResponse = order_management::OrderResponse;
    using CancelResponse = order_management::CancelResponse;
    using ReplaceResponse = order_management::ReplaceResponse;

    struct MockOrderGateway final : public order_management::IOrderGateway
    {
        MockOrderGateway();
        ~MockOrderGateway() override;

        MockOrderGateway(const MockOrderGateway&) = delete;
        MockOrderGateway& operator=(const MockOrderGateway&) = delete;

        MockOrderGateway(MockOrderGateway&&) = delete;
        MockOrderGateway& operator=(MockOrderGateway&&) = delete;

        void send(const Order& order) override;
        void cancel(ExchangeOrderId exchangeOrderId) override;

        void sendAsync(const Order& order, OrderHandler handler) override;
        void cancelAsync(ExchangeOrderId exchangeOrderId, CancelHandler handler) override;
        void replaceAsync(const Order& order, ReplaceHandler handler) override;

        [[nodiscard]]
        std::optional<Order> getOrder(ExchangeOrderId exchangeOrderId) const;

        [[nodiscard]]
        std::size_t getOrderCount() const;

    private:
        using Task = std::function<void()>;

        void enqueue(Task task);
        void run();

        [[nodiscard]]
        OrderResponse submit(const Order& order);

        [[nodiscard]]
        CancelResponse cancelOrder(ExchangeOrderId exchangeOrderId);

        [[nodiscard]]
        ReplaceResponse replaceOrder(const Order& order);

    private:
        static constexpr std::chrono::milliseconds ExecutionDelay { 10 };

        mutable std::mutex mutex;
        std::condition_variable condition;

        ExchangeOrderId nextExchangeOrderId { 1 };
        std::unordered_map<ExchangeOrderId, Order> orders;

        std::queue<Task> tasks;
        bool stopping { false };
        std::thread worker;
    };

}
