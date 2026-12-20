# OMS Test Plan

Я бы разделил тестирование OMS на функциональные группы, соответствующие её ответственности. Важно проверять не только изменение внутреннего состояния `Order`, но и согласованность трёх результатов:

1. Состояние OMS.
2. Команды, отправленные в Execution.
3. События, опубликованные для Strategy.

Ниже полный список тестов, который предлагаю использовать как план реализации.

## 1. Order Creation

Проверяем создание новых ордеров и регистрацию их в OMS.

| Test | Что проверяем |
|---|---|
| `testValidOrderCreation` | Создание корректного ордера. Проверяем все поля Order, статус PendingNew и публикацию CreateOrderCommand. |
| `testOrderIdIncrement` | Каждому новому ордеру присваивается уникальный OrderId. |
| `testMultipleOrdersCreation` | OMS корректно создаёт несколько ордеров последовательно. |
| `testOrderCreationEventPublished` | После регистрации ордера Strategy получает StrategyOrderEvent со статусом PendingNew. |
| `testCreateOrderCommandPublished` | После регистрации ордера Execution получает CreateOrderCommand с корректными параметрами. |
| `testCreatedOrderHasZeroFilledQuantity` | Новый ордер создаётся с нулевым filledQuantity. |
| `testCreatedOrderHasNoExchangeOrderId` | До получения ответа от Exchange у ордера отсутствует ExchangeOrderId. |
| `testCreatedOrderIsOpen` | Новый ордер находится в открытом состоянии. |
| `testOrderCreationDoesNotModifyPosition` | Создание ордера не изменяет текущую позицию. |

## 2. Order Validation

Проверяем валидацию входящих OrderRequest до создания ордера.

| Test | Что проверяем |
|---|---|
| `testInvalidInstrument` | InstrumentId = 0 отклоняется. |
| `testInvalidQuantity` | Quantity = 0 отклоняется. |
| `testNegativeQuantity` | Отрицательное количество отклоняется. |
| `testInvalidLimitPrice` | Limit Order с Price = 0 отклоняется. |
| `testNegativeLimitPrice` | Limit Order с отрицательной ценой отклоняется. |
| `testValidMarketOrder` | Корректный Market Order принимается без требования положительной Limit Price. |
| `testInvalidOrderType` | Неизвестный OrderType отклоняется, если такая проверка предусмотрена. |
| `testInvalidTimeInForce` | Недопустимый TimeInForce отклоняется, если такая проверка предусмотрена. |
| `testOrderIdNotConsumedOnValidationFailure` | Некорректный запрос не должен расходовать OrderId. |

Для последних двух проверок enum потребуется определить допустимые значения и правила валидации.

`testOrderIdNotConsumedOnValidationFailure` также проверяет, что после отклонённого запроса следующий валидный ордер получает ожидаемый OrderId.

## 3. Risk Management

Проверяем взаимодействие OMS с RiskManager.

| Test | Что проверяем |
|---|---|
| `testMaxOrderQuantityExceeded` | Ордер отклоняется при превышении maxOrderQuantity. |
| `testMaxOrderQuantityAccepted` | Ордер на максимально допустимое количество принимается. |
| `testMaxPositionQuantityExceeded` | Ордер отклоняется, если его исполнение может превысить maxPositionQuantity. |
| `testMaxPositionQuantityAccepted` | Ордер, не превышающий лимит позиции, принимается. |
| `testMaxNotionalExceeded` | Ордер отклоняется при превышении maxNotional. |
| `testMaxNotionalAccepted` | Ордер с допустимым Notional принимается. |
| `testRiskLimitsFromConfig` | OMS использует RiskLimits из конфигурации. |
| `testRiskRejectionEventPublished` | При отказе Risk Manager Strategy получает Rejected. |
| `testRiskRejectionDoesNotCreateOrder` | Отклонённый Risk Manager запрос не регистрируется в orders. |
| `testRiskRejectionDoesNotPublishExecutionCommand` | Для отклонённого запроса не публикуется CreateOrderCommand. |
| `testOrderIdNotConsumedOnRiskRejection` | Отклонение Risk Manager не должно расходовать OrderId. |

Отдельно стоит проверить Buy и Sell: они по-разному влияют на позицию.

`testOrderIdNotConsumedOnRiskRejection` также проверяет, что после отклонённого Risk Manager запроса следующий валидный ордер получает ожидаемый OrderId.

## 4. Order Submission

Проверяем обработку результатов отправки ордера через Execution.

| Test | Что проверяем |
|---|---|
| `testOrderSubmissionSuccess` | Успешный ответ Exchange переводит ордер в New. |
| `testOrderSubmissionRejected` | Отказ Exchange переводит ордер в Rejected. |
| `testOrderSubmissionExchangeOrderId` | OMS сохраняет полученный ExchangeOrderId. |
| `testOrderSubmissionEventPublished` | Strategy получает событие об изменении статуса после ACK. |
| `testSubmissionErrorHandling` | OMS корректно обрабатывает различные ErrorCode. |
| `testUnknownOrderSubmission` | Результат отправки для неизвестного OrderId не изменяет состояние других ордеров. |
| `testDuplicateSubmissionResult` | Повторный результат отправки не приводит к некорректному изменению состояния. |

## 5. Execution Reports

Одна из наиболее важных групп. Проверяем обработку ExecutionReport от биржи.

| Test | Что проверяем |
|---|---|
| `testExecutionReportNew` | ExecutionReport с ExecType::New переводит ордер в New. |
| `testPartialFill` | Частичное исполнение обновляет filledQuantity и статус. |
| `testFullFill` | Полное исполнение переводит ордер в Filled. |
| `testMultiplePartialFills` | Несколько исполнений корректно накапливают filledQuantity. |
| `testPartialFillThenFullFill` | Последовательность PartialFill → Filled работает корректно. |
| `testExecutionReportUnknownOrder` | Отчёт для неизвестного OrderId не изменяет состояние OMS. |
| `testDuplicateExecutionReport` | Повторный ExecutionReport не должен повторно учитывать исполнение. |
| `testOutOfOrderExecutionReports` | Отчёты, пришедшие не по порядку, обрабатываются корректно согласно правилам sequence number. |
| `testTradeCorrection` | ExecType::TradeCorrect корректирует ранее учтённое исполнение. |
| `testTradeCancel` | ExecType::TradeCancel отменяет ранее учтённое исполнение. |
| `testExecutionReportSetsExchangeOrderId` | OMS корректно сохраняет и обрабатывает ExchangeOrderId из отчёта. |
| `testExecutionReportStatusConsistency` | Статус ордера согласован с cumulativeQuantity и leavesQuantity. |

Для Duplicate, TradeCorrect и TradeCancel важно сначала определить правила идемпотентности и идентификации Execution ID. Сейчас в `ExecutionReport` есть `executionId`, но одной его наличия недостаточно — OMS должна хранить информацию об уже обработанных исполнениях.

## 6. Position Management

Проверяем корректность позиции после исполнения ордеров.

| Test | Что проверяем |
|---|---|
| `testPositionAfterBuy` | Покупка увеличивает Long Position. |
| `testPositionAfterSell` | Продажа уменьшает позицию или формирует Short Position. |
| `testPositionAfterPartialFill` | Частичное исполнение изменяет позицию на фактически исполненное количество. |
| `testPositionAfterMultipleFills` | Несколько исполнений корректно изменяют позицию. |
| `testPositionAveragePrice` | Средняя цена входа рассчитывается правильно. |
| `testPositionRealizedPnl` | Реализованный PnL корректно рассчитывается при закрытии позиции. |
| `testPositionLongToFlat` | Продажа закрывает Long Position. |
| `testPositionLongToShort` | Продажа сверх Long Position формирует Short Position. |
| `testPositionShortToFlat` | Покупка закрывает Short Position. |
| `testPositionShortToLong` | Покупка сверх Short Position формирует Long Position. |
| `testPositionIsolationByInstrument` | Исполнения разных инструментов не влияют на позиции друг друга. |

## 7. Order Cancellation

Проверяем жизненный цикл отмены ордера.

| Test | Что проверяем |
|---|---|
| `testOrderCancellation` | Валидный Cancel переводит ордер в PendingCancel и публикует CancelOrderCommand. |
| `testOrderCancellationSuccess` | Успешный ответ Exchange переводит ордер в Canceled. |
| `testOrderCancellationRejected` | Отказ Exchange возвращает ордер в соответствующий предыдущий статус. |
| `testCancelUnknownOrder` | Отмена неизвестного OrderId отклоняется. |
| `testCancelAlreadyCanceledOrder` | Повторная отмена Canceled ордера обрабатывается корректно. |
| `testCancelFilledOrder` | Отмена полностью исполненного ордера не отправляется на Exchange. |
| `testCancelPendingNewOrder` | Отмена ордера в PendingNew обрабатывается согласно определённой политике. |
| `testCancelPartiallyFilledOrder` | Частично исполненный ордер можно отменить, сохранив filledQuantity. |
| `testCancelStrategyOwnership` | Strategy не может отменить ордер, принадлежащий другой Strategy. |
| `testCancelExchangeOrderId` | CancelOrderCommand содержит правильный ExchangeOrderId. |

Последний тест особенно важен вместе с проверкой Strategy ownership: OMS должна контролировать, какая Strategy владеет ордером.

## 8. Order Replacement

Проверяем изменение существующих ордеров.

| Test | Что проверяем |
|---|---|
| `testOrderReplacePrice` | Изменение цены ордера. |
| `testOrderReplaceQuantity` | Изменение количества ордера. |
| `testOrderReplacePriceAndQuantity` | Одновременное изменение цены и количества. |
| `testOrderReplaceSuccess` | Успешный Replace переводит ордер в соответствующий новый статус. |
| `testOrderReplaceRejected` | Отказ Exchange восстанавливает корректный статус и исходные параметры. |
| `testReplaceUnknownOrder` | Изменение неизвестного ордера отклоняется. |
| `testReplaceFilledOrder` | Нельзя изменить полностью исполненный ордер. |
| `testReplaceCanceledOrder` | Нельзя изменить отменённый ордер. |
| `testReplacePartiallyFilledOrder` | Изменение частично исполненного ордера учитывает уже исполненное количество. |
| `testReplaceQuantityBelowFilledQuantity` | Нельзя установить Quantity меньше уже исполненного количества. |
| `testReplaceStrategyOwnership` | Strategy не может изменить чужой ордер. |
| `testReplaceExchangeOrderId` | ReplaceOrderCommand содержит правильный ExchangeOrderId. |

## 9. Mass Operations

Проверяем массовые операции над ордерами.

| Test | Что проверяем |
|---|---|
| `testCancelAll` | Отменяются все подходящие открытые ордера. |
| `testCancelAllByInstrument` | Отменяются только ордера указанного инструмента. |
| `testCancelAllBySide` | Отменяются только Buy или Sell ордера. |
| `testCancelAllByStrategy` | Отменяются только ордера указанной Strategy. |
| `testCancelAllCombinedFilter` | Одновременно работают несколько фильтров. |
| `testMassReplace` | Изменяются все подходящие открытые ордера. |
| `testMassReplaceByInstrument` | Mass Replace ограничивается инструментом. |
| `testMassReplaceByStrategy` | Mass Replace ограничивается Strategy. |
| `testMassReplaceIgnoresClosedOrders` | Закрытые ордера не изменяются. |

## 10. Order State Machine

Отдельно проверяем допустимость переходов между состояниями.

| Test | Что проверяем |
|---|---|
| `testPendingNewToNew` | PendingNew → New. |
| `testPendingNewToRejected` | PendingNew → Rejected. |
| `testNewToPartiallyFilled` | New → PartiallyFilled. |
| `testPartiallyFilledToFilled` | PartiallyFilled → Filled. |
| `testNewToPendingCancel` | New → PendingCancel. |
| `testPendingCancelToCanceled` | PendingCancel → Canceled. |
| `testPendingCancelToNew` | PendingCancel → New при отказе Cancel. |
| `testNewToPendingReplace` | New → PendingReplace. |
| `testPendingReplaceToNew` | PendingReplace → New после успешного Replace. |
| `testPendingReplaceRejected` | Восстановление состояния после отказа Replace. |
| `testTerminalStateImmutability` | Filled, Canceled, Rejected, Expired не переходят в некорректные состояния. |

Здесь важно: часть переходов может зависеть от того, как биржа формирует Execution Reports. Поэтому тестировать нужно не только отдельные методы, но и последовательности событий.

## 11. Strategy Event Publishing

Проверяем публичный контракт OMS → Strategy.

| Test | Что проверяем |
|---|---|
| `testStrategyEventOnOrderCreation` | Strategy получает PendingNew. |
| `testStrategyEventOnSubmissionSuccess` | Strategy получает New. |
| `testStrategyEventOnSubmissionReject` | Strategy получает Rejected. |
| `testStrategyEventOnPartialFill` | Strategy получает уведомление о PartialFill. |
| `testStrategyEventOnFullFill` | Strategy получает уведомление о Filled. |
| `testStrategyExecutionEventPublished` | Strategy получает StrategyExecutionEvent с корректным ExecutionReport. |
| `testNoEventForUnknownOrder` | Неизвестный ордер не генерирует ложных событий для Strategy. |
| `testStrategyEventOrder` | События публикуются в ожидаемом порядке. |

Здесь стоит отдельно проверить, что `StrategyOrderEvent` и `StrategyExecutionEvent` не дублируют друг друга по смыслу.

## 12. Robustness и Edge Cases

Проверяем устойчивость OMS к неожиданным входным событиям.

| Test | Что проверяем |
|---|---|
| `testUnknownExecutionResult` | Неизвестный результат не приводит к повреждению состояния. |
| `testZeroExecutionQuantity` | Нулевое исполнение обрабатывается корректно. |
| `testNegativeExecutionQuantity` | Некорректное количество исполнения не принимается. |
| `testExecutionQuantityExceedsOrderQuantity` | Нельзя исполнить больше исходного количества ордера. |
| `testCumulativeQuantityMismatch` | Несогласованность LastQty и CumQty обрабатывается согласно контракту. |
| `testInvalidExecutionPrice` | Некорректная цена исполнения не изменяет позицию. |
| `testExecutionForRejectedOrder` | Поздний ExecutionReport для Rejected ордера обрабатывается безопасно. |
| `testExecutionForCanceledOrder` | Позднее исполнение после Cancel обрабатывается корректно. |
| `testExecutionForExpiredOrder` | Позднее исполнение после Expired обрабатывается корректно. |
| `testMultipleUnknownReports` | Серия неизвестных отчётов не повреждает OMS. |

Последние три сценария особенно важны для реальной биржевой интеграции: Cancel ACK и Execution Report могут приходить в неожиданном порядке.

---

# Рекомендуемый порядок реализации

Я бы не реализовывал все группы подряд без приоритизации.

Для HFT OMS предлагаю такой порядок:

| Приоритет | Группа | Причина |
|---|---|---|
| P0 | Order Creation | Базовая функциональность |
| P0 | Order Validation | Защита от некорректных команд |
| P0 | Risk Management | Защита торговой системы |
| P0 | Order Submission | Обработка ACK / Reject |
| P0 | Execution Reports | Корректность исполнения |
| P0 | Position Management | Корректность позиции |
| P1 | Order Cancellation | Управление жизненным циклом |
| P1 | Order Replacement | Изменение активных ордеров |
| P1 | Order State Machine | Проверка допустимых переходов |
| P1 | Strategy Event Publishing | Проверка коммуникационного контракта |
| P1 | Mass Operations | Массовое управление ордерами |
| P2 | Robustness | Нестандартные и ошибочные сценарии |

## Несколько важных замечаний

Я бы выделил четыре направления, которым стоит уделить особое внимание.

**1. Idempotency**

Execution Reports могут дублироваться. Повторный Trade не должен повторно увеличивать Position и PnL.

**2. Event ordering**

OMS должна корректно обрабатывать последовательность Execution Reports, Cancel ACK и Replace ACK, в том числе при неожиданных перестановках.

**3. Order ownership**

Strategy не должна иметь возможности управлять чужими ордерами. Это особенно важно для `Cancel`, `Replace` и массовых операций.

**4. Consistency**

После каждого Execution Report должны быть согласованы:

- `Order::filledQuantity`;
- `Order::status`;
- `PositionManager`;
- события, опубликованные для Strategy.

---

# Итог

Это будет достаточно серьёзный набор функциональных тестов для OMS.

Я бы пока не добавлял сюда отдельные Performance Tests, Thread Safety Tests и Recovery Tests. Их лучше оформить в самостоятельные группы:

- `oms_performance_tests`;
- `oms_concurrency_tests`;
- `oms_recovery_tests`.

Особенно Recovery & Reconciliation заслуживает отдельного набора тестов: потерянный ACK, повторное подключение к Exchange, восстановление из Journal и сверка локального состояния с биржевым.

**Моя рекомендация:** сначала полностью закрыть P0, не переходя к массовым операциям и редким edge cases. Это даст нам проверенную основу OMS, на которую уже можно наращивать остальные сценарии.