
**Этап 1. Gateway Events**

- Добавить модель `GatewayEvent`.
- Убрать прямые изменения `OrderManager` из callbacks.
- Обрабатывать Gateway Events внутри `OrderManagerModule`.
- Сохранить существующий `IOrderGateway`, изменяя его только при необходимости.

**Этап 2. Order State Machine**

- `PendingNew`;
- `New`;
- `PartiallyFilled`;
- `Filled`;
- `PendingCancel`;
- `Canceled`;
- `Rejected`;
- `Expired`.

Определить допустимые переходы и обработку противоречивых событий.

**Этап 3. Execution Processing**

- Определить семантику ExecutionReport.
- Добавить Execution ID.
- Добавить дедупликацию.
- Обеспечить корректное обновление cumulative quantity.
- Обрабатывать partial и full fills.

**Этап 4. Position и Risk**

- Устранить дублирование логики обновления позиции.
- Добавить Realized PnL.
- Добавить Working Exposure.
- Учитывать отмены и исполнения при пересчёте резервов.

**Этап 5. Mock Exchange и тестирование**

- Генерировать полноценные Execution Reports.
- Тестировать различные сценарии Order Lifecycle.
- Проверять идемпотентность и обработку повторных событий.
  лагаю реализовать первый эт