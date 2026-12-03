/**============================================================================
Name        : exchange_factory_registry.hpp
Created on  : 31.08.2026
Author      : Andrei Tokmakov
Description : exchange_factory_registry.hpp
============================================================================**/

#pragma once

#include "exchange_type.hpp"
#include "exchange_factory.hpp"
#include "network/network_runtime.hpp"

#include <memory>

namespace trading::exchanges
{
    struct ExchangeFactoryRegistry final
    {
        [[nodiscard]]
        static std::unique_ptr<IExchangeFactory>
        createFactory(ExchangeType exchangeType,
                      networking::NetworkRuntime& networkRuntime);
    };
}

