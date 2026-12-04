#include "order_management_system.hpp"

#include <ranges>
#include <tuple>
#include <utility>

#include "logging/logger_factory.hpp"

namespace trading::order_management
{
    OrderManagementSystem::OrderManagementSystem(const config::Config& config,
                                                 common::CVQueue<OmsEvent>& omsEventsQueue,
                                                 common::CVQueue<strategy::StrategyEvent>& strategyEventsQueue,
                                                 const exchanges::IExchangeFactory& exchangeFactory) noexcept :
        riskManager {},
        positionManager{},
        omsEventsQueue { omsEventsQueue },
        strategyEventsQueue { strategyEventsQueue },
        orderGateway {
            exchangeFactory.createOrderGateway(config)
        },
        logger { logging::LoggerFactory::getLogger() }
    {
    }

    OrderManagementSystem::~OrderManagementSystem()
    {
        stop();
    }

    void OrderManagementSystem::publish(OmsEvent event) const
    {
        omsEventsQueue.push(std::move(event));
    }

    void OrderManagementSystem::publishStrategyEvent(strategy::StrategyEvent event) const
    {
        strategyEventsQueue.push(std::move(event));
    }

    void OrderManagementSystem::publishOrderEvent(const Order& order) const
    {
        publishStrategyEvent(strategy::StrategyOrderEvent {
            .strategyId = order.strategyId,
            .orderId = order.clientOrderId,
            .instrument = order.instrument,
            .status = order.status
        });
    }

    void OrderManagementSystem::run()
    {
        OmsEvent event;
        while (omsEventsQueue.waitPop(event))
        {
            process(event);
        }
    }

    void OrderManagementSystem::stop() noexcept
    {
        Worker<OrderManagementSystem>::stop();
    }

    void OrderManagementSystem::process(const OmsEvent& event)
    {
        std::visit([this](const auto& value){
            process(value);
        }, event);
    }

    void OrderManagementSystem::process(const OrderRequest& request)
    {
        if (!isValid(request))
        {
            publishStrategyEvent(strategy::StrategyOrderEvent {
                .strategyId = request.strategyId,
                .instrument = request.instrument,
                .status = OrderStatus::Rejected
            });
            return;
        }

        const position::Position& position = positionManager.getOrDefault(request.instrument);
        if (riskManager.checkOrder(request, position) == risk::RiskResult::Rejected)
        {
            publishStrategyEvent(strategy::StrategyOrderEvent {
                .strategyId = request.strategyId,
                .instrument = request.instrument,
                .status = OrderStatus::Rejected
            });
            return;
        }

        const OrderId orderId = nextOrderId();

        const auto [iter, inserted] = orders.emplace(std::piecewise_construct,
            std::forward_as_tuple(orderId),
            std::forward_as_tuple(
                orderId,
                ExchangeOrderId { 0 },
                request.instrument,
                request.side,
                request.type,
                request.timeInForce,
                request.price,
                request.quantity,
                Quantity {},
                OrderStatus::PendingNew,
                request.strategyId
        ));

        if (!inserted)
        {
            publishStrategyEvent(strategy::StrategyOrderEvent {
                .strategyId = request.strategyId,
                .orderId = orderId,
                .instrument = request.instrument,
                .status = OrderStatus::Rejected
            });
            return;
        }

        publishOrderEvent(iter->second);
        try
        {
            orderGateway->sendAsync(iter->second, [this, orderId](OrderResponse response)
            {
                publish(GatewayOrderSubmissionResult {
                    .clientOrderId = orderId,
                    .response = std::move(response)
                });
            });
        }
        catch (...)
        {
            iter->second.status = OrderStatus::Rejected;
            publishOrderEvent(iter->second);
        }
    }

    void OrderManagementSystem::process(const OrderCancelRequest& request)
    {
        const auto iter = orders.find(request.orderId);
        if (iter == orders.end()) {
            return;
        }

        cancelOrder(iter->second);
    }

    void OrderManagementSystem::process(const OrderReplaceRequest& request)
    {
        const auto iter = orders.find(request.orderId);
        if (iter == orders.end()) {
            return;
        }

        Order& order = iter->second;
        if (!request.price.has_value() && !request.quantity.has_value()) {
            return;
        }

        if (order.status != OrderStatus::New && order.status != OrderStatus::PartiallyFilled) {
            return;
        }
        if (order.exchangeOrderId == 0 || !orderGateway) {
            return;
        }

        Order replacement = order;

        if (request.price.has_value()){
            if (!request.price->isPositive()) {
                return;
            }
            replacement.price = request.price.value();
        }

        if (request.quantity.has_value()) {
            if (!request.quantity->isPositive() || request.quantity.value() < order.filledQuantity) {
                return;
            }
            replacement.quantity = request.quantity.value();
        }

        const OrderStatus previousStatus = order.status;
        order.status = OrderStatus::PendingReplace;
        publishOrderEvent(order);

        try
        {
            orderGateway->replaceAsync(replacement, [this, clientOrderId = order.clientOrderId](ReplaceResponse response)
            {
                publish(GatewayOrderReplacementResult {
                    .clientOrderId = clientOrderId,
                    .response = std::move(response)
                });
            });
        }
        catch (...)
        {
            order.status = previousStatus;
            publishOrderEvent(order);
        }
    }

    void OrderManagementSystem::process(const OrderCancelAllRequest& request)
    {
        for (auto &order: orders | std::views::values)
        {
            if (!request.filter.matches(order)) {
                continue;
            }
            cancelOrder(order);
        }
    }

    void OrderManagementSystem::process(const OrderMassReplaceRequest& request)
    {
        if (!request.price.has_value() && !request.quantity.has_value()) {
            return;
        }

        for (const auto &order: orders | std::views::values)
        {
            if (!isOpen(order) || !request.filter.matches(order)) {
                continue;
            }

            process(OrderReplaceRequest {
                .orderId = order.clientOrderId,
                .price = request.price,
                .quantity = request.quantity
            });
        }
    }

    void OrderManagementSystem::process(const execution::ExecutionReport& report)
    {
        const auto iter = orders.find(report.clientOrderId);
        if (iter == orders.end()){
            return;
        }

        Order& order = iter->second;

        if (report.execType == ExecType::Trade)
        {
            if (report.cumulativeQuantity > order.filledQuantity)
            {
                const Quantity delta = report.cumulativeQuantity - order.filledQuantity;
                if (positionManager.applyTrade(report.instrument, report.side, report.lastPrice, delta)){
                    order.filledQuantity = report.cumulativeQuantity;

                    publishStrategyEvent(strategy::StrategyExecutionEvent {
                        .strategyId = order.strategyId,
                        .orderId = order.clientOrderId,
                        .report = report
                    });
                }
            }

            if (report.status != OrderStatus::Unknown) {
                order.status = report.status;
            } else if (order.filledQuantity >= order.quantity) {
                order.status = OrderStatus::Filled;
            } else {
                order.status = OrderStatus::PartiallyFilled;
            }

            publishOrderEvent(order);
            return;
        }

        switch (report.execType)
        {
            case ExecType::New:
                order.status = report.status == OrderStatus::Unknown ? OrderStatus::New : report.status;
                break;

            case ExecType::Cancel:
                order.status = OrderStatus::Canceled;
                break;

            case ExecType::Reject:
                order.status = OrderStatus::Rejected;
                break;

            case ExecType::Replace:
                if (report.status != OrderStatus::Unknown) {
                    order.status = report.status;
                } else {
                    order.status = order.filledQuantity.isPositive() ? OrderStatus::PartiallyFilled : OrderStatus::New;
                }
                break;

            case ExecType::Expired:
                order.status = OrderStatus::Expired;
                break;

            default:
                if (report.status != OrderStatus::Unknown) {
                    order.status = report.status;
                }
                break;
        }

        publishOrderEvent(order);
    }

    void OrderManagementSystem::process(const GatewayEvent& event)
    {
        std::visit([this](const auto& value)
        {
            process(value);
        }, event);
    }

    void OrderManagementSystem::process(const GatewayOrderSubmissionResult& result)
    {
        const auto iter = orders.find(result.clientOrderId);
        if (iter == orders.end()) {
            return;
        }

        Order& order = iter->second;
        if (!result.response.has_value()) {
            order.status = OrderStatus::Rejected;
            publishOrderEvent(order);
            return;
        }

        const OrderSubmissionResult& response = result.response.value();

        order.exchangeOrderId = response.exchangeOrderId;
        order.status = response.status;

        publishOrderEvent(order);
    }

    void OrderManagementSystem::process(const GatewayOrderCancellationResult& result)
    {
        const auto iter = orders.find(result.clientOrderId);
        if (iter == orders.end()) {
            return;
        }

        Order& order = iter->second;
        if (!result.response.has_value()) {
            order.status = statusAfterCancelRejection(order);
            publishOrderEvent(order);
            return;
        }

        const auto& [exchangeOrderId, status] = result.response.value();
        order.status = status;

        publishOrderEvent(order);
    }

    void OrderManagementSystem::process(const GatewayOrderReplacementResult& result)
    {
        const auto iter = orders.find(result.clientOrderId);

        if (iter == orders.end()) {
            return;
        }

        Order& order = iter->second;

        if (!result.response.has_value()) {
            order.status = statusAfterReplaceRejection(order);
            publishOrderEvent(order);
            return;
        }

        const OrderReplacementResult& response = result.response.value();

        order.exchangeOrderId = response.exchangeOrderId;
        order.price = response.price;
        order.quantity = response.quantity;
        order.status = response.status;

        publishOrderEvent(order);
    }

    void OrderManagementSystem::cancelOrder(Order& order)
    {
        if (order.status != OrderStatus::New && order.status != OrderStatus::PartiallyFilled) {
            return;
        }
        if (order.exchangeOrderId == 0 || !orderGateway) {
            return;
        }

        const OrderStatus previousStatus = order.status;
        order.status = OrderStatus::PendingCancel;
        publishOrderEvent(order);

        try
        {
            orderGateway->cancelAsync(order.exchangeOrderId, [this, clientOrderId = order.clientOrderId](CancelResponse response)
            {
                publish(GatewayOrderCancellationResult {
                    .clientOrderId = clientOrderId,
                    .response = std::move(response)
                });
            });
        }
        catch (...)
        {
            order.status = previousStatus;
            publishOrderEvent(order);
        }
    }

    OrderId OrderManagementSystem::nextOrderId() noexcept
    {
        return nextOrderIdValue++;
    }

    bool OrderManagementSystem::isValid(const OrderRequest& request) noexcept
    {
        if (request.instrument == 0) {
            return false;
        }
        if (!request.quantity.isPositive()) {
            return false;
        }
        if (request.type == OrderType::Limit && !request.price.isPositive()) {
            return false;
        }

        return true;
    }

    bool OrderManagementSystem::isOpen(const Order& order) noexcept
    {
        switch (order.status)
        {
            case OrderStatus::PendingNew:
            case OrderStatus::New:
            case OrderStatus::PartiallyFilled:
            case OrderStatus::PendingCancel:
            case OrderStatus::PendingReplace:
                return true;

            default:
                return false;
        }
    }

    OrderStatus OrderManagementSystem::statusAfterCancelRejection(const Order& order) noexcept
    {
        if (order.filledQuantity >= order.quantity) {
            return OrderStatus::Filled;
        }

        if (order.filledQuantity.isPositive()) {
            return OrderStatus::PartiallyFilled;
        }

        return OrderStatus::New;
    }

    OrderStatus OrderManagementSystem::statusAfterReplaceRejection(const Order& order) noexcept
    {
        if (order.filledQuantity >= order.quantity) {
            return OrderStatus::Filled;
        }

        if (order.filledQuantity.isPositive()) {
            return OrderStatus::PartiallyFilled;
        }

        return OrderStatus::New;
    }
}