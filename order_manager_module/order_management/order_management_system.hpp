#pragma once

#include "common/common.hpp"

#include "execution/model/execution_report.hpp"
#include "order_management/interfaces/order_gateway.hpp"
#include "order_management/model/gateway_event.hpp"
#include "order_management/model/order.hpp"
#include "position/position_manager.hpp"
#include "risk/risk_manager.hpp"
#include "metrics/metrics_collector.hpp"
#include "logging/logger.hpp"
#include "config/config.hpp"
#include "exchanges/exchange_factory.hpp"
#include "strategy/model/strategy_event.hpp"

#include <map>
#include <memory>
#include <variant>

namespace trading::order_management
{
    using OmsEvent = std::variant<
        OrderRequest,
        OrderCancelRequest,
        OrderReplaceRequest,
        OrderCancelAllRequest,
        OrderMassReplaceRequest,
        execution::ExecutionReport,
        GatewayEvent
    >;

    class OrderManagementSystem final : public common::Worker<OrderManagementSystem>
    {
    public:
        OrderManagementSystem(const config::Config& config,
                              common::CVQueue<OmsEvent>& omsEventsQueue,
                              common::CVQueue<strategy::StrategyEvent>& strategyEventsQueue,
                              const exchanges::IExchangeFactory& exchangeFactory) noexcept;

        ~OrderManagementSystem();

        OrderManagementSystem(const OrderManagementSystem&) = delete;
        OrderManagementSystem& operator=(const OrderManagementSystem&) = delete;

        OrderManagementSystem(OrderManagementSystem&&) = delete;
        OrderManagementSystem& operator=(OrderManagementSystem&&) = delete;

        void publish(OmsEvent event) const;

        void run();

        void stop() noexcept;

    private:
        void process(const OmsEvent& event);

        void process(const OrderRequest& request);
        void process(const OrderCancelRequest& request);
        void process(const OrderReplaceRequest& request);
        void process(const OrderCancelAllRequest& request);
        void process(const OrderMassReplaceRequest& request);
        void process(const execution::ExecutionReport& report);
        void process(const GatewayEvent& event);

        void process(const GatewayOrderSubmissionResult& result);
        void process(const GatewayOrderCancellationResult& result);
        void process(const GatewayOrderReplacementResult& result);

        void cancelOrder(Order& order);

        void publishStrategyEvent(strategy::StrategyEvent event) const;
        void publishOrderEvent(const Order& order) const;

        [[nodiscard]]
        OrderId nextOrderId() noexcept;

        [[nodiscard]]
        static bool isValid(const OrderRequest& request) noexcept;

        [[nodiscard]]
        static bool isOpen(const Order& order) noexcept;

        [[nodiscard]]
        static OrderStatus statusAfterCancelRejection(const Order& order) noexcept;

        [[nodiscard]]
        static OrderStatus statusAfterReplaceRejection(const Order& order) noexcept;

    private:
        risk::RiskManager riskManager;
        position::PositionManager positionManager;

        common::CVQueue<OmsEvent>& omsEventsQueue;
        common::CVQueue<strategy::StrategyEvent>& strategyEventsQueue;

        std::unique_ptr<IOrderGateway> orderGateway;

        std::map<OrderId, Order> orders;
        OrderId nextOrderIdValue { 1 };

        std::shared_ptr<logging::ILogger> logger;
        static inline thread_local metrics::Metrics& metrics  = metrics::MetricsCollector::getCollector().getThreadLocalMetrics();
    };
}