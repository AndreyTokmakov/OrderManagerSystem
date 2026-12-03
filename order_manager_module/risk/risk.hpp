/**============================================================================
Name        : risk.hpp
Created on  : 18.08.2026
Author      : Andrei Tokmakov
Description : risk.hpp
============================================================================**/

#pragma once

#include <cstdint>


namespace trading::risk
{
    enum class RiskResult: uint8_t
    {
        Accepted,
        Rejected
    };

    enum class RiskReason: uint8_t
    {
        None,
        MaxOrderQuantity,
        MaxPositionQuantity,
        MaxNotional
    };
}
