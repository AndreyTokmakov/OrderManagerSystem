/**============================================================================
Name        : quantity.hpp
Created on  : 15.08.2026
Author      : Andrei Tokmakov
Description : quantity.hpp
============================================================================**/

#pragma once

#include "scaled_value.hpp"

namespace trading
{
    class Quantity final : public details::ScaledValue<Quantity>
    {
    public:
        using details::ScaledValue<Quantity>::ScaledValue;
    };
}
