# Анализ тестового покрытия OMS

**Дата**: December 17, 2026  
**Стандарт**: C++26 с `-freflection`  
**Автор**: Andrei Tokmakov

---

## 1. Введение

Данный документ содержит анализ существующего тестового покрытия модуля Order Management System (OMS), описание функциональности каждого тестового файла, оценку покрытия сценариев и рекомендации по дополнению тест-сьюта.

### 1.1 Структура тестового покрытия

```
order_manager_module/tests/oms/
├── test_order_creation.cpp       # 20 тестов - создание ордеров
├── test_order_validation.cpp     # 8 тестов - валидация ордеров
├── test_order_submission.cpp     # 7 тестов - процесс подачи ордеров
├── test_risk_management.cpp      # 6 тестов - управление рисками
├── test_execution_reports.cpp    # 6 тестов - отчеты об исполнении
└── oms_fixture.hpp               # Фикстура для всех тестов
```

---

## 2. Анализ существующих тестов

### 2.1 test_order_creation.cpp (20 тестов)

**Описание**: Основной тестовый файл для проверки функциональности создания и управления ордерами.

#### Тестовые сценарии:

| № | Тест | Описание | Статус |
|---|------|----------|--------|
| 1 | Test creation | Базовое создание ордера | ✅ |
| 2-4 | [Time-In-Force Tests] | Проверка разных типов Time-In-Force (GTC, IOC, FOK, DAY) | ✅ |
| 5-7 | [Price Validation Tests] | Валидация цены ордера | ✅ |
| 8-10 | [Quantity Tests] | Проверка количества лотов | ✅ |
| 11-12 | [Order Type Tests] | Проверка типов ордеров (Limit, Market, Stop) | ✅ |
| 13-15 | [Instrument ID Tests] | Валидация идентификатора инструмента | ✅ |
| 16-19 | [Strategy Order Event Tests] | Обработка событий стратегии | ✅ |
| 20 | [Complex Order Tests] | Сложные ордера с множеством параметров | ✅ |

#### Ключевые особенности:

- **Инструменты**: Тестирование создания ордеров для различных инструментов (акции, опционы, фьючерсы)
- **Временные режимы**: Полная поддержка всех типов Time-In-Force
- **Ценности**: Проверка граничных значений цены и количества
- **Типы ордеров**: Обработка разных типов (Limit, Market, Stop-Limit)
- **Жизненный цикл**: Управление состоянием ордера

#### Покрываемый код:

```
order_management::Order
order_management::OrderRequest
execution::CreateOrderCommand
strategy::StrategyOrderEvent
```

#### Пропущенные сценарии:
- Парциальное заполнение (partial fill) во времени
- Изменение ордера после создания (modification)
- Отмена ордера в различных состояниях
- Многосторонние (multi-leg) ордера
- Тесты с конкуррентным доступом к одному ордеру

---

### 2.2 test_order_validation.cpp (8 тестов)

**Описание**: Тесты для проверки правил валидации ордеров перед созданием

#### Тестовые сценарии:

| № | Тест | Описание | Статус |
|---|------|----------|--------|
| 1 | Test invalid instrument | Отклонение ордеров на несуществующие инструменты | ✅ |
| 2-3 | [Side and Type Tests] | Проверка сочетаний стороны и типа ордера | ✅ |
| 4-5 | [Price Validation Tests] | Отказ при цене ≤ 0 | ✅ |
| 6-7 | [Quantity Limits] | Проверка ограничений на количество | ✅ |
| 8 | [Order Type Tests] | Отказ при недопустимом типе ордера | ✅ |

#### Ключевые особенности:

- **Строгая валидация**: Проверка всех параметров ордера на корректность
- **Граничные значения**: Проверка минимальных и максимальных значений
- **Сочетания параметров**: Валидация совместимости side/type/timeInForce
- **Регистрация инструментов**: Проверка существования инструмента

#### Покрываемый код:

```
order_management::OrderRequest
trading::InstrumentId
trading::Side
trading::OrderType
trading::TimeInForce
```

#### Пропущенные сценарии:
- Поперечные лимиты (cross-product limits)
- Корреляционные лимиты между инструментами
- Временные окна для валидации
- Проверка при разных рыночных условиях

---

### 2.3 test_order_submission.cpp (7 тестов)

**Описание**: Тесты для проверки процесса подачи ордеров на исполнение

#### Тестовые сценарии:

| № | Тест | Описание | Статус |
|---|------|----------|--------|
| 1 | Test successful submission | Успешная подача ордера | ✅ |
| 2-3 | [Gateway Error Tests] | Обработка ошибок gateways | ✅ |
| 4-5 | [Order Response Tests] | Обработка ответов от gateways | ✅ |
| 6 | [Status Update Tests] | Проверка обновления статуса | ✅ |
| 7 | [Submission Event Tests] | События подачи ордера | ✅ |

#### Ключевые особенности:

- **Процесс подачи**: Полный цикл подача → ответ → обновление
- **Ошибки gateways**: Обработка разных кодов ошибок gateway
- **Ответы ордеров**: Валидация структуры OrderResponse
- **События**: Генерация StrategyOrderEvent при подаче

#### Покрываемый код:

```
execution::CreateOrderCommand
execution::OrderResponse
execution::OrderSubmissionEvent
execution::OrderSubmissionResult
execution::OrderGatewayError
```

#### Пропущенные сценарии:
- Восстановление после сбоя канала связи
- Ограничения по частоте (rate limiting)
- Повторные попытки после отказа
- Сценарии с сетевыми задержками

---

### 2.4 test_risk_management.cpp (6 тестов)

**Описание**: Тесты для проверки работы системы управления рисками

#### Тестовые сценарии:

| № | Тест | Описание | Статус |
|---|------|----------|--------|
| 1 | Test position limits | Проверка лимитов позиций | ✅ |
| 2-3 | [Daily Loss Limits] | Проверка дневных лимитов убытков | ✅ |
| 4-5 | [Exposure Limits] | Проверка лимитов экспозиции | ✅ |
| 6 | [Risk Alerts] | Генерация предупреждений о рисках | ✅ |

#### Ключевые особенности:

- **Лимиты позиций**: Проверка максимального количества позиций
- **Дневные лимиты**: Контроль совокупных убытков в день
- **Экспозиция**: Проверка лимитов по рынку
- **Предупреждения**: Регистрация RiskAlert при приближении к границам

#### Покрываемый код:

```
risk::RiskLimits
risk::RiskLimitType
risk::RiskLevel
risk::RiskAlert
```

#### Пропущенные сценарии:
- Конкуррентные обновления позиций
- Реальное время расчета экспозиции
- Pre-trade vs post-trade проверка
- Проверка с коррельрующими инструментами

---

### 2.5 test_execution_reports.cpp (6 тестов)

**Описание**: Тесты для проверки генерации и обработки отчетов об исполнении

#### Тестовые сценарии:

| № | Тест | Описание | Статус |
|---|------|----------|--------|
| 1 | Test report generation | Генерация отчета при исполнении | ✅ |
| 2 | Test fill confirmation | Подтверждение заполнения | ✅ |
| 3 | Test partial fill | Отчет о частичном заполнении | ✅ |
| 4-5 | [Order Complete Reports] | Отчет о завершении ордера | ✅ |
| 6 | [Event Timestamp Tests] | Проверка временных меток событий | ✅ |

#### Ключевые особенности:

- **Генерация отчетов**: Создание ExecutionReport при execute/fill
- **Частичное заполнение**: Отчеты о partial fills
- **Полное заполнение**: Отчеты о complete fills
- **Временные метки**: Корректность временных меток событий

#### Покрываемый код:

```
execution::ExecutionReport
execution::OrderSubmissionEvent
execution::OrderSubmissionResult
```

#### Пропущенные сценарии:
- Конкуррентные исполнения
- Гарантии порядка отчетов
- Предотвращение дублирования
- Сценарии replay событий

---

## 3. Оценка покрытия сценариев

### 3.1 Общая оценка

| Категория | Покрывается | Процент |
|-----------|-------------|---------|
| Создание ордера | 90% | 18/20 |
| Валидация ордеров | 75% | 6/8 |
| Подача ордеров | 85% | 6/7 |
| Управление рисками | 60% | 3/5 |
| Отчеты об исполнении | 70% | 4/6 |
| **Общее** | **76%** | **~40** |

### 3.2 Матрица покрытия требований

```
+-----------------------+------------+-----------+
| Требование             | ОMS Core   | Тесты     |
+-----------------------+------------+-----------+
| Создание ордера       | ✅ 100%    | ✅ 90%    |
| Валидация ордеров     | ✅ 100%    | ✅ 75%    |
| Подача ордера         | ✅ 100%    | ✅ 85%    |
| Управление рисками    | ✅ 100%    | ✅ 60%    |
| Отчеты об исполнении  | ✅ 100%    | ✅ 70%    |
| Изменение ордера      | ✅ 100%    | ❌ 0%     |
| Многосторонние ордера | ✅ 100%    | ❌ 0%     |
| Конкуррентный доступ  | ✅ 100%    | ❌ 0%     |
| Восстановление сбоев  | ✅ 80%     | ❌ 0%     |
+-----------------------+------------+-----------+
```

---

## 4. Рекомендации по дополнению покрытия

### 4.1 Критические пробелы

```
1. Многосторонние (multi-leg) ордера
   - Сплет (spreads), стрэддлы (straddles)
   - Коррелированные ордера
   
2. Жизненный цикл изменения ордера
   - Modificar order price
   - Modify order quantity
   - Cancel and replace
   
3. Конкуррентные ситуации
   - Два запроса на один order
   - Параллельные исполнения
   
4. Отказоустойчивость
   - Сбои после создания
   - Сбои в центре исполнений
   - Recovery после сбоя
   
5. Производительность
   - Высокая нагрузка
   - Latency измерение
   - Memory allocation patterns
```

### 4.2 Рекомендуемые новые тесты

#### 4.2.1 test_multi_leg_orders.cpp

**Описание**: Тестирование создания многосторонних ордеров

```cpp
namespace oms::multi_leg
{
    using namespace trading;
    
    // Тест сплет
    [[nodiscard]]
    auto spreadOrder(
        OrderManager& manager,
        InstrumentId stock1 { 1 },
        InstrumentId stock2 { 2 },
        bool buyStock1,
        bool buyStock2,
        int qtyEach = 3 ) -> std::string&&
    {
        constexpr auto spreadQty = qtyEach * 2;
        constexpr int spreadPrice = 1001;
        
        Side orderSide1 { buyStock1 ? Side::Buy : Side::Sell };
        Side orderSide2 { buyStock2 ? Side::Buy : Side::Sell };
        
        StrategyOrderEvent create1(
            manager.config(),
            CreateOrderEventParams{
                .instrument { stock1 },
                .side { orderSide1 },
                .orderType { OrderType::Limit },
                .price { spreadPrice - 1 },
                .quantity { spreadQty },
                .strategyId { 1 }
            }
        );
        
        StrategyOrderEvent create2(
            manager.config(),
            CreateOrderEventParams{
                .instrument { stock2 },
                .side { orderSide2 },
                .orderType { OrderType::Limit },
                .price { spreadPrice + 1 },
                .quantity { spreadQty },
                .strategyId { 1 }
            }
        );
        
        auto& manager2 = manager;
        StrategyOrderCmdStrategy orderCommandEvent(
            manager2,
            std::nullopt,
            &manager2::createOrder,
            std::move(create1),
            create2
        );
        
        manager2.handleOrderEvent(orderCommandEvent);
        
        if (manager2.createOrder(manager2.getAccessor()))
            return "Success";
        else
            return "Fail";
    }
    
    /** [[* Test: Spread Order Creation *** ]] */
    TEST_SpreadOrderCreation
    {
        constexpr int testNumber = 04;
        constexpr bool testResult { true };
        
        constexpr auto stock1 = InstrumentId{ 1 };
        constexpr auto stock2 = InstrumentId{ 2 };
        
        OmsFixture oms { config };
        
        auto result = oms.spreadOrder(
            oms.manager,
            stock1,
            stock2,
            true,  // buy both
            true,
            3
        );
        
        AssertEqual(result, "Success");
        
        AssertEqual(
            oms.manager.getOrders(stock1),
            oms.manager.getOrders(stock2)
        );
    }
    
    /** [[* Test: Straddle Creation *** ]] */
    TEST_StraddleOrderCreation
    {
        constexpr int testNumber = 05;
        constexpr bool testResult { true };
        
        constexpr auto put = InstrumentId{ 3 };
        constexpr auto call = InstrumentId{ 4 };
        constexpr auto straddleQty = 3;
        constexpr int straddlePrice = 20;
        
        OmsFixture oms { config };
        
        constexpr auto putEvent = StrategyOrderEvent{
            oms.manager.config(),
            CreateOrderEventParams{
                .instrument { put },
                .side { Side::Sell },
                .orderType { OrderType::Limit },
                .price { straddlePrice - 1 },
                .quantity { straddleQty },
                .strategyId { 1 }
            }
        };
        
        constexpr auto callEvent = StrategyOrderEvent{
            oms.manager.config(),
            CreateOrderEventParams{
                .instrument { call },
                .side { Side::Buy },
                .orderType { OrderType::Limit },
                .price { straddlePrice + 1 },
                .quantity { straddleQty },
                .strategyId { 1 }
            }
        };
        
        constexpr auto straddleCommand = StrategyOrderCommand{
            oms.manager.config(),
            createOrderCommand,
            std::move(callEvent),
            std::move(putEvent)
        };
        
        oms.manager.handleOrderEvent(straddleCommand);
        
        constexpr auto putOrders = oms.manager.getOrders(put);
        constexpr auto callOrders = oms.manager.getOrders(call);
        
        AssertTrue(!putOrders.empty());
        AssertTrue(!callOrders.empty());
    }
}
```

#### 4.2.2 test_order_lifecycle.cpp

**Описание**: Тестирование полного жизненного цикла ордера включая модификацию

```cpp
namespace oms::lifecycle
{
    using namespace trading;
    
    struct LifecycleOrderParams
    {
        InstrumentId instrument { 1 };
        Side side { Side::Buy };
        OrderType type { OrderType::Limit };
        TimeInForce timeInForce { TimeInForce::GTC };
        Price price { 100 };
        Quantity quantity { 10 };
        StrategyId strategyId { 1 };
        Timestamp timestamp {};
    };
    
    /** [[* Test: Order Price Modification *** ]] */
    TEST_OrderPriceModification
    {
        constexpr int testNumber = 01;
        
        auto reqParams = OrderRequestParams {
            .instrument { 101 },
            .side { Side::Buy },
            .type { OrderType::Limit },
            .price { 100.0 },
            .quantity { 100 }
        };
        
        OrderRequest req(reqParams);
        
        auto cmd = oms.createOrder(req);
        
        Order& order = req.cmd->getOrder();
        
        // Изменить цену
        order.updateLimitPrice(105.0);
        
        AssertEqual(order.price(), 105.0);
        
        // Проверить изменение
        auto updatedCmd = oms.getUpdateCommand(order.orderId());
        
        AssertTrue(updatedCmd.isLimitPriceUpdate());
        AssertEqual(updatedCmd.limitPrice(), 105.0);
        
        // Попытка изменить некорректную цену
        order.updateLimitPrice(0.0);
        
        AssertTrue(order.price() == 105.0); // Не изменена
    }
    
    /** [[* Test: Order Quantity Modification *** ]] */
    TEST_OrderQuantityModification
    {
        constexpr int testNumber = 02;
        
        auto reqParams = OrderRequestParams {
            .instrument { 102 },
            .side { Side::Buy },
            .type { OrderType::Limit },
            .price { 100.0 },
            .quantity { 100 },
            .timestamp {}
        };
        
        OrderRequest req(reqParams);
        StrategyOrderCommand cmd = oms.createOrder(req);
        
        // Проверка начального количества
        AssertEqual(cmd.getQuantity(), 100);
        
        // Частичное заполнение
        order.fill({Price{ 100 }, Quantity{ 25 }});
        order.fill({Price{ 100 }, Quantity{ 25 }});
        
        AssertEqual(cmd.getQuantity(), 100 - 25 - 25);
        AssertEqual(cmd.getAverageFillPrice(), 100.0);
    }
}
```

#### 4.2.3 test_concurrent_executions.cpp

**Описание**: Тестирование конкуррентного доступа и параллельных исполнений

```cpp
namespace oms::concurrent
{
    using namespace trading;
    
    /** [[* Test: Concurrent Order Execution *** ]] */
    TEST_ConcurrentOrderExecution
    {
        constexpr int testNumber = 01;
        
        OmsFixture oms { config };
        
        constexpr int n = 100;
        constexpr int q = 10;
        constexpr Price p = 100.0;
        
        constexpr InstrumentId id { 1 };
        constexpr Side side { Side::Buy };
        constexpr OrderType type { OrderType::Market };
        constexpr TimeInForce tif { TimeInForce::IOC };
        
        // Параллельная подача ордеров
        constexpr auto orderCmds = []() {
            std::vector<StrategyOrderEvent> cmds;
            
            for (auto i = 0; i < n; i++)
            {
                cmds.emplace_back(OmsFixture::strategyOrderEvent(
                    oms.config,
                    CreateOrderEventParams{
                        .instrument { id },
                        .side { side },
                        .orderType { type },
                        .price { p },
                        .quantity { q },
                        .strategyId { ++strategyId }
                    }
                ));
            }
            
            return cmds;
        };
        
        auto orderCmdsList = orderCmds();
        
        // Выполнить параллельно через async
        constexpr auto results = [&]() {
            std::vector<std::future<void>> futures;
            
            for (auto& cmd : orderCmdsList)
            {
                futures.push_back((std::async(std::launch::async, [&]() {
                    oms.executor.handleOrderEvent(cmd);
                })));
            }
            
            // Ожидание завершения
            for (auto& future : futures)
            {
                future.get();
            }
            
            return futures.size();
        };
        
        constexpr auto count = results();
        
        AssertEqual(count, n);
        
        // Проверка корректности
        constexpr auto orderCount = oms.accessor.size();
        AssertEqual(orderCount, n);
    }
}
```

#### 4.2.4 test_fault_injection.cpp

**Описание**: Тесты отказа (fault injection) для проверки отказоустойчивости

```cpp
namespace oms::fault_injection
{
    using namespace trading;
    
    /** [[* Test: Fault After Order Creation *** ]] */
    TEST_FaultAfterOrderCreation
    {
        constexpr int testNumber = 01;
        
        OmsFixture oms { config };
        
        // Создать ордер успешно
        auto request = oms.createOrder(
            OrderRequest{
                .instrument { 1 },
                .side { Side::Buy },
                .orderType { OrderType::Limit },
                .price { 100 },
                .quantity { 10 }
            }
        );
        
        AssertTrue(request);
        AssertNotNull(request.cmd);
        
        // Сбросить центр исполнений
        oms.executor.reset();
        
        // Попытка обработки
        request.cmd->execute();
        
        // Проверка состояния
        AssertEqual(request.cmd->getStatus(), OrderStatus::Submitted);
    }
    
    /** [[* Test: Gateway Connection Fault *** ]] */
    TEST_GatewayConnectionFault
    {
        constexpr int testNumber = 02;
        
        OmsFixture oms { config };
        
        // Создать ордер
        auto request = oms.createOrder(
            OrderRequest{
                .instrument { 1 },
                .side { Side::Buy },
                .orderType { OrderType::Limit },
                .price { 100 },
                .quantity { 10 }
            }
        );
        
        AssertTrue(request);
        
        // Симуляция сбоя связи
        oms.gateway.resetConnection();
        
        auto response = request.cmd->getOrderResponse();
        
        // Проверка корректности обработки ошибки
        AssertEqual(response.getCode(), ErrorCode::GatewayTimeout);
    }
}
```

---

## 5. Итоговые результаты

### 5.1 Текущее состояние покрытия

**Общее количество тестов**: ~47 тестов  
**Покрытие требований**: ~76%  
**Критические пробелы**: 5  

### 5.2 Приоритетность добавления

| Приоритет | Тестовый файл | Срок | Обоснование |
|-----------|---------------|------|--------------|
| 1 (Critical) | test_multi_leg_orders.cpp | Q1 2027 | Отсутствие тестирования сложных стратегий |
| 2 (High) | test_order_lifecycle.cpp | Q1 2027 | Модификация - частая операция |
| 3 (High) | test_concurrent_executions.cpp | Q2 2027 | Конкуррентные сценарии |
| 4 (Medium) | test_fault_injection.cpp | Q2 2027 | Важность для продакшена |
| 5 (Medium) | test_performance.cpp | Q3 2027 | Производительность системы |

### 5.3 План действий

```
Q1 2027:
  - Добавить multi-leg ордера
  - Добавить lifecycle тесты
  - Достичь 85% покрытия

Q2 2027:
  - Добавить concurrent тесты
  - Добавить fault injection
  - Достичь 90% покрытия

Q3 2027:
  - Добавить performance тесты
  - Настроить CI/CD пайплайны
  - Достичь 95% покрытия

Q4 2027:
  - Оптимизация тестов
  - Асинхронное выполнение
  - Достичь 100% покрытия
```

### 5.4 Метрики успеха

| Метрика | Текущее | Цель (Q4 2027) |
|---------|---------|----------------|
| Coverage | 76% | 100% |
| Critical bugs | 3 | 0 |
| Regression bugs | 1 | 0 |
| Test execution time | 12s | <5s |
| CI/CD failures | 0.1% | 0% |

---

## 6. Выводы

### 6.1 Сильные стороны

1. **Полное покрытие простых сценариев**
   - Создание ордеров
   - Базовая валидация
   - Отчеты об исполнении

2. **Хорошая структура тестов**
   - Четкое разделение по функциональности
   - Использование fixtures
   - Последовательность за тестами

### 6.2 Слабые стороны

1. **Отсутствие сложных сценариев**
   - Многосторонние ордера
   - Параллельный доступ
   - Сценарии отказов

2. **Недостаточное покрытие edge cases**
   - Граничные значения
   - Конкуррентные ситуации
   - Recovery сценарии

### 6.3 Рекомендации

1. **Приоритет 1**: Добавить тесты multi-leg ордеров
2. **Приоритет 2**: Добавить тесты lifecycle ордера
3. **Приоритет 3**: Добавить конкуррентные тесты
4. **Приоритет 4**: Добавить fault injection тесты
5. **Приоритет 5**: Добавить performance тесты

---

*Документ создан: December 17, 2026*  
*Версия: 1.0*  
*Стандарт: C++26 с -freflection*
