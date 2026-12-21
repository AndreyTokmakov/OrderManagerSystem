
#include "order_management_system.hpp"
#include "logging/logger_factory.hpp"

#include <ranges>
#include <tuple>
#include <utility>

namespace
{
    using namespace trading::execution;


    /**
     * Determines whether a submission error represents a definitive failure.
     *
     * Definitive errors guarantee that the order was not accepted by the Exchange.
     * In this case, OMS can safely transition the order to Rejected.
     *
     * Ambiguous errors do not provide enough information to determine whether
     * the Exchange accepted the order. The request may have reached the Exchange,
     * while the response was lost, delayed, or could not be processed.
     *
     * Treating an ambiguous error as a definitive rejection may cause Strategy
     * to submit the same order again, resulting in duplicate active orders on
     * the Exchange and potentially unintended market exposure.
     *
     * Ambiguous outcomes must therefore remain unresolved until their actual
     * state is determined through Execution Reports or Recovery & Reconciliation.
     *
     * @param errorCode Submission error reported by the Execution layer.
     * @return true if the error guarantees that the Exchange did not accept
     *         the order; false if the submission outcome is uncertain.
     */
    [[nodiscard]]
    bool isSubmissionOutcomeDefinitive(const ErrorCode errorCode) noexcept
    {
        using enum ErrorCode;
        switch (errorCode)
        {
            case InvalidRequest:
            case SigningFailed:
            case ExchangeRejected:
            case RateLimited:
            case SessionUnavailable:
                return true;

            case TransportError:
            case InvalidResponse:
            case Timeout:
            case Unknown:
                return false;
        }

        return false;
    }
}


namespace trading::order_management
{
    OrderManagementSystem::OrderManagementSystem(const config::Config& config,
                                                 common::CVQueue<StrategyOrderCommand>& strategyOrderCmdQueue,
                                                 common::CVQueue<ExecutionResult>& executionResultQueue,
                                                 common::CVQueue<execution::ExecutionCommand>& executionCommandQueue,
                                                 common::CVQueue<strategy::StrategyEvent>& strategyEventsQueue) :
        riskManager { config.riskLimits },
        positionManager {},
        strategyOmsQueue { strategyOrderCmdQueue },
        executionResultQueue { executionResultQueue },
        executionCommandQueue { executionCommandQueue },
        strategyEventsQueue { strategyEventsQueue },
        strategyBatchSize { config.oms.strategyBatchSize },
        executionBatchSize { config.oms.executionBatchSize },
        logger { logging::LoggerFactory::getLogger() }
    {
    }

    OrderManagementSystem::~OrderManagementSystem()
    {
        stop();
    }

    void OrderManagementSystem::publishExecutionCommand(const execution::ExecutionCommand &command) const
    {
        executionCommandQueue.push(command);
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
        StrategyOrderCommand strategyEvent;
        ExecutionResult executionResult;

        while (true)
        {
            bool processed = false;

            for (size_t i = 0; i < strategyBatchSize; ++i)
            {
                if (!strategyOmsQueue.tryPop(strategyEvent))
                    break;

                process(strategyEvent);
                processed = true;
            }

            for (size_t i = 0; i < executionBatchSize; ++i)
            {
                if (!executionResultQueue.tryPop(executionResult))
                    break;

                process(executionResult);
                processed = true;
            }

            if (!processed &&
                strategyOmsQueue.isClosed() &&
                executionResultQueue.isClosed() &&
                strategyOmsQueue.empty() &&
                executionResultQueue.empty())
            {
                break;
            }
        }
    }

    void OrderManagementSystem::stop() noexcept
    {
        Worker<OrderManagementSystem>::stop();
    }

    void OrderManagementSystem::process(const StrategyOrderCommand& event)
    {
        std::visit([this](const auto& value) {
            process(value);
        }, event);
    }

    void OrderManagementSystem::process(const ExecutionResult& executionResult)
    {
        std::visit([this](const auto& value) {
            process(value);
        }, executionResult);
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

        const auto [iter, inserted] = orders.emplace(
            std::piecewise_construct,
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
            )
        );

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

        const Order& order = iter->second;
        publishOrderEvent(order);

        publishExecutionCommand(execution::CreateOrderCommand {
            .orderId = order.clientOrderId,
            .instrument = order.instrument,
            .side = order.side,
            .type = order.type,
            .timeInForce = order.timeInForce,
            .price = order.price,
            .quantity = order.quantity
        });
    }

    void OrderManagementSystem::process(const OrderCancelRequest& request)
    {
        const auto iter = orders.find(request.orderId);
        if (iter == orders.end())
            return;

        Order& order = iter->second;
        if (order.strategyId != request.strategyId) {
            return;
        }
        cancelOrder(order);
    }

    void OrderManagementSystem::process(const OrderReplaceRequest& request)
    {
        const auto iter = orders.find(request.orderId);
        if (iter == orders.end())
            return;

        Order& order = iter->second;
        if (order.strategyId != request.strategyId) {
            return;
        }
        if (!request.price.has_value() && !request.quantity.has_value())
            return;
        if (order.status != OrderStatus::New && order.status != OrderStatus::PartiallyFilled){
            return;
        }
        if (order.exchangeOrderId == 0) {
            return;
        }

        Order replacement = order;

        if (request.price.has_value())
        {
            if (!request.price->isPositive())
                return;
            replacement.price = request.price.value();
        }

        if (request.quantity.has_value())
        {
            if (!request.quantity->isPositive() || request.quantity.value() < order.filledQuantity)
            {
                return;
            }

            replacement.quantity = request.quantity.value();
        }

        order.status = OrderStatus::PendingReplace;
        publishOrderEvent(order);

        publishExecutionCommand(execution::ReplaceOrderCommand {
            .orderId = order.clientOrderId,
            .exchangeOrderId = order.exchangeOrderId,
            .instrument = replacement.instrument,
            .side = replacement.side,
            .type = replacement.type,
            .timeInForce = replacement.timeInForce,
            .price = replacement.price,
            .quantity = replacement.quantity
        });
    }

    void OrderManagementSystem::process(const OrderCancelAllRequest& request)
    {
        for (Order& order : orders | std::views::values)
        {
            if (!request.filter.matches(order))
                continue;

            cancelOrder(order);
        }
    }

    void OrderManagementSystem::process(const OrderMassReplaceRequest& request)
    {
        if (!request.price.has_value() && !request.quantity.has_value())
            return;

        for (const Order& order : orders | std::views::values)
        {
            if (!isOpen(order) || !request.filter.matches(order))
                continue;

            process(OrderReplaceRequest {
                .orderId = order.clientOrderId,
                .price = request.price,
                .quantity = request.quantity
            });
        }
    }

    void OrderManagementSystem::process(const ExecutionReport& report)
    {
        const auto iter = orders.find(report.clientOrderId);
        if (iter == orders.end())
            return;

        Order& order = iter->second;

        // Terminal order states are immutable.
        if (isTerminal(order.status))
            return;

        if (report.exchangeOrderId != 0)
        {
            if (order.exchangeOrderId != 0 && order.exchangeOrderId != report.exchangeOrderId) {
                return;
            }
            order.exchangeOrderId = report.exchangeOrderId;
        }

        if (report.execType == ExecType::Trade)
        {
            if (report.cumulativeQuantity > order.filledQuantity)
            {
                const Quantity delta = report.cumulativeQuantity - order.filledQuantity;
                if (positionManager.applyTrade(report.instrument, report.side, report.lastPrice, delta))
                {
                    order.filledQuantity = report.cumulativeQuantity;

                    publishStrategyEvent(strategy::StrategyExecutionEvent {
                        .strategyId = order.strategyId,
                        .orderId = order.clientOrderId,
                        .report = report
                    });
                }
            }

            if (report.status != OrderStatus::Unknown)
                order.status = report.status;
            else if (order.filledQuantity >= order.quantity)
                order.status = OrderStatus::Filled;
            else
                order.status = OrderStatus::PartiallyFilled;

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
                if (report.status != OrderStatus::Unknown)
                    order.status = report.status;
                else
                    order.status = order.filledQuantity.isPositive() ? OrderStatus::PartiallyFilled : OrderStatus::New;
                break;

            case ExecType::Expired:
                order.status = OrderStatus::Expired;
                break;

            default:
                if (report.status != OrderStatus::Unknown)
                    order.status = report.status;
                break;
        }

        publishOrderEvent(order);
    }

    void OrderManagementSystem::process(const OrderSubmissionEvent& event)
    {
        if (event.response.has_value() && event.response->clientOrderId != event.orderId){
            return;
        }
        const auto iter = orders.find(event.orderId);
        if (iter == orders.end()) {
            return;
        }

        Order& order = iter->second;
        if (order.status != OrderStatus::PendingNew)
            return;
        if (!event.response.has_value())
        {
            if (!isSubmissionOutcomeDefinitive(event.response.error().code))
                return;
            order.status = OrderStatus::Rejected;
            publishOrderEvent(order);
            return;
        }

        const OrderSubmissionResult& response = event.response.value();

        order.exchangeOrderId = response.exchangeOrderId;
        order.status = response.status;

        publishOrderEvent(order);
    }

    void OrderManagementSystem::process(const OrderCancellationEvent& event)
    {
        const auto iter = orders.find(event.orderId);
        if (iter == orders.end())
            return;

        Order& order = iter->second;
        if (isTerminal(order.status))
            return;

        // A cancellation response is valid only for a pending cancellation.
        if (order.status != OrderStatus::PendingCancel)
            return;

        if (!event.response.has_value())
        {
            order.status = statusAfterCancelRejection(order);
            publishOrderEvent(order);
            return;
        }

        const OrderCancellationResult& response = event.response.value();

        // Ignore a response referring to a different exchange order.
        if (response.exchangeOrderId != order.exchangeOrderId)
            return;

        order.status = response.status == OrderStatus::Unknown ? OrderStatus::Canceled: response.status;

        publishOrderEvent(order);
    }

    void OrderManagementSystem::process(const OrderReplacementEvent& event)
    {
        const auto iter = orders.find(event.orderId);
        if (iter == orders.end())
            return;

        Order& order = iter->second;

        if (isTerminal(order.status))
            return;

        // A replacement response is valid only for a pending replacement.
        if (order.status != OrderStatus::PendingReplace)
            return;

        if (!event.response.has_value())
        {
            order.status = statusAfterReplaceRejection(order);
            publishOrderEvent(order);
            return;
        }

        const OrderReplacementResult& response = event.response.value();
        if (response.clientOrderId != event.orderId)
            return;

        order.exchangeOrderId = response.exchangeOrderId;
        order.price = response.price;
        order.quantity = response.quantity;
        order.status = response.status;

        publishOrderEvent(order);
    }

    void OrderManagementSystem::cancelOrder(Order& order)
    {
        if (order.status != OrderStatus::New &&
            order.status != OrderStatus::PartiallyFilled)
        {
            return;
        }

        if (order.exchangeOrderId == 0)
            return;

        order.status = OrderStatus::PendingCancel;
        publishOrderEvent(order);

        publishExecutionCommand(CancelOrderCommand {
            .orderId = order.clientOrderId,
            .exchangeOrderId = order.exchangeOrderId
        });
    }

    OrderId OrderManagementSystem::nextOrderId() noexcept
    {
        return nextOrderIdValue++;
    }

    bool OrderManagementSystem::isValid(const OrderRequest& request) noexcept
    {
        if (request.instrument == 0)
            return false;
        if (!request.quantity.isPositive())
            return false;

        switch (request.type) {
            case OrderType::Market:
                break;
            case OrderType::Limit:
                if (!request.price.isPositive())
                    return false;
                break;
            default:
                return false;
        }

        switch (request.timeInForce)
        {
            case TimeInForce::GTC:
            case TimeInForce::IOC:
            case TimeInForce::FOK:
            case TimeInForce::GTD:
            case TimeInForce::Day:
                break;
            default:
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

    bool OrderManagementSystem::isTerminal(const OrderStatus status) noexcept
    {
        switch (status)
        {
            case OrderStatus::Filled:
            case OrderStatus::Canceled:
            case OrderStatus::Rejected:
            case OrderStatus::Expired:
                return true;

            default:
                return false;
        }
    }

    OrderStatus OrderManagementSystem::statusAfterCancelRejection(
        const Order& order) noexcept
    {
        if (order.filledQuantity >= order.quantity)
            return OrderStatus::Filled;

        if (order.filledQuantity.isPositive())
            return OrderStatus::PartiallyFilled;

        return OrderStatus::New;
    }

    OrderStatus OrderManagementSystem::statusAfterReplaceRejection(
        const Order& order) noexcept
    {
        if (order.filledQuantity >= order.quantity)
            return OrderStatus::Filled;

        if (order.filledQuantity.isPositive())
            return OrderStatus::PartiallyFilled;

        return OrderStatus::New;
    }
}