/**============================================================================
 *Name        : gateway_event.hpp
 *Created on  : 02.12.2026
 *Author      : Andrei Tokmakov
============================================================================**/

#pragma once

#include "order_management/interfaces/order_gateway.hpp"

#include <variant>

namespace trading::order_management
{
    struct GatewayOrderSubmissionResult
    {
        OrderId clientOrderId {};
        OrderResponse response {};
    };

    struct GatewayOrderCancellationResult
    {
        OrderId clientOrderId {};
        CancelResponse response {};
    };

    struct GatewayOrderReplacementResult
    {
        OrderId clientOrderId {};
        ReplaceResponse response {};
    };

    using GatewayEvent = std::variant<
        GatewayOrderSubmissionResult,
        GatewayOrderCancellationResult,
        GatewayOrderReplacementResult
    >;
}
