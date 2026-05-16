# State Machine

```mermaid
stateDiagram-v2
    [*] --> SYSTEM_BOOT
    SYSTEM_BOOT --> IDLE: boot complete (1.2 s)

    IDLE --> ENTER_PASSWORD: '#' pressed

    ENTER_PASSWORD --> VERIFY_PASSWORD: buffer full / '#'
    ENTER_PASSWORD --> IDLE: idle timeout

    VERIFY_PASSWORD --> ACCESS_GRANTED: PIN OK
    VERIFY_PASSWORD --> ACCESS_DENIED: PIN wrong, attempts < max
    VERIFY_PASSWORD --> LOCKED_OUT: attempts ≥ max

    ACCESS_DENIED --> ENTER_PASSWORD: 1.5 s
    ACCESS_GRANTED --> IDLE: hold timer
    ACCESS_GRANTED --> ADMIN_MODE: 'A' during hold

    LOCKED_OUT --> IDLE: lockout expires (≤ alarm threshold)
    LOCKED_OUT --> ALARM_TRIGGERED: lockout expires (≥ alarm threshold)

    ADMIN_MODE --> CHANGE_PASSWORD: 'A'
    ADMIN_MODE --> IDLE: 'D' / timeout
    CHANGE_PASSWORD --> IDLE: success or abort

    ALARM_TRIGGERED --> IDLE: admin override ('D' held)
```

## Transition table

| From               | Event                             | To                |
|--------------------|-----------------------------------|-------------------|
| `SYSTEM_BOOT`      | boot timer ≥ 1.2 s                | `IDLE`            |
| `IDLE`             | `#`                               | `ENTER_PASSWORD`  |
| `ENTER_PASSWORD`   | buffer full or `#`                | `VERIFY_PASSWORD` |
| `ENTER_PASSWORD`   | input timeout                     | `IDLE`            |
| `VERIFY_PASSWORD`  | match                             | `ACCESS_GRANTED`  |
| `VERIFY_PASSWORD`  | miss, count < `MAX_FAILED`        | `ACCESS_DENIED`   |
| `VERIFY_PASSWORD`  | miss, count ≥ `MAX_FAILED`        | `LOCKED_OUT`      |
| `ACCESS_DENIED`    | 1.5 s elapsed                     | `ENTER_PASSWORD`  |
| `ACCESS_GRANTED`   | hold timer expires                | `IDLE`            |
| `ACCESS_GRANTED`   | `A` pressed during hold           | `ADMIN_MODE`      |
| `LOCKED_OUT`       | timer expires, lockouts < alarm   | `IDLE`            |
| `LOCKED_OUT`       | timer expires, lockouts ≥ alarm   | `ALARM_TRIGGERED` |
| `ADMIN_MODE`       | `A`                               | `CHANGE_PASSWORD` |
| `ADMIN_MODE`       | `B`                               | self (clear fails)|
| `ADMIN_MODE`       | `D` / timeout                     | `IDLE`            |
| `CHANGE_PASSWORD`  | flow complete / abort             | `IDLE`            |
| `ALARM_TRIGGERED`  | `D` held ≥ 3 s                    | `IDLE`            |

## Invariants

- `state_` is the **only** authoritative source for current state. No
  manager peeks at it; the FSM pulls from managers via small queries.
- `onExit` runs **before** `onEnter` for any transition.
- Every state has a bounded tick — none spin or block.
- Timeouts use `millis() - stateEnter_` which is wrap-safe for 32-bit
  unsigned arithmetic so long as state duration is < 49.7 days.
