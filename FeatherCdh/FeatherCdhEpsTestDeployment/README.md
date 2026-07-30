# FeatherCdhEpsTestDeployment

EPS-only hardware test deployment. This is the sole deployment on the `eps-test`
branch and targets **Linux only** — the WSL host for development, and the
BeagleBone Black for real hardware-in-the-loop testing against the BMS board.

## What's in it

| Layer | Instance | Component |
|-------|----------|-----------|
| 3 — Application | `epsApplication` | `FeatherCdh.EPSApplication` |
| 2 — Hardware Manager | `mpptIcManager` | `FeatherCdh.SimplifiedMpptIcManager` |
| 1 — Drivers | `i2cDriverBms` | `Drv.LinuxI2cDriver` (BQ25756E @ `0x6A`) |
| 1 — Drivers | `comDriver` | `Drv.TcpClient` (link to the GDS) |
| Infra | `linuxTimer`, `posixTime`, `rateGroupDriver`, `rateGroup10Hz`, `rateGroup1Hz` | |
| Subtopologies | `CdhCore.Subtopology`, `ComCcsds.Subtopology`, `FileHandling.Subtopology` | |

## What's deliberately absent

- **No radio.** `HC12Manager` is not built. `ComCcsds.Subtopology` (rather than
  `ComCcsds.FramingSubtopology`) is imported, which supplies the stock
  `Svc.ComStub` as the Com Adapter and makes all 5 `Svc.Com` connections
  internally. Downlink reaches the GDS over TCP.
- **No `SatStateMachine` / `CommsApplication`.** These two must be cut together —
  `SatStateMachine.commsModeOut` has no sink other than `CommsApplication`.
  Consequence: `ComCcsds.comQueue.run` is driven by the 10 Hz rate group instead
  of by `CommsApplication`'s mode-dependent divisor.
- **No `cmdSeq`, no `systemResources`, no GPIO drivers.**
- **`SimplifiedMpptIcManager`, not `MpptIcManager`.** The full five-state manager
  is not in this branch's tree at all — it was an all-TODO skeleton and was
  deleted; its design spec survives at `docs/EPS/MpptIcManager.md` and its
  implementation on `freertos-m4-wip`. The simplified one is what has been
  exercised against real hardware. It has no init sequence — the BQ25756E runs on power-on
  register defaults, so **`ADC_CONT` (0x2B) must be written via `WRITE_REG8`
  before the measurement telemetry reflects real values.**

Two ports are intentionally left unconnected (both are inputs, which is legal):
`epsApplication.powerStateGet` (only caller was `SatStateMachine`) and
`mpptIcManager.intPin` (no GPIO interrupt driver; the device is polled at 1 Hz).

## Building

### WSL host (no BMS board attached)

```bash
source fprime-venv/bin/activate
fprime-util generate -DFPRIME_USE_STUBBED_DRIVERS=ON
fprime-util build -j4
```

`FPRIME_USE_STUBBED_DRIVERS=ON` makes `LinuxI2cDriver` compile its stub
(`open()` returns true, transactions return `I2C_OK` with zero-filled buffers).
There is no `/dev/i2c-*` on WSL. Omit the flag to compile the real driver — it
will build fine, but every transaction fails at runtime and surfaces as
`i2cReadError` / `i2cWriteError` events.

Run it against a GDS:

```bash
fprime-gds -n --dictionary build-artifacts/Linux/FeatherCdh_FeatherCdhEpsTestDeployment/dict/FeatherCdhEpsTestDeploymentTopologyDictionary.json
./build-artifacts/Linux/FeatherCdh_FeatherCdhEpsTestDeployment/bin/FeatherCdh_FeatherCdhEpsTestDeployment -a 127.0.0.1 -p 50000
```

Without `-a`/`-p` the binary still comes up and cycles its rate groups; it just
never opens a TCP connection.

### BeagleBone Black

Requires `g++-arm-linux-gnueabihf` on the host. Not yet validated — never built.

```bash
fprime-util generate arm-hf-linux
fprime-util build arm-hf-linux -j4
```

Separate build directory, so the stubbed-driver flag does not carry over and the
real `LinuxI2cDriver` is compiled. The I2C device path in `Top/instances.fpp` is
`/dev/i2c-2` (P9_19/P9_20) — verify against your wiring.

## Notes

- Telemetry uses the stock `Svc.TlmChan` from `CdhCore.Subtopology` — no
  `TlmPacketizer`, so there is no packet list to keep in sync with the channel
  set.
- The `[NOTE] Task Permissions` block printed at startup is benign: Linux denies
  thread priority/affinity to unprivileged users, and F´ falls back to default
  scheduling. Silence it with `setcap 'cap_sys_nice=eip'` on the binary if
  desired.
- `WARNING_LO: (prmDb) PrmIdNotFound` for `0x40016000`/`0x40016001` on first run
  is expected — those are `EPSApplication`'s `POWER_THRESHOLD` and
  `CRITICAL_THRESHOLD`, which have no saved values until `PrmDb.dat` is written.
