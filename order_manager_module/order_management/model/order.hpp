/**============================================================================
Name        : order.hpp
Created on  : 16.08.2026
Author      : Andrei Tokmakov
Description : order.hpp
============================================================================**/

#pragma once

#include "core/price.hpp"
#include "core/quantity.hpp"
#include "core/types.hpp"
#include "core/timestamp.hpp"

#include <optional>

namespace trading::order_management
{
    struct Order;

    struct OrderRequest
    {
        InstrumentId instrument {};
        Side side { Side::Buy };
        OrderType type { OrderType::Limit };
        TimeInForce timeInForce { TimeInForce::GTC };
        Price price {};
        Quantity quantity {};
        StrategyId strategyId {};
        Timestamp timestamp {};
    };

    struct OrderCancelRequest
    {
        OrderId orderId {};
        StrategyId strategyId {};
        Timestamp timestamp {};
    };

    struct OrderReplaceRequest
    {
        OrderId orderId {};
        std::optional<Price> price {};
        std::optional<Quantity> quantity {};
        StrategyId strategyId {};
        Timestamp timestamp {};
    };

    struct OrderFilter
    {
        std::optional<InstrumentId> instrument {};
        std::optional<Side> side {};
        std::optional<StrategyId> strategyId {};

        [[nodiscard]]
        bool matches(const Order& order) const noexcept;
    };

    struct OrderCancelAllRequest
    {
        OrderFilter filter {};
    };

    struct OrderMassReplaceRequest
    {
        OrderFilter filter {};
        std::optional<Price> price {};
        std::optional<Quantity> quantity {};
    };

    struct Order
    {
        OrderId clientOrderId {};
        ExchangeOrderId exchangeOrderId {};

        InstrumentId instrument {};
        Side side { Side::Buy };
        OrderType type { OrderType::Limit };
        TimeInForce timeInForce { TimeInForce::GTC };

        Price price {};
        Quantity quantity {};
        Quantity filledQuantity {};

        OrderStatus status { OrderStatus::PendingNew };

        StrategyId strategyId {};
    };

    inline bool OrderFilter::matches(const Order& order) const noexcept
    {
        if (instrument.has_value() && order.instrument != instrument.value()) {
            return false;
        }

        if (side.has_value() && order.side != side.value()) {
            return false;
}

        if (strategyId.has_value() && order.strategyId != strategyId.value()) {
            return false;
        }

        return true;
    }
}