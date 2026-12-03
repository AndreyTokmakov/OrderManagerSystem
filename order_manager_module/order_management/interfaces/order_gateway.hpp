/**============================================================================
Name        : order_gateway.hpp
Created on  : 16.08.2026
Author      : Andrei Tokmakov
Description : order_gateway.hpp
============================================================================**/

#pragma once

#include "order_management/model/order.hpp"

#include <cstdint>
#include <expected>
#include <functional>
#include <string>

namespace trading::order_management
{
    struct OrderSubmissionResult
    {
        OrderId clientOrderId {};
        ExchangeOrderId exchangeOrderId {};
        OrderStatus status { OrderStatus::New };
    };

    struct OrderCancellationResult
    {
        ExchangeOrderId exchangeOrderId {};
        OrderStatus status { OrderStatus::New };
    };

    struct OrderReplacementResult
    {
        OrderId clientOrderId {};
        ExchangeOrderId exchangeOrderId {};
        Price price {};
        Quantity quantity {};
        OrderStatus status { OrderStatus::New };
    };

    enum class GatewayOperation : uint8_t
    {
        NewOrder,
        CancelOrder,
        ReplaceOrder
    };

    enum class ErrorCode : uint8_t
    {
        InvalidRequest,
        SigningFailed,
        TransportError,
        ExchangeRejected,
        InvalidResponse,
        Timeout,
        RateLimited,
        SessionUnavailable,
        Unknown
    };

    struct OrderGatewayError
    {
        ErrorCode code { ErrorCode::Unknown };
        std::int64_t exchangeErrorCode {};
        std::string message {};
    };

    using OrderResponse = std::expected<OrderSubmissionResult, OrderGatewayError>;
    using CancelResponse = std::expected<OrderCancellationResult, OrderGatewayError>;
    using ReplaceResponse = std::expected<OrderReplacementResult, OrderGatewayError>;

    struct IOrderGateway
    {
        virtual ~IOrderGateway() = default;

        using OrderHandler  = std::function<void(OrderResponse)>;
        using CancelHandler = std::function<void(CancelResponse)>;
        using ReplaceHandler = std::function<void(ReplaceResponse)>;

        virtual void send(const Order& order) = 0;
        virtual void cancel(ExchangeOrderId exchangeOrderId) = 0;

        virtual void sendAsync(const Order& order,
                               OrderHandler handler) = 0;

        virtual void cancelAsync(ExchangeOrderId exchangeOrderId, CancelHandler handler) = 0;
        virtual void replaceAsync(const Order& order, ReplaceHandler handler) = 0;
    };
}
