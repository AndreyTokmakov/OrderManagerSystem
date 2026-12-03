/**============================================================================
Name        : exchange_factory.hpp
Created on  : 31.08.2026
Author      : Andrei Tokmakov
Description : exchange_factory.hpp
============================================================================**/

#pragma once

#include "config/config.hpp"
#include "execution/model/execution_work_item.hpp"
#include "order_management/interfaces/order_gateway.hpp"
#include "execution/interfaces/execution_report_source.hpp"

namespace trading::exchanges
{
    struct IExchangeFactory
    {
        virtual ~IExchangeFactory() = default;

        [[nodiscard]]
        virtual std::unique_ptr<order_management::IOrderGateway>
        createOrderGateway(const config::Config& config) const noexcept = 0;

        [[nodiscard]]
        virtual std::unique_ptr<execution::IExecutionReportSource>
        createExecutionReportSource(const config::Config& config) const noexcept = 0;

    };
}
