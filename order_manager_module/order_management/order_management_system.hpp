
#pragma once

#include "common/common.hpp"
#include "common/worker.hpp"

#include "execution/model/execution_command.hpp"
#include "execution/model/execution_event.hpp"

#include "order_management/model/order.hpp"
#include "position/position_manager.hpp"
#include "risk/risk_manager.hpp"
#include "metrics/metrics_collector.hpp"
#include "logging/logger.hpp"
#include "config/config.hpp"
#include "strategy/model/strategy_event.hpp"

#include <map>
#include <variant>

namespace trading::tests
{
    class TestOrderManagementSystem;
}

namespace trading::order_management
{


    using StrategyOrderCommand = std::variant<
        OrderRequest,
        OrderCancelRequest,
        OrderReplaceRequest,
        OrderCancelAllRequest,
        OrderMassReplaceRequest
    >;

    using execution::ExecutionResult;

    class OrderManagementSystem final : public common::Worker<OrderManagementSystem>
    {
        friend class trading::tests::TestOrderManagementSystem;

    public:
        OrderManagementSystem(const config::Config& config,
                              common::CVQueue<order_management::StrategyOrderCommand>& strategyOrderCmdQueue,
                              common::CVQueue<execution::ExecutionResult>& executionResultQueue,
                              common::CVQueue<execution::ExecutionCommand>& executionCommandQueue,
                              common::CVQueue<strategy::StrategyEvent>& strategyEventsQueue);

        ~OrderManagementSystem();

        OrderManagementSystem(const OrderManagementSystem&) = delete;
        OrderManagementSystem& operator=(const OrderManagementSystem&) = delete;

        OrderManagementSystem(OrderManagementSystem&&) = delete;
        OrderManagementSystem& operator=(OrderManagementSystem&&) = delete;

        void run();

        void stop() noexcept;

    private:
        void process(const StrategyOrderCommand& event);
        void process(const ExecutionResult& executionResult);

        void process(const OrderRequest& request);
        void process(const OrderCancelRequest& request);
        void process(const OrderReplaceRequest& request);
        void process(const OrderCancelAllRequest& request);
        void process(const OrderMassReplaceRequest& request);

        void process(const execution::ExecutionReport& report);
        void process(const execution::OrderSubmissionEvent& event);
        void process(const execution::OrderCancellationEvent& event);
        void process(const execution::OrderReplacementEvent& event);

        void cancelOrder(Order& order);

        void publishExecutionCommand(const execution::ExecutionCommand &command) const;
        void publishStrategyEvent(strategy::StrategyEvent event) const;
        void publishOrderEvent(const Order& order) const;

        [[nodiscard]]
        OrderId nextOrderId() noexcept;

        [[nodiscard]]
        static bool isValid(const OrderRequest& request) noexcept;

        [[nodiscard]]
        static bool isOpen(const Order& order) noexcept;

        [[nodiscard]]
        static bool isTerminal(OrderStatus status) noexcept;

        [[nodiscard]]
        static OrderStatus statusAfterCancelRejection(const Order& order) noexcept;

        [[nodiscard]]
        static OrderStatus statusAfterReplaceRejection(const Order& order) noexcept;

    private:
        risk::RiskManager riskManager;
        position::PositionManager positionManager;

        common::CVQueue<StrategyOrderCommand>& strategyOmsQueue;
        common::CVQueue<ExecutionResult>& executionResultQueue;
        common::CVQueue<execution::ExecutionCommand>& executionCommandQueue;
        common::CVQueue<strategy::StrategyEvent>& strategyEventsQueue;

        const size_t strategyBatchSize;
        const size_t executionBatchSize;

        std::map<OrderId, Order> orders;
        OrderId nextOrderIdValue { 1 };

        std::shared_ptr<logging::ILogger> logger;

        static inline thread_local metrics::Metrics& metrics = metrics::MetricsCollector::getCollector().getThreadLocalMetrics();
    };
}