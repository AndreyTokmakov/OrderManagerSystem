/**============================================================================
Name        : test_position_management.cpp
Created on  : 12.12.2026
Author      : Andrei Tokmakov
Version     : 1.0
============================================================================**

#include "oms_fixture.hpp"
#include "test_support/testing.hpp"

#include <cstddef>

namespace oms::position_management
{
    using namespace trading;
    using testing::AssertEqual;
    using testing::AssertTrue;

    using position::Position;
    using position::PositionStatus;

    /// Тест: Пустые позиции - счет позиции должен быть 0
    void testEmptyPositions()
    {
        tests::OmsFixture fixture;

        AssertEqual(fixture.orderCount(), std::size_t{0}, "Initial order count must be 0");
        AssertEqual(fixture.findPosition(InstrumentId{0}), nullptr, "Non-existent position must be nullptr");
    }

    /// Тест: Ордер на одно нога - позиция создается и заполняется
    void testSingleLegOrderCreatesPosition()
    {
        tests::OmsFixture fixture;

        fixture.sendStrategyCommand(trading::StrategyOrderCommand {
            OrderRequest{
                InstrumentId{1},
                Side::Buy,
                Quantity{100}
            }
        });

        fixture.run();

        AssertEqual(fixture.orderCount(), std::size_t{1}, "Order count must be 1");
        Position* pos = fixture.findPosition(InstrumentId{1});
        AssertTrue(pos != nullptr, "Position for instrument 1 must exist");
        AssertEqual(pos->quantity(), std::size_t{100}, "Position quantity must be 100");
        AssertEqual(pos->status(), PositionStatus::AcceptNew, "New position must accept new orders");
    }

    /// Тест: Несколько ордеров на одно нога - позиции суммируются
    void testMultipleLegsAggregatesToPosition()
    {
        tests::OmsFixture fixture;

        // Первый ордер - Buy 100
        fixture.sendStrategyCommand(trading::StrategyOrderCommand {
            OrderRequest{InstrumentId{1}, Side::Buy, Quantity{100}}
        });
        fixture.run();

        Position* pos1 = fixture.findPosition(InstrumentId{1});
        AssertEqual(pos1->quantity(), std::size_t{100}, "Initial quantity must be 100");

        // Второй ордер - Buy 50
        fixture.sendStrategyCommand(trading::StrategyOrderCommand {
            OrderRequest{InstrumentId{1}, Side::Buy, Quantity{50}}
        });
        fixture.run();

        Position* pos2 = fixture.findPosition(InstrumentId{1});
        AssertEqual(pos2->quantity(), std::size_t{150}, "Quantity must be aggregated to 150");
    }

    /// Тест: Отменяющий ордер - позиция уменьшается
    void testOffsettingOrderReducesPosition()
    {
        tests::OmsFixture fixture;

        // Создай позицию 100
        fixture.sendStrategyCommand(trading::StrategyOrderCommand {
            OrderRequest{InstrumentId{1}, Side::Buy, Quantity{100}}
        });
        fixture.run();

        Position* pos1 = fixture.findPosition(InstrumentId{1});
        AssertEqual(pos1->quantity(), std::size_t{100}, "Initial quantity must be 100");

        // Отмени 50 (Sell)
        fixture.sendStrategyCommand(trading::StrategyOrderCommand {
            OrderRequest{InstrumentId{1}, Side::Sell, Quantity{50}}
        });
        fixture.run();

        Position* pos2 = fixture.findPosition(InstrumentId{1});
        AssertEqual(pos2->quantity(), std::size_t{50}, "Position must be 50 after sell");
    }

    /// Тест: Смешанные нога - разные инструменти создают разные позиции
    void testMixedLegsCreatesSeparatePositions()
    {
        tests::OmsFixture fixture;

        // Buy 100 инструмент 1
        fixture.sendStrategyCommand(trading::StrategyOrderCommand {
            OrderRequest{InstrumentId{1}, Side::Buy, Quantity{100}}
        });
        fixture.run();

        Position* pos1 = fixture.findPosition(InstrumentId{1});
        AssertEqual(pos1->quantity(), std::size_t{100}, "Instrument 1 quantity must be 100");

        // Buy 200 инструмент 2
        fixture.sendStrategyCommand(trading::StrategyOrderCommand {
            OrderRequest{InstrumentId{2}, Side::Buy, Quantity{200}}
        });
        fixture.run();

        Position* pos2 = fixture.findPosition(InstrumentId{2});
        AssertEqual(pos2->quantity(), std::size_t{200}, "Instrument 2 quantity must be 200");

        // Позиция 1 должна остаться той же
        AssertEqual(pos1->quantity(), std::size_t{100}, "Instrument 1 quantity must still be 100");
    }

    /// Тест: Ордер удаляема после отмены позиции - отмена должна пройти без ошибок
    void testOrderRemovableAfterCancellation()
    {
        tests::OmsFixture fixture;

        // Создай позицию и отмени её
        fixture.sendStrategyCommand(trading::StrategyOrderCommand {
            OrderRequest{InstrumentId{1}, Side::Buy, Quantity{100}}
        });
        fixture.run();

        AssertEqual(fixture.orderCount(), std::size_t{1}, "Order count must be 1");

        fixture.sendStrategyCommand(trading::StrategyOrderCommand {
            OrderRequest{InstrumentId{1}, Side::Sell, Quantity{50}}
        });
        fixture.run();

        // Отмени оставшиеся 50
        // Позиция должна стать 0
        AssertEqual(fixture.findPosition(InstrumentId{1})->quantity(),
                    std::size_t{0}, "Position must be 0 after offset");
    }
}

/**
 * RUNNER
 * Скомпилировать и запустить:
 *   g++ test_position_management.cpp -I. -o test_position_management
 *   ./test_position_management
 *
 * В CMakeLists.txt добавить:
 *   ${TESTS}/oms/test_position_management.cpp
 */
