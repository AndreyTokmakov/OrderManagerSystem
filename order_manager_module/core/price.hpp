/**============================================================================
Name        : price.hpp
Created on  : 15.08.2026
Author      : Andrei Tokmakov
Description : price.hpp
============================================================================**/

#pragma once
#include "scaled_value.hpp"

namespace trading
{
    class Price final : public details::ScaledValue<Price>
    {
    public:
        using details::ScaledValue<Price>::ScaledValue;
    };
}
