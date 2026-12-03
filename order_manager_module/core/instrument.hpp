/**============================================================================
Name        : instrument.hpp
Created on  : 15.08.2026
Author      : Andrei Tokmakov
Description : instrument.hpp
============================================================================**/

#pragma once

#pragma once

#include <string_view>

#include "price.hpp"
#include "quantity.hpp"
#include "types.hpp"

namespace trading
{
    class Instrument
    {
    public:
        constexpr Instrument() noexcept = default;

        constexpr Instrument(const InstrumentId id,
                             const std::string_view symbol,
                             const Price tickSize,
                             const Quantity lotSize) noexcept :
            id_ { id },
            symbol_ { symbol },
            tickSize_ { tickSize },
            lotSize_ { lotSize }
        {
        }

        [[nodiscard]]
        constexpr InstrumentId id() const noexcept {
            return id_;
        }

        [[nodiscard]]
        constexpr std::string_view symbol() const noexcept {
            return symbol_;
        }

        [[nodiscard]]
        constexpr Price tickSize() const noexcept {
            return tickSize_;
        }

        [[nodiscard]]
        constexpr Quantity lotSize() const noexcept {
            return lotSize_;
        }

    private:
        InstrumentId id_ { 0 };
        std::string_view symbol_;
        Price tickSize_;
        Quantity lotSize_;
    };
}
