/**============================================================================
Name        : risk_manager.hpp
Created on  : 18.08.2026
Author      : Andrei Tokmakov
Description : risk_manager.hpp
============================================================================**/

#pragma once

#include "order_management/model/order.hpp"
#include "position/position.hpp"
#include "risk.hpp"
#include "risk_limits.hpp"

namespace trading::risk
{
    class RiskManager final
    {
    public:
        RiskManager() noexcept;
        explicit RiskManager(const RiskLimits& limits) noexcept;

        void setLimits(const RiskLimits& newLimits) noexcept;

        [[nodiscard]]
        RiskResult checkOrder(const order_management::OrderRequest& request,
                              const position::Position& position);

        [[nodiscard]]
        RiskReason lastReason() const noexcept;

    private:
        RiskLimits limits {};
        RiskReason reason { RiskReason::None };
    };
}
