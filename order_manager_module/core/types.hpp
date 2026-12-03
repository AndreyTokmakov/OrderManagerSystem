/**============================================================================
Name        : types.hpp
Created on  : 15.08.2026
Author      : Andrei Tokmakov
Description : types.hpp
============================================================================**/

#pragma once

#include <string_view>
#include <cstdint>


namespace trading
{
    using InstrumentId    = uint32_t;
    using StrategyId = uint32_t;
    using OrderId         = uint64_t;
    using ExchangeOrderId = uint64_t;
    using ExecutionId = uint64_t;
    using SequenceNumber  = uint64_t;

    enum class Side : uint8_t
    {
        Buy,
        Sell
    };

    enum class OrderType : uint8_t
    {
        Market,
        Limit
    };

    enum class TimeInForce : uint8_t
    {
        GTC,
        IOC,
        FOK,
        GTD,
        Day
    };

    enum class OrderStatus : uint8_t
    {
        PendingNew,
        New,
        PartiallyFilled,
        PendingCancel,
        PendingReplace,
        Filled,
        Canceled,
        Rejected,
        Expired,
        Unknown
    };

    enum class ExecType : uint8_t
    {
        New,
        Trade,
        TradeCorrect,
        TradeCancel,
        Cancel,
        Reject,
        Replace,
        Expired,
        Status
    };

    [[nodiscard]]
    std::string_view toString(Side side) noexcept;

    // TODO: FixMe - Refactor (UpperCase)
    [[nodiscard]]
    std::string_view toStringUpperCase(Side side) noexcept;

    [[nodiscard]]
    std::string_view toString(OrderType type) noexcept;

    // TODO: FixMe - Refactor (UpperCase)
    [[nodiscard]]
    std::string_view toStringUpperCase(OrderType type) noexcept;

    [[nodiscard]]
    std::string_view toString(OrderStatus status) noexcept;

    [[nodiscard]]
    OrderStatus toOrderStatus(std::string_view status) noexcept;

    [[nodiscard]]
    std::string_view toString(ExecType type) noexcept;
}
