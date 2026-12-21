cmake_minimum_required(VERSION 3.16 FATAL_ERROR)
set(CMAKE_CXX_STANDARD 26)

project(order_manager_module)
set(PROJECT_VERSION 1.0.0.0)
project(${PROJECT_NAME} VERSION ${PROJECT_VERSION} LANGUAGES CXX)

add_compile_options(-c -Wall -O3 -std=c++26)

set(PROJECT_DIR       ${CMAKE_SOURCE_DIR}/${PROJECT_NAME})
set(SOURCES           ${PROJECT_DIR})
set(EXCHANGES         ${SOURCES}/exchanges)
set(CORE              ${SOURCES}/core)
set(CONFIG            ${SOURCES}/config)
set(ORDER_MANAGEMENT  ${SOURCES}/order_management)
set(OMS               ${SOURCES}/oms)
set(LOGGING           ${SOURCES}/logging)
set(RISK              ${SOURCES}/risk)
set(POSITION          ${SOURCES}/position)
set(METRICS           ${SOURCES}/metrics)
set(NETWORK           ${SOURCES}/network)
set(TESTS             ${SOURCES}/tests)

# SPD Log
include_directories(${THIRD_PARTY_DIR}/spdlog/include)

# Nlohmann JSON
include_directories(${THIRD_PARTY_DIR}/json/include)


include_directories(${SOURCES})
include_directories(${TESTS})

add_executable(${PROJECT_NAME}
        main.cpp

        ${CORE}/price.hpp
        ${CORE}/quantity.hpp
        ${CORE}/instrument.hpp
        ${CORE}/timestamp.hpp
        ${CORE}/types.hpp
        ${CORE}/types.cpp

        ${CONFIG}/config.hpp
        ${CONFIG}/json_config_loader.hpp
        ${CONFIG}/json_config_loader.cpp
        ${CONFIG}/config_utils.cpp
        ${CONFIG}/config_utils.hpp

        ${EXCHANGES}/exchange_type.hpp
        ${EXCHANGES}/exchange_factory.hpp
        ${EXCHANGES}/exchange_factory_registry.hpp
        ${EXCHANGES}/exchange_factory_registry.cpp

        ${EXCHANGES}/mock_exchange/mock_exchange_factory.hpp
        ${EXCHANGES}/mock_exchange/mock_exchange_factory.cpp
        ${EXCHANGES}/mock_exchange/mock_order_gateway.cpp
        ${EXCHANGES}/mock_exchange/mock_order_gateway.cpp

        ${LOGGING}/logger.hpp
        ${LOGGING}/spdlog_logger.hpp
        ${LOGGING}/spdlog_logger.cpp
        ${LOGGING}/logger_factory.hpp
        ${LOGGING}/logger_factory.cpp

        ${NETWORK}/network_runtime.cpp
        ${NETWORK}/network_runtime.hpp

        ${RISK}/risk.hpp
        ${RISK}/risk_limits.hpp
        ${RISK}/risk_manager.hpp
        ${RISK}/risk_manager.cpp

        ${POSITION}/position.hpp
        ${POSITION}/position.cpp
        ${POSITION}/position_manager.hpp
        ${POSITION}/position_manager.cpp

        ${METRICS}/counter.hpp
        ${METRICS}/metrics.hpp
        ${METRICS}/metric_type.hpp
        ${METRICS}/metrics_collector.hpp
        ${METRICS}/metrics_collector.cpp

        ${ORDER_MANAGEMENT}/interfaces/order_gateway.hpp
        ${ORDER_MANAGEMENT}/model/order.hpp
        ${ORDER_MANAGEMENT}/order_management_system.cpp

        ${TESTS}/oms/test_order_validation.cpp
        ${TESTS}/oms/test_order_creation.cpp
        ${TESTS}/oms/test_risk_management.cpp
        ${TESTS}/oms/test_order_submission.cpp
        ${TESTS}/oms/test_execution_reports.cpp
        ${TESTS}/oms/test_order_lifecycle.cpp

        ${TESTS}/oms/test_order_modification.cpp

        # test_oms_events.cpp
        # test_mass_operations.cpp
        # test_position_management.cpp
        # test_robustness_edge_cases.cpp
        # test_strategy_events.cpp
)

TARGET_LINK_LIBRARIES(${PROJECT_NAME}
        pthread
        ${EXTRA_LIBS}
)