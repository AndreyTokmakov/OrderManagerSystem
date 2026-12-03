/**============================================================================
Name        : position_manager.cpp
Created on  : 18.08.2026
Author      : Andrei Tokmakov
Description : position_manager.cpp
============================================================================**/

#include "position_manager.hpp"

namespace trading::position
{
    bool PositionManager::applyExecution(const execution::ExecutionReport& report)
    {
        if (report.execType != ExecType::Trade || !report.lastQuantity.isPositive())
        {
            return false;
        }

        auto [it, inserted] = positions.try_emplace(report.instrument, report.instrument);

        Position& position = it->second;
        position.applyTrade(report.side, report.lastPrice, report.lastQuantity);

        return true;
    }

    bool PositionManager::applyTrade(const InstrumentId instrument,
                                     const Side side,
                                     const Price price,
                                     const Quantity quantity)
    {
        if (!quantity.isPositive())
            return false;

        auto [it, inserted] = positions.try_emplace(instrument, instrument);

        Position& position = it->second;
        position.applyTrade(side, price, quantity);

        return true;
    }

    const Position* PositionManager::find(const InstrumentId instrument) const noexcept
    {
        const auto it = positions.find(instrument);
        if (it == positions.end())
            return nullptr;

        return &it->second;
    }

    const Position& PositionManager::getOrDefault( const InstrumentId instrument) const noexcept
    {
        if (const Position* position = find(instrument))
            return *position;

        /* PositionManager owns all actual positions. For an instrument that has never been traded,
         * the correct state is a flat position. The empty position is used only for read-only risk
         * evaluation and is never inserted into the position map. */

        return emptyPosition;
    }
}
