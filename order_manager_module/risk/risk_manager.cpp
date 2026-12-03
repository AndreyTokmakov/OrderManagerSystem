/**============================================================================
Name        : risk_manager.cpp
Created on  : 18.08.2026
Author      : Andrei Tokmakov
Description : risk_manager.cpp
============================================================================**/

#include "risk_manager.hpp"

namespace trading::risk
{
    namespace
    {
        using WideValue = __int128_t;

        [[nodiscard]]
        constexpr WideValue absolute(const WideValue value) noexcept
        {
            return value < 0 ? -value : value;
        }

        [[nodiscard]]
        constexpr WideValue positionDelta(const order_management::OrderRequest& request) noexcept
        {
            const WideValue quantity = static_cast<WideValue>(request.quantity.raw());
            return request.side == trading::Side::Buy ? quantity : -quantity;
        }
    }

    RiskManager::RiskManager() noexcept = default;

    RiskManager::RiskManager(const RiskLimits& limits) noexcept :
        limits { limits }
    {
    }

    void RiskManager::setLimits(const RiskLimits& newLimits) noexcept
    {
        this->limits = newLimits;
        reason = RiskReason::None;
    }

    RiskResult RiskManager::checkOrder(const order_management::OrderRequest& request,
                                       const position::Position& position)
    {
        reason = RiskReason::None;

        if (!request.quantity.isPositive())
        {
            reason = RiskReason::MaxOrderQuantity;
            return RiskResult::Rejected;
        }

        if (!limits.maxOrderQuantity.isZero() && request.quantity > limits.maxOrderQuantity)
        {
            reason = RiskReason::MaxOrderQuantity;
            return RiskResult::Rejected;
        }

        const WideValue currentPosition = position.quantity().raw();
        const WideValue resultingPosition = currentPosition + positionDelta(request);

        if (!limits.maxPositionQuantity.isZero())
        {
            const WideValue maximumPosition = static_cast<WideValue>(limits.maxPositionQuantity.raw());
            if (absolute(resultingPosition) > maximumPosition)
            {
                reason = RiskReason::MaxPositionQuantity;
                return RiskResult::Rejected;
            }
        }

        if (!limits.maxNotional.isZero())
        {
            const WideValue price = static_cast<WideValue>(request.price.raw());
            const WideValue quantity = static_cast<WideValue>(request.quantity.raw());
            const WideValue notional = price * quantity / trading::Price::Scale;

            if (absolute(notional) > static_cast<WideValue>(limits.maxNotional.raw()))
            {
                reason = RiskReason::MaxNotional;
                return RiskResult::Rejected;
            }
        }

        return RiskResult::Accepted;
    }

    RiskReason RiskManager::lastReason() const noexcept
    {
        return reason;
    }
}