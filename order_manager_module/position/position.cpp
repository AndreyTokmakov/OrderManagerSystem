/**============================================================================
Name        : position.cpp
Created on  : 18.08.2026
Author      : Andrei Tokmakov
Description : position.cpp
============================================================================**/

#include "position.hpp"
#include <cmath>

namespace trading::position
{
    void Position::applyTrade(const Side side,
                              const Price price,
                              const Quantity quantity) noexcept
    {
        if (quantity.isZero())
            return;

        const Quantity executionQuantity { quantity.raw() };
        const Quantity signedQuantity = side == Side::Buy ? executionQuantity : Quantity { -executionQuantity.raw() };

        if (currentQuantity.isZero())
        {
            currentQuantity = signedQuantity;
            averageEntryPrice = price;
            return;
        }

        const int64_t absoluteCurrentQuantity = currentQuantity.isNegative() ? -currentQuantity.raw() : currentQuantity.raw();
        const int64_t absoluteExecutionQuantity = executionQuantity.raw();

        const bool sameDirection = currentQuantity.isPositive() == signedQuantity.isPositive();
        if (sameDirection)
        {
            const int64_t totalQuantity = absoluteCurrentQuantity + absoluteExecutionQuantity;
            const __int128 weightedPrice =
                static_cast<__int128>(averageEntryPrice.raw()) * absoluteCurrentQuantity +
                static_cast<__int128>(price.raw()) * absoluteExecutionQuantity;

            currentQuantity += signedQuantity;
            averageEntryPrice = Price { static_cast<int64_t>(weightedPrice / totalQuantity) };
            return;
        }

        if (absoluteExecutionQuantity < absoluteCurrentQuantity)
        {
            currentQuantity += signedQuantity;
            return;
        }

        if (absoluteExecutionQuantity == absoluteCurrentQuantity)
        {
            currentQuantity = {};
            averageEntryPrice = {};
            return;
        }

        currentQuantity += signedQuantity;
        averageEntryPrice = price;
    }
}
