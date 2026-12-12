/**
============================================================================
Name        : execution_event.hpp
Created on  : 07.12.2026
Author      : Andrei Tokmakov
Version     : 1.0
Copyright   : Your copyright notice
Description : Results and events published by Execution Module to OMS.
============================================================================
*/

#pragma once

#include "execution/model/execution_report.hpp"
#include "core/price.hpp"
#include "core/quantity.hpp"
#include "core/types.hpp"

#include <cstdint>
#include <expected>
#include <string>
#include <variant>

namespace trading::execution
{
    /**
     * Describes the category of an error reported by the Order Gateway.
     */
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

    /**
     * Contains error information returned by the Order Gateway.
     *
     * Provides a normalized error category, an optional exchange-specific
     * error code and a human-readable description.
     */
    struct OrderGatewayError
    {
        ErrorCode code { ErrorCode::Unknown };
        int64_t exchangeErrorCode {};
        std::string message;
    };

    /**
     * Contains the result of submitting a new order.
     *
     * Provides the exchange-assigned order ID and the status returned
     * by the gateway or exchange.
     */
    struct OrderSubmissionResult
    {
        OrderId clientOrderId {};
        ExchangeOrderId exchangeOrderId {};
        OrderStatus status { OrderStatus::Unknown };
    };

    /**
     * Contains the result of submitting an order cancellation request.
     *
     * Provides the exchange order ID and the status returned
     * by the gateway or exchange.
     */
    struct OrderCancellationResult
    {
        ExchangeOrderId exchangeOrderId {};
        OrderStatus status { OrderStatus::Unknown };
    };

    /**
     * Contains the result of submitting an order replacement request.
     *
     * Provides the updated order parameters and the status returned
     * by the gateway or exchange.
     */
    struct OrderReplacementResult
    {
        OrderId clientOrderId {};
        ExchangeOrderId exchangeOrderId {};
        Price price {};
        Quantity quantity {};
        OrderStatus status { OrderStatus::Unknown };
    };

    /**
     * Represents the outcome of an order submission operation.
     *
     * Contains either a successful result or a gateway error.
     */
    using OrderResponse = std::expected<OrderSubmissionResult, OrderGatewayError>;

    /**
     * Represents the outcome of an order cancellation operation.
     *
     * Contains either a successful result or a gateway error.
     */
    using CancelResponse = std::expected<OrderCancellationResult, OrderGatewayError>;

    /**
     * Represents the outcome of an order replacement operation.
     *
     * Contains either a successful result or a gateway error.
     */
    using ReplaceResponse = std::expected<OrderReplacementResult, OrderGatewayError>;

    /**
     * Reports the result of submitting a new order to the exchange.
     *
     * The orderId identifies the corresponding OMS order.
     * completionTimestamp records when Execution Module completed
     * processing the submission operation.
     *
     * A successful submission does not necessarily mean that the exchange
     * has accepted the order. Exchange confirmation is reported separately
     * through an ExecutionReport.
     */
    struct OrderSubmissionEvent
    {
        OrderId orderId {};
        OrderResponse response;
        Timestamp completionTimestamp {};
    };

    /**
     * Reports the result of submitting an order cancellation request.
     *
     * The orderId identifies the corresponding OMS order.
     * completionTimestamp records when Execution Module completed
     * processing the cancellation operation.
     *
     * The final cancellation state may be confirmed separately
     * through an ExecutionReport.
     */
    struct OrderCancellationEvent
    {
        OrderId orderId {};
        CancelResponse response;
        Timestamp completionTimestamp {};
    };

    /**
     * Reports the result of submitting an order replacement request.
     *
     * The orderId identifies the corresponding OMS order.
     * completionTimestamp records when Execution Module completed
     * processing the replacement operation.
     *
     * The final replacement state may be confirmed separately
     * through an ExecutionReport.
     */
    struct OrderReplacementEvent
    {
        OrderId orderId {};
        ReplaceResponse response;
        Timestamp completionTimestamp {};
    };

    /**
     * Common result type used for communication from Execution Module to OMS.
     *
     * Contains two categories of information:
     * - ExecutionReport: exchange events received and normalized by
     *   Execution Module.
     * - Operation results: outcomes of create, cancel and replace requests.
     *
     * OMS consumes these results and remains responsible for updating
     * order state and publishing corresponding events to Strategy Module.
     */
    using ExecutionResult = std::variant<
        ExecutionReport,
        OrderSubmissionEvent,
        OrderCancellationEvent,
        OrderReplacementEvent
    >;
}
