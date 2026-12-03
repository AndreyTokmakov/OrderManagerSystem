/**============================================================================
Name        : position_manager.hpp
Created on  : 18.08.2026
Author      : Andrei Tokmakov
Description : Position manager.
============================================================================**/

#pragma once

#include "position.hpp"
#include "execution/model/execution_report.hpp"
#include "core/types.hpp"

#include <map>

namespace trading::position
{
    class PositionManager
    {
    public:
        [[nodiscard]]
        bool applyExecution(const execution::ExecutionReport& report);

        [[nodiscard]]
        bool applyTrade(InstrumentId instrument,
                        Side side,
                        Price price,
                        Quantity quantity);

        [[nodiscard]]
        const Position* find(InstrumentId instrument) const noexcept;

        [[nodiscard]]
        const Position& getOrDefault(InstrumentId instrument) const noexcept;

    private:
        std::map<InstrumentId, Position> positions;
        Position emptyPosition {};
    };
}
