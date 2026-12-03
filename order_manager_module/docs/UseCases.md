# OMS — Execution Management: Problems & Use Cases

## Table of Contents

- [Execution Management](#execution-management)
- [Order State Consistency](#order-state-consistency)
- [Out-of-Order Events](#out-of-order-events)
- [Duplicate Executions](#duplicate-executions)
- [Partial Fills](#partial-fills)
- [Cancel/Fill Race](#cancelfill-race)
- [Replace/Fill Race](#replacefill-race)
- [Exchange Disconnect](#exchange-disconnect)
- [Order Recovery](#order-recovery)
- [Message Loss](#message-loss)
- [Backpressure](#backpressure)
- [Latency](#latency)
- [Order Rejection Handling](#order-rejection-handling)
- [Cancel Reject Handling](#cancel-reject-handling)
- [Replace Reject Handling](#replace-reject-handling)
- [Execution Correction](#execution-correction)
- [Trade Bust](#trade-bust)
- [Order Expiration](#order-expiration)
- [Unknown Order State](#unknown-order-state)
- [Order ID Management](#order-id-management)
- [Order Reconciliation](#order-reconciliation)
- [Risk Limit Breach](#risk-limit-breach)
- [Mass Cancel](#mass-cancel)
- [Trading Session Recovery](#trading-session-recovery)
- [Event Ordering & Sequencing](#event-ordering--sequencing)
- [Order Ownership](#order-ownership)

---

## Execution Management

### Problem

Execution Management отвечает за обработку результатов исполнения ордеров, полученных от биржи.

OMS должен принимать Execution Reports, интерпретировать их, обновлять внутреннее состояние ордеров и передавать информацию заинтересованным компонентам торговой системы.

### Основные задачи

- Принимать Execution Reports от Exchange Gateway.
- Обрабатывать Order Acknowledgements.
- Обрабатывать Order Rejections.
- Обрабатывать Partial Fills и Full Fills.
- Обрабатывать Cancel и Replace Confirmations.
- Обрабатывать Execution Corrections и Trade Busts.
- Обновлять Order State.
- Обновлять CumQty и LeavesQty.
- Рассчитывать Average Execution Price.
- Передавать информацию об исполнениях в Position Management.
- Уведомлять Trading Strategy об изменениях состояния ордеров.

### Use Case: Execution Report Processing

Биржа отправляет Execution Report:

```text
OrderId: 1001
ExecId: 50001

LastQty: 30
LastPx: 100.50

CumQty: 30
LeavesQty: 70

OrdStatus: PartiallyFilled
```

OMS должен обработать событие и обновить состояние соответствующего ордера.

### Шаги решения

1. Получить Execution Report от Exchange Gateway.
2. Найти соответствующий Order по Order ID.
3. Проверить корректность Execution Report.
4. Проверить, не обрабатывался ли этот Execution ранее.
5. Обновить CumQty.
6. Обновить LeavesQty.
7. Пересчитать Average Execution Price.
8. Обновить Order Status.
9. Передать Execution Event в Position Management.
10. Уведомить Trading Strategy.

---

## Order State Consistency

### Problem

OMS должен поддерживать согласованное состояние ордеров при поступлении различных команд и событий.

Состояние ордера может изменяться в результате:

- Команд Trading Strategy.
- Ответов Exchange Gateway.
- Execution Reports.
- Cancel Confirmations.
- Replace Confirmations.
- Rejections.

Поскольку события приходят асинхронно, возможны конфликтующие изменения состояния.

### Use Case: Consistent Order State

Например, стратегия отправила NewOrder, после чего OMS получил:

```text
1. NewOrderAcknowledgement
2. PartialFill
3. CancelConfirmation
```

Ожидаемая последовательность переходов:

```text
Created
   |
   v
PendingNew
   |
   v
New
   |
   v
PartiallyFilled
   |
   v
Canceled
```

Итоговое состояние:

```text
OrderStatus: Canceled

Quantity: 100
CumQty: 30
LeavesQty: 0
CanceledQty: 70
```

### Шаги решения

1. Определить конечный автомат (Order State Machine).
2. Определить допустимые переходы между состояниями.
3. Обрабатывать каждую команду и событие через State Machine.
4. Проверять допустимость перехода перед изменением состояния.
5. Обновлять связанные поля ордера согласованно.
6. Исключить применение устаревших событий.
7. Обеспечить единственного владельца состояния ордера либо синхронизацию доступа.
8. Публиковать обновлённое состояние только после завершения согласованного изменения.

**Важно:** Для стандартной модели:

```text
OrderQty = CumQty + LeavesQty + CanceledQty
```

Семантика полей зависит от протокола биржи. При Replace необходимо учитывать изменение исходного количества.

---

## Out-of-Order Events

### Problem

OMS может получать события не в ожидаемом порядке.

Причины:

- Асинхронная обработка сообщений.
- Несколько сетевых соединений.
- Разные каналы доставки.
- Особенности Exchange Protocol.
- Параллельная обработка сообщений в Gateway.

TCP гарантирует порядок байтов внутри одного соединения, но не гарантирует глобальный порядок событий между разными соединениями.

### Use Case: Execution Before Acknowledgement

Ожидаемая последовательность:

```text
1. NewOrderAcknowledgement
2. PartialFill
3. CancelConfirmation
```

Фактическая последовательность:

```text
1. PartialFill
2. NewOrderAcknowledgement
3. CancelConfirmation
```

Ордер может исполниться практически сразу после принятия биржей, поэтому Execution Report иногда приходит раньше, чем OMS обработает New Order Acknowledgement.

### Шаги решения

1. Получить событие.
2. Определить Order ID и Exchange Sequence Number.
3. Проверить, существует ли соответствующий Order.
4. Определить, допустимо ли обработать событие в текущем состоянии.
5. Если событие допустимо, обработать его без ожидания необязательного промежуточного подтверждения.
6. Если обнаружена последовательностная зависимость, временно отложить событие.
7. При обнаружении sequence gap инициировать recovery.
8. Не допускать регрессии состояния ордера.

---

## Duplicate Executions

### Problem

OMS может получить один и тот же Execution Report несколько раз.

Причины:

- Повторная доставка сообщений.
- Повторная обработка после reconnect.
- Повторная отправка данных биржей.
- Восстановление после сбоя.
- Ошибки Exchange Gateway.

Повторная обработка одного Execution приведёт к двойному учёту исполненного количества.

### Use Case: Duplicate Execution Report

Первое сообщение:

```text
ExecId: 50001
LastQty: 30
LastPx: 100.50
```

После обработки:

```text
CumQty: 30
LeavesQty: 70
```

При повторном получении того же сообщения CumQty не должен измениться.

### Шаги решения

1. Получить Execution Report.
2. Извлечь Execution ID.
3. Проверить наличие Execution ID в наборе обработанных исполнений.
4. Если Execution уже обработан, проигнорировать повторное применение.
5. Если Execution новый, выполнить проверку корректности.
6. Зарегистрировать Execution ID.
7. Обновить Order State и Execution Accounting.
8. Передать событие заинтересованным компонентам.

**Ключевой принцип:** Execution Processing должен быть идемпотентным.

---

## Partial Fills

### Problem

Ордер может исполняться частями.

OMS должен правильно учитывать каждое исполнение, обновлять оставшееся количество и определять момент полного исполнения.

### Use Case: Multiple Partial Executions

Исходный ордер:

```text
OrderQty: 100
Price: 100.50
```

Последовательность исполнений:

| Execution | LastQty | LastPx | CumQty | LeavesQty |
|---|---:|---:|---:|---:|
| 1 | 30 | 100.50 | 30 | 70 |
| 2 | 20 | 100.40 | 50 | 50 |
| 3 | 50 | 100.30 | 100 | 0 |

Средняя цена исполнения:

```text
AvgPx = (30 * 100.50 + 20 * 100.40 + 50 * 100.30) / 100

AvgPx = 100.39
```

### Шаги решения

1. Получить Execution Report.
2. Найти соответствующий Order.
3. Проверить уникальность Execution ID.
4. Проверить LastQty и LastPx.
5. Добавить исполненное количество к CumQty.
6. Пересчитать LeavesQty.
7. Обновить Average Execution Price.
8. Если CumQty == OrderQty, установить Filled.
9. Иначе установить PartiallyFilled.
10. Передать Execution Event в Position Management.
11. Уведомить Trading Strategy.

---

## Cancel/Fill Race

### Problem

Cancel/Fill Race возникает, когда ордер исполняется одновременно с попыткой его отмены.

Отправка Cancel Request не означает, что ордер уже отменён.

До получения подтверждения от биржи ордер остаётся потенциально исполнимым.

### Use Case: Fill During Cancel

Исходное состояние:

```text
OrderQty: 100
CumQty: 0
LeavesQty: 100

Status: New
```

Стратегия отправляет Cancel Request.

Пока запрос обрабатывается, биржа исполняет 40 контрактов:

```text
ExecutionReport:

LastQty: 40
CumQty: 40
LeavesQty: 60
```

Затем приходит Cancel Reject:

```text
Reason: Too Late To Cancel
```

Итог:

```text
OrderQty: 100
CumQty: 40
LeavesQty: 60

Status: PartiallyFilled
```

В другом сценарии биржа подтверждает отмену оставшихся 60 контрактов:

```text
Status: Canceled

CumQty: 40
LeavesQty: 0
CanceledQty: 60
```

### Шаги решения

1. Получить Cancel Request от Trading Strategy.
2. Проверить текущее состояние ордера.
3. Проверить возможность отмены.
4. Перевести ордер в PendingCancel.
5. Отправить Cancel Request через Exchange Gateway.
6. Продолжать обрабатывать Execution Reports.
7. При получении Fill обновить CumQty и LeavesQty.
8. При получении Cancel Confirmation установить Canceled.
9. При получении Cancel Reject обработать отказ.
10. Восстановить фактическое состояние ордера с учётом уже полученных исполнений.
11. Уведомить Trading Strategy.

**Ключевой принцип:** Cancel Request — это запрос на отмену, а не подтверждение отмены.

---

## Replace/Fill Race

### Problem

Replace/Fill Race возникает, когда ордер исполняется одновременно с попыткой изменить его параметры.

Replace Request может менять:

- Price.
- Quantity.
- TimeInForce.
- Другие разрешённые биржей параметры.

### Use Case: Partial Fill During Replace

Исходный ордер:

```text
OrderQty: 100
Price: 100.00

CumQty: 0
LeavesQty: 100

Status: New
```

Стратегия отправляет Replace Request:

```text
NewPrice: 99.50
NewQuantity: 100
```

До обработки запроса биржа исполняет 30 контрактов:

```text
LastQty: 30
LastPx: 100.00

CumQty: 30
LeavesQty: 70
```

После этого биржа подтверждает Replace:

```text
NewPrice: 99.50
NewQuantity: 100
```

Итог:

```text
OrderQty: 100
Price: 99.50

CumQty: 30
LeavesQty: 70

Status: PartiallyFilled
```

### Шаги решения

1. Получить Replace Request.
2. Проверить текущее состояние ордера.
3. Проверить допустимость изменения параметров.
4. Сохранить текущие параметры ордера.
5. Сформировать ожидаемые новые параметры.
6. Перевести ордер в PendingReplace.
7. Отправить Replace Request через Exchange Gateway.
8. Продолжать обрабатывать Execution Reports.
9. При Replace Confirmation применить подтверждённые биржей параметры.
10. Пересчитать LeavesQty с учётом исполнений.
11. При Replace Reject сохранить фактические параметры, подтверждённые биржей.
12. Уведомить Trading Strategy.

**Важно:** Семантика Replace зависит от биржи. Изменение ордера может реализовываться как отдельная операция Modify или как Cancel + New.

---

## Exchange Disconnect

### Problem

OMS может потерять соединение с биржей во время работы.

Причины:

- Network Failure.
- Exchange Maintenance.
- Gateway Crash.
- TCP Disconnect.
- NIC Failure.
- Session Timeout.
- Protocol Error.

Главная проблема — неопределённость состояния ордеров.

Например, OMS отправил New Order, но соединение оборвалось до получения ответа.

Неизвестно, приняла ли биржа ордер и успел ли он исполниться.

### Use Case: Disconnect After New Order

```text
1. OMS sends NewOrder.
2. Exchange receives NewOrder.
3. Exchange accepts Order.
4. Exchange sends Acknowledgement.
5. Network connection breaks.
6. OMS never receives Acknowledgement.
```

Состояние OMS:

```text
Status: PendingNew
```

Фактическое состояние биржи:

```text
Status: New
```

### Шаги решения

1. Обнаружить потерю соединения.
2. Зафиксировать состояние Exchange Session.
3. Перевести связанные ордера в состояние, требующее reconciliation.
4. Запретить небезопасную повторную отправку New Order.
5. Инициировать восстановление соединения.
6. Восстановить протокольное состояние сессии.
7. Запросить состояние активных ордеров, если поддерживается.
8. Получить пропущенные Execution Reports.
9. Сопоставить локальные и биржевые состояния.
10. Возобновить нормальную обработку ордеров.

---

## Order Recovery

### Problem

После рестарта OMS должен восстановить состояние ордеров.

Потеря информации об активных ордерах может привести к неконтролируемому торговому риску.

### Use Case: OMS Restart

До сбоя:

```text
Order 1001:
    Quantity: 100
    CumQty: 30
    LeavesQty: 70
    Status: PartiallyFilled

Order 1002:
    Quantity: 50
    CumQty: 0
    LeavesQty: 50
    Status: New
```

OMS неожиданно завершает работу.

После рестарта необходимо восстановить состояние ордеров и согласовать его с биржей.

### Шаги решения

1. Загрузить последний доступный Snapshot.
2. Восстановить Order State.
3. Восстановить обработанные Execution IDs.
4. Восстановить Order ID Generator.
5. Восстановить Sequence Numbers.
6. Проиграть события из Event Log после Snapshot.
7. Установить соединение с биржей.
8. Получить информацию об активных ордерах.
9. Получить пропущенные Execution Reports.
10. Выполнить Order Reconciliation.
11. Выполнить Execution Reconciliation.
12. Восстановить согласованное состояние.
13. Разрешить возобновление торговли.

### Возможные механизмы

- Event Logging.
- Write-Ahead Log.
- Snapshotting.
- Event Replay.
- Replicated Event Log.
- Exchange-Based Reconciliation.

**Важно:** Синхронная запись каждого события на диск не всегда приемлема для latency-sensitive OMS. Конкретный механизм durability определяется требованиями к latency и recovery.

---

## Message Loss

### Problem

OMS может не получить одно или несколько сообщений, которые должны были прийти от биржи.

Причины:

- Network Failure.
- UDP Packet Loss.
- Sequence Gap.
- Gateway Failure.
- Buffer Overflow.
- Application-Level Message Loss.

### Use Case: Missing Execution Report

Биржа отправила:

```text
Sequence 100:
    NewOrderAcknowledgement

Sequence 101:
    PartialFill

Sequence 102:
    PartialFill

Sequence 103:
    CancelConfirmation
```

OMS получил:

```text
Sequence 100
Sequence 102
Sequence 103
```

Сообщение 101 потеряно.

### Шаги решения

1. Получить очередное сообщение.
2. Проверить Exchange Sequence Number.
3. Сравнить его с ожидаемым номером.
4. Обнаружить Sequence Gap.
5. Приостановить обработку зависимых событий, если это необходимо.
6. Запросить пропущенные сообщения через Recovery Mechanism.
7. Получить Replay или Snapshot.
8. Восстановить последовательность событий.
9. Обработать пропущенные события.
10. Проверить согласованность Order State.
11. Возобновить нормальную обработку.

**Важно:** Обнаружение потери сообщений обычно реализуется на уровне Exchange Gateway / Session Layer. OMS отвечает за корректность состояния после восстановления потока событий.

---

## Backpressure

### Problem

Backpressure возникает, когда скорость поступления событий превышает скорость их обработки.

Пример:

```text
Incoming Events:  1,000,000 events/sec
Processing Rate:    700,000 events/sec
```

Очередь начинает расти.

Последствия:

- Queue Overflow.
- Increased Latency.
- Memory Exhaustion.
- Dropped Events.
- Stale Order State.

### Use Case: Execution Burst

Биржа начинает отправлять большое количество Execution Reports.

OMS не успевает обрабатывать все события.

### Шаги решения

1. Использовать Bounded Queues.
2. Контролировать Queue Depth.
3. Отслеживать Processing Rate.
4. Измерять Queue Latency.
5. Обнаруживать приближение к Queue Capacity.
6. Передавать Backpressure отправителю, если архитектура это позволяет.
7. Применять Admission Control к новым командам.
8. Использовать приоритеты для критически важных событий.
9. При невозможности гарантированной обработки инициировать Recovery.
10. Не допускать незаметной потери Execution Reports.

**Важно:** Нельзя просто отбрасывать Execution Reports при переполнении очереди. Это приведёт к рассогласованию состояния ордеров и позиций.

---

## Latency

### Problem

В HFT latency напрямую влияет на качество исполнения торговых стратегий.

OMS находится на критическом пути между решением стратегии и отправкой ордера на биржу, а также между получением Execution Report и обновлением состояния торговой системы.

### Use Case: Order Submission Latency

```text
Trading Strategy
       |
       | NewOrder
       v
     OMS
       |
       | Validation
       | Risk Checks
       | State Update
       | Order Routing
       v
Exchange Gateway
       |
       v
    Exchange
```

Общая задержка:

```text
TotalLatency =
    StrategyToOMS +
    Validation +
    RiskChecks +
    StateUpdate +
    Routing +
    GatewayProcessing +
    NetworkLatency
```

### Шаги решения

1. Измерять latency каждого этапа обработки.
2. Определить наиболее затратные операции.
3. Минимизировать динамические allocations.
4. Использовать preallocated memory.
5. Оптимизировать Order Lookup.
6. Использовать cache-friendly data structures.
7. Минимизировать копирование данных.
8. Избегать блокировок на critical path.
9. Использовать CPU Affinity.
10. Учитывать NUMA Architecture.
11. Оптимизировать Serialization / Deserialization.
12. Контролировать P50, P99 и P99.9.

### Основные метрики

| Метрика | Значение |
|---|---|
| Order Submission Latency | Время обработки команды на отправку ордера |
| Execution Processing Latency | Время обработки Execution Report |
| Cancel Latency | Время обработки Cancel Request |
| Replace Latency | Время обработки Replace Request |
| P50 | Медианная latency |
| P99 | 99-й перцентиль |
| P99.9 | 99.9-й перцентиль |
| Throughput | Количество обработанных событий в секунду |
| Queue Latency | Время ожидания события в очереди |

---

## Order Rejection Handling

### Problem

Биржа может отклонить New Order.

Причины:

- Invalid Price.
- Invalid Quantity.
- Insufficient Margin.
- Risk Limit Breach.
- Invalid Order Type.
- Trading Session Closed.
- Invalid Instrument.
- Exchange-Specific Restrictions.

### Use Case: New Order Rejected

Стратегия отправляет:

```text
NewOrder:
    OrderId: 1001
    Price: 100.50
    Quantity: 100
```

Биржа возвращает:

```text
OrderReject:
    OrderId: 1001
    Reason: Invalid Price
```

### Шаги решения

1. Получить Order Reject.
2. Найти соответствующий Order.
3. Проверить текущую версию состояния ордера.
4. Зафиксировать причину Reject.
5. Перевести ордер в Rejected.
6. Освободить зарезервированные ресурсы, если они были выделены.
7. Обновить Risk Management.
8. Уведомить Trading Strategy.

---

## Cancel Reject Handling

### Problem

Биржа может отклонить запрос на отмену ордера.

Причины:

- Order Already Filled.
- Order Already Canceled.
- Unknown Order.
- Too Late To Cancel.
- Invalid Order State.

### Use Case: Cancel Rejected

OMS отправляет Cancel Request.

Биржа возвращает:

```text
CancelReject:
    OrderId: 1001
    Reason: Too Late To Cancel
```

### Шаги решения

1. Получить Cancel Reject.
2. Найти соответствующий Order.
3. Проверить состояние PendingCancel.
4. Определить причину отказа.
5. Получить актуальное состояние ордера из доступных событий.
6. Восстановить фактический Order Status.
7. Не переводить ордер в Canceled без подтверждения.
8. Уведомить Trading Strategy.

---

## Replace Reject Handling

### Problem

Биржа может отклонить запрос на изменение ордера.

Причины:

- Invalid Price.
- Invalid Quantity.
- Order Already Filled.
- Order Not Found.
- Replace Not Supported.
- Invalid Order State.

### Use Case: Replace Rejected

Исходный ордер:

```text
OrderQty: 100
Price: 100.00
Status: New
```

Стратегия отправляет:

```text
ReplaceRequest:
    NewPrice: 99.50
```

Биржа возвращает:

```text
ReplaceReject:
    Reason: Invalid Price
```

### Шаги решения

1. Получить Replace Reject.
2. Найти соответствующий Order.
3. Проверить состояние PendingReplace.
4. Сохранить параметры исходного ордера, если Replace не был принят.
5. Учесть возможные Execution Reports, полученные во время PendingReplace.
6. Восстановить фактические параметры и состояние ордера.
7. Уведомить Trading Strategy.

---

## Execution Correction

### Problem

Биржа может отправить корректировку ранее зарегистрированного исполнения.

Причины:

- Исправление цены.
- Исправление количества.
- Исправление торговых данных.
- Исправление ошибочной информации об исполнении.

### Use Case: Execution Price Correction

Первоначальное исполнение:

```text
ExecId: 50001
LastQty: 30
LastPx: 100.50
```

Позднее биржа отправляет корректировку:

```text
ExecId: 50002
ExecRefId: 50001

CorrectedQty: 30
CorrectedPx: 100.40
```

### Шаги решения

1. Получить Execution Correction.
2. Найти исходный Execution по ExecRefId.
3. Проверить, что исходное исполнение существует.
4. Проверить, не была ли корректировка обработана ранее.
5. Исключить влияние старого исполнения.
6. Применить исправленные данные.
7. Пересчитать CumQty и Average Execution Price.
8. Обновить Position / Inventory.
9. Уведомить Trading Strategy и другие заинтересованные компоненты.

---

## Trade Bust

### Problem

Trade Bust означает аннулирование ранее зарегистрированной сделки.

В результате ранее учтённое исполнение должно быть исключено из торгового учёта.

### Use Case: Trade Bust

Первоначальное исполнение:

```text
ExecId: 50001
LastQty: 30
LastPx: 100.50
```

Биржа отправляет Trade Bust:

```text
ExecType: Trade Cancel
ExecRefId: 50001
```

### Шаги решения

1. Получить Trade Bust.
2. Найти исходный Execution.
3. Проверить уникальность Trade Bust.
4. Исключить исходное исполнение из активного execution accounting.
5. Пересчитать CumQty и Average Execution Price.
6. Обновить Order State с учётом оставшихся исполнений.
7. Скорректировать Position / Inventory.
8. Обновить Risk Management.
9. Уведомить Trading Strategy.

---

## Order Expiration

### Problem

Ордер может автоматически истечь по времени или в результате завершения торговой сессии.

Это зависит от Time In Force и правил биржи.

Примеры:

- IOC — Immediate or Cancel.
- FOK — Fill or Kill.
- GTD — Good Till Date.
- DAY — действует до конца торгового дня.

### Use Case: GTD Order Expiration

Стратегия отправляет:

```text
OrderQty: 100
TimeInForce: GTD
ExpireTime: 15:30:00
```

В установленное время ордер истекает.

### Шаги решения

1. Получить Expiration Event или соответствующее сообщение биржи.
2. Найти Order.
3. Проверить актуальность события.
4. Проверить исполненное количество.
5. Обновить LeavesQty.
6. Перевести ордер в Expired.
7. Обновить Risk Management.
8. Уведомить Trading Strategy.

---

## Unknown Order State

### Problem

OMS не всегда может достоверно определить состояние ордера.

Это может произойти после:

- Network Disconnect.
- Gateway Crash.
- Timeout.
- Missing Execution Report.
- Неоднозначного ответа биржи.

### Use Case: Unknown Order Status

OMS отправил New Order, но не получил подтверждение.

```text
Local State:
    PendingNew

Exchange State:
    Unknown
```

Нельзя утверждать, что ордер отклонён или принят.

### Шаги решения

1. Обнаружить неопределённость состояния.
2. Пометить ордер как требующий reconciliation.
3. Заблокировать небезопасные повторные операции.
4. Запросить состояние ордера у биржи.
5. Проверить Execution Reports.
6. Проверить локальный Event Log.
7. Сопоставить полученные данные.
8. Восстановить подтверждённое состояние.
9. Если состояние определить невозможно, применить предусмотренную политикой системы обработку риска.
10. Уведомить Trading Strategy.

---

## Order ID Management

### Problem

OMS должен обеспечивать уникальность идентификаторов ордеров и корректное сопоставление внутренних идентификаторов с идентификаторами биржи.

Обычно используются:

- Internal Order ID.
- Client Order ID.
- Exchange Order ID.
- Execution ID.

### Use Case: Order ID Mapping

OMS создаёт ордер:

```text
InternalOrderId: 1001
ClientOrderId: ABC123
```

Биржа подтверждает его:

```text
ExchangeOrderId: 987654
```

Теперь OMS должен корректно сопоставлять все последующие события с внутренним ордером.

### Шаги решения

1. Сгенерировать уникальный Internal Order ID.
2. Сгенерировать Client Order ID.
3. Создать Order.
4. Зарегистрировать отображение Client Order ID → Internal Order ID.
5. Отправить ордер бирже.
6. Получить Exchange Order ID.
7. Зарегистрировать Exchange Order ID → Internal Order ID.
8. Использовать mapping для последующей обработки событий.
9. Обеспечить уникальность идентификаторов после рестарта.

---

## Order Reconciliation

### Problem

Локальное состояние OMS может отличаться от состояния биржи.

Причины:

- Lost Messages.
- Disconnect.
- Recovery.
- Duplicate Events.
- Execution Corrections.
- Gateway Failure.

### Use Case: Local vs Exchange State

Локальное состояние:

```text
OrderId: 1001
CumQty: 30
LeavesQty: 70
Status: PartiallyFilled
```

Состояние биржи:

```text
OrderId: 1001
CumQty: 50
LeavesQty: 50
Status: PartiallyFilled
```

Очевидно, OMS пропустил исполнение на 20 контрактов.

### Шаги решения

1. Получить состояние ордеров от биржи.
2. Найти соответствующие локальные ордера.
3. Сравнить Order Status.
4. Сравнить Order Quantity.
5. Сравнить CumQty и LeavesQty.
6. Получить недостающие Execution Reports.
7. Обновить локальное состояние.
8. Проверить Position / Inventory.
9. Зафиксировать расхождения.
10. Разрешить дальнейшую торговлю после восстановления согласованности.

---

## Risk Limit Breach

### Problem

Ордер может нарушать установленные торговые лимиты.

Примеры:

- Maximum Order Quantity.
- Maximum Order Notional.
- Maximum Position.
- Maximum Open Orders.
- Maximum Order Rate.
- Maximum Exposure.

### Use Case: Maximum Position Exceeded

Текущая позиция:

```text
Position: 900
MaxPosition: 1000
```

Стратегия отправляет:

```text
NewOrder:
    Side: Buy
    Quantity: 200
```

Потенциальная позиция:

```text
ProjectedPosition: 1100
```

Ордер превышает установленный лимит.

### Шаги решения

1. Получить New Order Request.
2. Определить инструмент и сторону ордера.
3. Получить актуальную позицию и активные обязательства.
4. Рассчитать потенциальное изменение позиции.
5. Проверить установленные лимиты.
6. Отклонить ордер при нарушении ограничений.
7. Зарегистрировать причину отказа.
8. Уведомить Trading Strategy.

**Важно:** Risk Management может быть отдельным компонентом. OMS отвечает за интеграцию с ним и за недопущение отправки неразрешённых ордеров.

---

## Mass Cancel

### Problem

В некоторых ситуациях необходимо быстро отменить большое количество активных ордеров.

Причины:

- Trading Strategy Failure.
- Abnormal Market Conditions.
- Risk Limit Breach.
- Exchange Connectivity Issues.
- Emergency Shutdown.
- Kill Switch Activation.

### Use Case: Emergency Mass Cancel

У стратегии активно 10 000 ордеров.

Risk Management обнаруживает критическое нарушение и активирует Kill Switch.

### Шаги решения

1. Получить Mass Cancel Command.
2. Определить область отмены:
   - Все ордера.
   - Конкретная стратегия.
   - Конкретный инструмент.
   - Конкретная биржа.
3. Заблокировать создание новых ордеров в соответствующей области.
4. Найти все активные и потенциально активные ордера.
5. Сформировать Cancel Requests.
6. Передать запросы в Exchange Gateway.
7. Обрабатывать Execution Reports во время отмены.
8. Обрабатывать Cancel Confirmations и Cancel Rejects.
9. Проверить остаток активных ордеров.
10. Уведомить Risk Management о результате.

---

## Trading Session Recovery

### Problem

После разрыва соединения OMS должен восстановить не только состояние ордеров, но и состояние протокольной сессии с биржей.

Это особенно важно для FIX и проприетарных exchange protocols.

### Use Case: FIX Session Reconnect

До отключения:

```text
OutgoingSeqNum: 1050
IncomingSeqNum: 2040
```

После reconnect OMS должен определить, какие сообщения были обработаны, а какие необходимо повторно получить.

### Шаги решения

1. Обнаружить разрыв сессии.
2. Сохранить последние обработанные Sequence Numbers.
3. Установить новое соединение.
4. Выполнить процедуру Session Logon.
5. Согласовать Incoming и Outgoing Sequence Numbers.
6. Обработать Resend Request / Sequence Reset, если применимо.
7. Получить пропущенные сообщения.
8. Проверить целостность потока событий.
9. Выполнить Order Reconciliation.
10. Возобновить нормальную работу.

---

## Event Ordering & Sequencing

### Problem

OMS должен корректно определять последовательность обработки событий.

Особенно важно, когда события приходят из нескольких источников или через несколько каналов.

### Use Case: Multiple Event Sources

OMS получает события:

```text
Exchange Gateway A:
    Sequence 100
    Sequence 101

Exchange Gateway B:
    Sequence 200
    Sequence 201
```

Эти последовательности могут быть независимыми.

Нельзя автоматически считать, что Sequence 101 должен обрабатываться раньше Sequence 200.

### Шаги решения

1. Определить область действия каждого Sequence Number.
2. Отслеживать последовательность отдельно для каждого потока.
3. Определить зависимости между событиями.
4. Обрабатывать независимые события без ненужной глобальной сериализации.
5. Сохранять причинно-следственный порядок там, где он необходим.
6. Обнаруживать пропуски.
7. Использовать Replay / Recovery при нарушении последовательности.

---

## Order Ownership

### Problem

В торговой системе может быть несколько стратегий, инструментов и торговых подсистем.

OMS должен понимать, какой компонент является владельцем конкретного ордера.

Это необходимо для правильной маршрутизации событий, учёта позиций и управления рисками.

### Use Case: Multiple Trading Strategies

В системе работают:

```text
Strategy A:
    Order 1001
    Order 1002

Strategy B:
    Order 2001
    Order 2002
```

При получении Execution Report OMS должен определить, какой стратегии принадлежит соответствующий ордер.

### Шаги решения

1. При создании ордера определить Strategy ID.
2. Сохранить Strategy ID в Order.
3. Зарегистрировать принадлежность ордера.
4. При получении Execution Report найти Order.
5. Определить владельца ордера.
6. Передать Execution Event соответствующей стратегии.
7. Обновить Strategy-Level Position и Risk.
8. Обеспечить корректное управление ордерами при остановке стратегии.

---

# Summary

## Основные категории ответственности OMS

| Category | Responsibilities |
|---|---|
| Execution Management | Execution Reports, Partial Fills, Full Fills, Corrections |
| Order State Management | State Consistency, State Transitions, Unknown State |
| Event Processing | Out-of-Order Events, Duplicate Executions, Event Sequencing |
| Order Operations | New, Cancel, Replace, Expiration, Rejections |
| Reliability | Disconnect, Recovery, Message Loss, Reconciliation |
| Risk Management Integration | Risk Checks, Risk Limit Breach, Mass Cancel |
| Performance | Backpressure, Latency, Throughput |
| Identity Management | Order ID Mapping, Order Ownership |

## Ключевые принципы проектирования OMS

- **Correctness:** состояние ордеров всегда должно соответствовать фактически подтверждённым событиям.
- **Consistency:** все изменения состояния должны быть согласованными.
- **Idempotency:** повторная обработка события не должна приводить к повторному учёту исполнения.
- **Event-Driven Processing:** изменения состояния должны происходить в ответ на команды и события.
- **Deterministic State Machine:** одинаковая последовательность входных событий должна приводить к одинаковому состоянию.
- **Fault Tolerance:** OMS должен уметь восстанавливаться после сбоев.
- **Reconciliation:** локальное состояние должно сверяться с состоянием биржи.
- **Low Latency:** обработка команд и событий должна иметь минимальную и предсказуемую задержку.
- **No Silent Data Loss:** критически важные торговые события нельзя незаметно терять.

## Архитектурное разделение ответственности

При проектировании OMS на C++ полезно разделять три основных направления.

### Order Management

- Order Lifecycle.
- Order State Consistency.
- Order Validation.
- Order ID Management.
- Cancel / Replace.
- Order Routing.
- Order Ownership.

### Execution Management

- Execution Reports.
- Partial / Full Fills.
- Duplicate Executions.
- Out-of-Order Events.
- Cancel/Fill Race.
- Replace/Fill Race.
- Execution Corrections.
- Trade Bust.

### Reliability & Performance

- Exchange Disconnect.
- Message Loss.
- Order Recovery.
- Reconciliation.
- Backpressure.
- Latency.
- Fault Tolerance.
- Trading Session Recovery.

Эта классификация может служить основой для дальнейшего проектирования production-level OMS на C++: определения модулей, интерфейсов, структур данных, State Machine, Event Processing Pipeline и механизмов взаимодействия с Exchange Gateway.