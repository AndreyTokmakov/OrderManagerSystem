/**============================================================================
Name        : execution_work_item.hpp
Created on  : 25.08.2026
Author      : Andrei Tokmakov
Description : Work items processed by the execution worker.
============================================================================**/

#pragma once

#include "execution_report.hpp"
#include "order_management/model/order.hpp"
#include "order_management/model/gateway_event.hpp"

#include <variant>

namespace trading::execution
{
    using ExecutionWorkItem = std::variant<
        order_management::OrderRequest,
        order_management::OrderCancelRequest,
        //order_management::OrderReplaceRequest,
        ExecutionReport
    >;
}
