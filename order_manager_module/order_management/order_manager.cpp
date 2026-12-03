/**============================================================================
Name        : order_manager.сpp
Created on  : 16.08.2026
Author      : Andrei Tokmakov
============================================================================**/

#include "order_manager.hpp"
#include "logging/logger_factory.hpp"

#include <tuple>
#include <utility>
#include <iostream>

namespace trading::order_management
{
    OrderManager::OrderManager(risk::RiskManager& riskManager,
                               position::PositionManager& positionManager,
                               IOrderGateway& gateway) noexcept:
        riskManager { riskManager },
        positionManager { positionManager },
        gateway { gateway },
        logger { logging::LoggerFactory::getLogger() }
    {
    }

    OrderCreationResult OrderManager::createOrder(const OrderRequest& request)
    {
        if (request.instrument == InstrumentId { 0 } ||
            request.quantity.isZero() ||
            !request.quantity.isPositive() ||
            request.price.isZero() ||
            !request.price.isPositive())
        {
            metrics.increment<metrics::MetricType::InvalidOrdersRequest>();
            return std::unexpected(OrderCreationError::InvalidRequest);
        }

        const position::Position& position = positionManager.getOrDefault(request.instrument);
        const risk::RiskResult riskResult = riskManager.checkOrder(request, position);

        if (riskResult != risk::RiskResult::Accepted) {
            metrics.increment<metrics::MetricType::RiskRejected>();
            return std::unexpected(OrderCreationError::RiskRejected);
        }

        const OrderId orderId = nextOrderId++;
        const auto [iter, inserted] = orders.emplace(
            std::piecewise_construct,
            std::forward_as_tuple(orderId), std::forward_as_tuple(
                orderId,
                ExchangeOrderId { 0 },
                request.instrument,
                request.side,
                request.type,
                request.timeInForce,
                request.price,
                request.quantity,
                Quantity {},
                OrderStatus::New
        ));

        gateway.sendAsync(iter->second,[this](const OrderResponse &response){
            // INFO: Can we pass iterator ??
            //       Or pointer to Created Order (to Update its state and set ExchangeOrderId)
            onOrderCreated(response);
        });

        return orderId;
    }

    OrderCancelResult OrderManager::cancelOrder(const OrderCancelRequest& cancelRequest)
    {
        const auto itOrder = orders.find(cancelRequest.orderId);
        if (orders.end() == itOrder) {
            // logger->error("Order submission failed: {}", 2222);
            return std::unexpected(OrderCancelError::InvalidOrderId);
        }

        const ExchangeOrderId clientOrderid = itOrder->second.clientOrderId;
        const ExchangeOrderId exchangeOrderId = itOrder->second.exchangeOrderId;
        gateway.cancelAsync(exchangeOrderId,[this, clientOrderid](const CancelResponse &cancelResponse){
           // INFO: Can we pass iterator ??
           onOrderCanceled(clientOrderid, cancelResponse);
       });

        return cancelRequest.orderId;
    }

    void OrderManager::onOrderCreated(const OrderResponse &response)
    {
        if (!response) {
            logger->error("Order submission failed: {}", response.error().message);
            metrics.increment<metrics::MetricType::InvalidOrdersRequest>();
            return;
        }

        const auto itOrder = orders.find(response->clientOrderId);
        if (orders.end() == itOrder) {
            logger->error("Invalid Client OrderID {}", response->clientOrderId);
            return;
        }

        itOrder->second.exchangeOrderId = response->exchangeOrderId;
        // INFO
        //  - 1. Update itOrder->State == PendingCrates

        std::cout << "Order submitted\n"
          << "Client order ID: " << response->clientOrderId << '\n'
          << "Exchange order ID: " << response->exchangeOrderId << '\n'
          << "Status: " << static_cast<int>(response->status) << '\n';
    }

    void OrderManager::onOrderCanceled(const OrderId clientOrderId, const CancelResponse& cancelResponse)
    {
        if (!cancelResponse) {
            logger->error("Order cancellation failed: {}", cancelResponse.error().message);
            return;
        }

        const auto itOrder = orders.find(clientOrderId);
        if (orders.end() == itOrder) {
            logger->error("Invalid Client OrderID {}", clientOrderId);
        }

        // INFO
        //  - 1. Update itOrder->State == PendingCanceled
        std::cout << "Order cancelled\n" << "Exchange order ID: " << cancelResponse->exchangeOrderId << '\n';
    }

    bool OrderManager::applyExecution(const execution::ExecutionReport& report)
    {
        const auto itOrder = orders.find(report.clientOrderId);
        if (itOrder == orders.end()) {
            metrics.increment<metrics::MetricType::InvalidExecutionReport>();
            return false;
        }

        Order& order = itOrder->second;
        const Quantity executionQuantity = report.cumulativeQuantity - order.filledQuantity;

        order.exchangeOrderId = report.exchangeOrderId;
        order.status = report.status;
        order.filledQuantity = report.cumulativeQuantity;

        if (report.execType == ExecType::Trade && !executionQuantity.isZero())
        {
            if (!positionManager.applyTrade(report.instrument, report.side, report.lastPrice, executionQuantity))
            {
                return false;
            }
        }
        return true;
    }

    const Order* OrderManager::find(const OrderId orderId) const noexcept
    {
        const auto it = orders.find(orderId);
        if (it == orders.end())
            return nullptr;
        return &it->second;
    }

    bool OrderManager::cancel(const OrderId orderId)
    {
        if (const auto it = orders.find(orderId); it == orders.end())
            return false;
        gateway.cancel(orderId);
        return true;
    }
}