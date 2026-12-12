# OMS – Execution Communication Mapping

## Strategy → OMS → Execution → OMS

| Strategy → OMS | OMS → Execution | Execution → OMS |
|---|---|---|
| `OrderRequest` | `CreateOrderCommand` | `OrderSubmissionEvent` |
|  | | `ExecutionReport` (New, Trade, Reject, etc.) |
| `OrderCancelRequest` | `CancelOrderCommand` | `OrderCancellationEvent` |
| | | `ExecutionReport` (Cancel, Trade, Reject, etc.) |
| `OrderReplaceRequest` | `ReplaceOrderCommand` | `OrderReplacementEvent` |
| | | `ExecutionReport` (Replace, Trade, Reject, etc.) |
| `OrderCancelAllRequest` | N × `CancelOrderCommand` | N × `OrderCancellationEvent` + `ExecutionReport` |
| `OrderMassReplaceRequest` | N × `ReplaceOrderCommand` | N × `OrderReplacementEvent` + `ExecutionReport` |

## Important Notes

- **Strategy → OMS:** Trading intent (requests).
- **OMS → Execution:** Validated commands for exchange operations.
- **Execution → OMS:** Operation results and exchange reports.
- `OrderSubmissionEvent`, `OrderCancellationEvent` and `OrderReplacementEvent` report the result of processing the corresponding operation. They do not necessarily confirm the final exchange order state.
- `ExecutionReport` carries actual exchange events: New, Trade, Cancel, Reject, Replace, Expired, etc. It is an independent incoming stream and is not necessarily a direct response to a specific command.
- `CancelAll` and `MassReplace` are expanded by OMS into individual commands.
- OMS owns order state, validation and risk management. Execution handles exchange communication.