# EPSApplication SDD

## 1. Overview

`EPSApplication` is the Layer 3 Active component for the EPS subtopology. It accepts six BQ25756E register-access commands from the ground (WRITE/SET_BITS/CLEAR_BITS × 8-bit/16-bit) and forwards each to `MpptIcManager` via its own output port. It monitors battery and power system health by consuming state data published by `MpptIcManager` on each rate group tick, and exposes a `powerStateGet` synchronous get port read by `SatStateMachine` so mode transition decisions can be made.

Unlike other Layer 3 components, `EPSApplication` has no mode port and no internal state machine — it operates identically regardless of satellite mode.

---

## 2. Requirements

| ID | Requirement | Verification |
|----|-------------|--------------|
| FCD-EPS-001 | `EPSApplication` shall expose a synchronous get port that returns the latest cached `PowerState` struct when invoked by `SatStateMachine`. | Inspection |
| FCD-EPS-002 | `EPSApplication` shall emit a `WARNING_HI` event when `vbatt` falls below `POWER_THRESHOLD`. | Inspection |
| FCD-EPS-003 | `EPSApplication` shall emit a `WARNING_HI` event when `vbatt` falls below `CRITICAL_THRESHOLD`. | Inspection |
| FCD-EPS-004 | `EPSApplication` shall forward all six register-access commands to `MpptIcManager` without refusal logic. | Inspection |
| FCD-EPS-005 | `EPSApplication` shall operate continuously regardless of satellite mode. | Inspection |
| FCD-EPS-006 | `EPSApplication` shall respond to health pings within the required deadline. | Inspection |

---

## 3. Design

### 3.1 Component Type

Active component. No hierarchical state machine — `EPSApplication` is fully driven by rate group ticks and incoming commands with no satellite-mode-driven state transitions.

### 3.2 Ports

| Port | Direction | Type | Purpose |
|------|-----------|------|---------|
| `schedIn` | Input | `Svc.Sched` | 1 Hz rate group tick |
| `batteryStateIn` | async input | Custom struct port | BQ25756E measurements and status from `MpptIcManager`. Fields: `vbatt_mV: U32`, `ibatt_raw: U16`, `vac_mV: U32`, `iac_raw: U16`, `vfb_mV: U32`, `ts_raw: U16`, `chargingState: BQ25756EChargingState`, `chargerStatus2: U8`, `chargerStatus3: U8`, `faultStatus: U8`, `faultFlag: U8`, `mppt_enabled: bool`. |
| `powerStateGet` | guarded input | Custom sync get port returning `PowerState` struct | Invoked by `SatStateMachine` on its own thread; returns cached `PowerState` without recomputation. Thread safety provided by guarded (mutex-protected) handler. |
| `writeReg8` / `setBitsReg8` / `clearBitsReg8` | Output | `FeatherCdh.Register8Port` | 8-bit register ops forwarded to `MpptIcManager`. One port per operation, so the operation is carried by which port fires rather than by a field. `regAddr` is a named enum value (e.g. `BQ25756Reg8::MPPT_CONT`). |
| `writeReg16` / `setBitsReg16` / `clearBitsReg16` | Output | `FeatherCdh.Register16Port` | 16-bit equivalents (e.g. `BQ25756Reg16::CHARGE_VOLT_LIM`). |
| `cmdIn` | Input | `Fw.Cmd` | Ground commands via `CmdDispatcher` |
| `cmdResponseOut` | Output | `Fw.CmdResponse` | Command completion status |
| `pingIn` / `pingOut` | In/Out | `Svc.Ping` | Health monitoring |
| `logOut` | Output | `Fw.Log` | Event logging |
| `prmGet` / `prmSet` | Out/In | `Fw.PrmGet` / `Fw.PrmSet` | Load and receive updates for `POWER_THRESHOLD` and `CRITICAL_THRESHOLD` from `PrmDb` |

### 3.3 Commands

| Mnemonic | Args | Description |
|----------|------|-------------|
| `WRITE_REG8` | `regAddr: BQ25756Reg8`, `value: U8` | Write a verbatim byte to an 8-bit BQ25756E register via `MpptIcManager`. |
| `SET_BITS_REG8` | `regAddr: BQ25756Reg8`, `mask: U8` | `reg \|= mask` on an 8-bit register. Read-modify-write in `MpptIcManager`. |
| `CLEAR_BITS_REG8` | `regAddr: BQ25756Reg8`, `mask: U8` | `reg &= ~mask` on an 8-bit register. Read-modify-write in `MpptIcManager`. |
| `WRITE_REG16` | `regAddr: BQ25756Reg16`, `value: U16` | Write a verbatim halfword to a 16-bit register. |
| `SET_BITS_REG16` | `regAddr: BQ25756Reg16`, `mask: U16` | `reg \|= mask` on a 16-bit register. |
| `CLEAR_BITS_REG16` | `regAddr: BQ25756Reg16`, `mask: U16` | `reg &= ~mask` on a 16-bit register. |

The command set is the cross product of two axes: **register width** (8-bit vs 16-bit) and
**operation** (`WRITE` / `SET_BITS` / `CLEAR_BITS`). Splitting the register enum by width is
what makes the arguments type-safe — an 8-bit command cannot name a two-byte register, and
the value/mask argument is sized to the register. No refusal logic on any of the six: all are
forwarded unconditionally.

---

## 4. Operational Behavior

`EPSApplication` does not use a state machine. All behavior is driven by incoming port calls.

**Rate group tick flow (1 Hz):**

```
schedIn fires
  → read latest batteryState (already received via batteryStateIn)
  → check vbatt against POWER_THRESHOLD
      if below → emit WARNING_HI (LOW_BATTERY)
  → check vbatt against CRITICAL_THRESHOLD
      if below → emit WARNING_HI (CRITICAL_BATTERY)
  → assemble and cache PowerState struct
```

**Synchronous get flow (`powerStateGet`):**

```
SatStateMachine invokes powerStateGet (caller's thread, guarded)
  → acquire component mutex
  → return cached PowerState struct
  → release mutex
```

**Command flow (all six register-access commands):**

```
cmdIn <OP>_REG<WIDTH>(regAddr, value|mask)
  → call the matching output port to MpptIcManager
      WRITE_REG8       → writeReg8         SET_BITS_REG8   → setBitsReg8
      CLEAR_BITS_REG8  → clearBitsReg8     WRITE_REG16     → writeReg16
      SET_BITS_REG16   → setBitsReg16      CLEAR_BITS_REG16 → clearBitsReg16
  → emit icRegister8Forwarded / icRegister16Forwarded tagged with the operation
  → send cmdResponse OK
```

`EPSApplication` forwards and returns OK immediately; it does not wait on the I2C result.
The actual bus outcome — including the read half of a `SET_BITS`/`CLEAR_BITS`
read-modify-write — surfaces asynchronously as `MpptIcManager` events
(`register8Written` / `register16Written` on success, `i2cReadError` / `i2cWriteError` on
failure).

---

## 5. Notes

- `EPSApplication` does not autonomously enable or disable MPPT or charging. All such changes require an explicit register-access command from the ground.
- `batteryStateIn` is an async input port — `MpptIcManager` pushes the struct to `EPSApplication`'s queue on each tick. `EPSApplication` processes it during its own rate group handler. The `powerStateGet` handler returns the value last assembled during `schedIn`, not the raw `batteryStateIn` delivery.
- `powerStateGet` uses a `guarded_input` port (mutex-protected) rather than a plain `sync_input`, since the cached struct is written by `EPSApplication`'s own thread and read from `SatStateMachine`'s thread.
- `EPSApplication` emits no telemetry channels — all BQ25756E measurements (vbatt, ibatt, vac, iac, charging state) are already emitted by `MpptIcManager`. `EPSApplication`'s unique outputs are the threshold-violation events and the `powerStateGet` sync port.
- `POWER_THRESHOLD` and `CRITICAL_THRESHOLD` are persisted F' parameters. Specific values TBD pending battery characterization.
- `INA3221Manager` emits its rail telemetry independently and does not flow through `EPSApplication`. If PDS rail data ever needs to be part of the `PowerState` struct, this will require an additional `batteryStateIn`-style port from `INA3221Manager` to `EPSApplication`.
