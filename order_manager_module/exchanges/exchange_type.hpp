/**============================================================================
Name        : exchange_type.hpp
Created on  : 01.09.2026
Author      : Andrei Tokmakov
Description : Defines the list of supported exchange types.
============================================================================**/

#pragma once

#include <cstdint>

namespace trading::exchanges
{
    enum class ExchangeType : uint8_t
    {
        Mock,
        Binance
    };
}
