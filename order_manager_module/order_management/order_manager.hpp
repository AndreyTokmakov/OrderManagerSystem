/**============================================================================
Name        : order_manager.hpp
Created on  : 16.08.2026
Author      : Andrei Tokmakov
============================================================================**/

#pragma once

#include <expected>
#include <map>

#include "model/order.hpp"
#include "interfaces/order_gateway.hpp"
#include "risk/risk_manager.hpp"
#include "position/position_manager.hpp"
#include "metrics/metrics_collector.hpp"
#include "logging/logger.hpp"

namespace trading::order_management
{
    enum class OrderCreationError: uint8_t
    {
        RiskRejected,
        InvalidRequest
    };

    enum class OrderCancelError: uint8_t
    {
        InvalidOrderId,
        RejectedByExchange,
    };

    using OrderCreationResult = std::expected<OrderId, OrderCreationError>;
    using OrderCancelResult = std::expected<OrderId, OrderCancelError>;

    class OrderManager
    {
    public:
        OrderManager(risk::RiskManager& riskManager,
                     position::PositionManager& positionManager,
                     IOrderGateway& gateway) noexcept;

        [[nodiscard]]
        OrderCreationResult createOrder(const OrderRequest& request);

        [[nodiscard]]
        OrderCancelResult cancelOrder(const OrderCancelRequest& cancelRequest);

        [[nodiscard]]
        bool applyExecution(const execution::ExecutionReport& report);

        [[nodiscard]]
        const Order* find(OrderId orderId) const noexcept;

        [[nodiscard]]
        bool cancel(OrderId orderId);

    private:

        void onOrderCreated(const OrderResponse &response);
        void onOrderCanceled(OrderId clientOrderId, const CancelResponse &cancelResponse);

    private:

        risk::RiskManager& riskManager;
        position::PositionManager& positionManager;
        IOrderGateway& gateway;

        std::shared_ptr<logging::ILogger> logger;
        static inline thread_local metrics::Metrics& metrics  = metrics::MetricsCollector::getCollector().getThreadLocalMetrics();

        std::map<OrderId, Order> orders;
        OrderId nextOrderId { 1 };
    };
}