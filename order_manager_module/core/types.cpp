/**============================================================================
Name        : types.cpp
Created on  : 11.11.2026
Author      : Andrei Tokmakov
Description : types.cpp
============================================================================**/

#include "types.hpp"

namespace trading
{
    using namespace std::string_view_literals;

    std::string_view toString(const Side side) noexcept
    {
        switch (side)
        {
            case Side::Buy:
                return "Buy"sv;
            case Side::Sell:
                return "Sell"sv;
        }
        return "Unknown";
    }

    std::string_view toStringUpperCase(const Side side) noexcept
    {
        switch (side)
        {
            case Side::Buy:
                return "BUY"sv;
            case Side::Sell:
                return "SELL"sv;
        }
        return "Unknown";
    }

    std::string_view toString(const OrderType type) noexcept
    {
        switch (type)
        {
            case OrderType::Market:
                return "Market"sv;
            case OrderType::Limit:
                return "Limit"sv;
        }
        return "Unknown";
    }

    std::string_view toStringUpperCase(const OrderType type) noexcept
    {
        switch (type)
        {
            case OrderType::Market:
                return "MARKET"sv;
            case OrderType::Limit:
                return "LIMIT"sv;
        }
        return "Unknown";
    }

    std::string_view toString(const OrderStatus status) noexcept
    {
        switch (status)
        {
            case OrderStatus::PendingNew:
                return "PendingNew";
            case OrderStatus::New:
                return "New";
            case OrderStatus::PartiallyFilled:
                return "PartiallyFilled";
            case OrderStatus::PendingCancel:
                return "PendingCancel";
            case OrderStatus::PendingReplace:
                return "PendingReplace";
            case OrderStatus::Filled:
                return "Filled";
            case OrderStatus::Canceled:
                return "Canceled";
            case OrderStatus::Rejected:
                return "Rejected";
            case OrderStatus::Expired:
                return "Expired";
            case OrderStatus::Unknown:
                return "Unknown";
        }
        return "Unknown";
    }

    OrderStatus toOrderStatus(const std::string_view status) noexcept
    {
        using namespace std::string_view_literals;
        if (status == "PENDINF_NEW"sv) {
            return OrderStatus::PendingNew;
        }
        if (status == "NEW"sv) {
            return OrderStatus::New;
        }
        if (status == "PARTIALLY_FILLED"sv) {
            return OrderStatus::PartiallyFilled;
        }
        if (status == "PENDING_CANCELLED"sv) {
            return OrderStatus::PendingCancel;
        }
        if (status == "PENDING_REPLACE"sv) {
            return OrderStatus::PendingReplace;
        }
        if (status == "FILLED"sv) {
            return OrderStatus::Filled;
        }
        if (status == "CANCELED"sv || status == "CANCELLED"sv) {
            return OrderStatus::Canceled;
        }
        if (status == "REJECTED"sv) {
            return OrderStatus::Rejected;
        }
        if (status == "EXPIRED"sv) {
            return OrderStatus::Expired;
        }
        if (status == "UNKNOWN"sv) {
            return OrderStatus::Unknown;
        }
        return OrderStatus::New;
    }

    std::string_view toString(const ExecType type) noexcept
    {
        switch (type)
        {
            case ExecType::New:    return "New";
            case ExecType::Trade:  return "Trade";
            case ExecType::TradeCorrect:  return "TradeCorrect";
            case ExecType::TradeCancel:  return "TradeCancel";
            case ExecType::Cancel: return "Cancel";
            case ExecType::Reject: return "Reject";
            case ExecType::Replace:  return "Replace";
            case ExecType::Expired:  return "Expired";
            case ExecType::Status:  return "Status";
        }
        return "Unknown";
    }
}
