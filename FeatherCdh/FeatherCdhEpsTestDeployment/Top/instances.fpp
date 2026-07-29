module FeatherCdh {

  # ----------------------------------------------------------------------
  # Base ID Convention
  # ----------------------------------------------------------------------
  #
  # All Base IDs follow the 8-digit hex format: 0xDSSCCxxx
  #
  #   D   = Deployment digit (4 for the EPS test deployment)
  #   SS  = Subtopology digits (00 for main topology)
  #   CC  = Component digits (00, 01, 02, etc.)
  #   xxx = Reserved for internal component items (events, commands, telemetry)
  #
  # Library subtopologies use their own fixed bases and do not collide:
  #   CdhCore 0x01000000, ComCcsds 0x02000000, FileHandling 0x05000000

  # ----------------------------------------------------------------------
  # Defaults
  # ----------------------------------------------------------------------

  module Default {
    constant QUEUE_SIZE = 10
    constant STACK_SIZE = 64 * 1024
  }

  # ----------------------------------------------------------------------
  # Active component instances
  # ----------------------------------------------------------------------

  # 10 Hz rate group (fires at 10 Hz from the 100 ms base tick; divisor 1)
  instance rateGroup10Hz: Svc.ActiveRateGroup base id 0x40001000 \
    queue size Default.QUEUE_SIZE \
    stack size Default.STACK_SIZE \
    priority 43

  # 1 Hz rate group (fires at 1 Hz from the 100 ms base tick; divisor 10)
  instance rateGroup1Hz: Svc.ActiveRateGroup base id 0x40002000 \
    queue size Default.QUEUE_SIZE \
    stack size Default.STACK_SIZE \
    priority 42

  # Layer 3 — Application Components
  instance epsApplication: FeatherCdh.EPSApplication base id 0x40016000 \
    queue size Default.QUEUE_SIZE \
    stack size Default.STACK_SIZE \
    priority 29

  # Layer 2 — Hardware Managers
  # SimplifiedMpptIcManager (not the full MpptIcManager): no init state machine,
  # the BQ25756E runs on power-on register defaults until the operator sends
  # a WRITE_REG8 / SET_BITS_REG8 command from the ground. Notably ADC_CONT (0x2B)
  # must be written before the measurement telemetry channels reflect real values.
  instance mpptIcManager: FeatherCdh.SimplifiedMpptIcManager base id 0x40018000 \
    queue size Default.QUEUE_SIZE \
    stack size Default.STACK_SIZE \
    priority 27

  # ----------------------------------------------------------------------
  # Passive component instances
  # ----------------------------------------------------------------------

  instance posixTime: Svc.PosixTime base id 0x40010000

  instance rateGroupDriver: Svc.RateGroupDriver base id 0x40011000

  # 100 ms base-rate interval timer; startTimer() called via startRateGroups() in Main.cpp
  instance linuxTimer: Svc.LinuxTimer base id 0x40013000 \
  {
    phase Fpp.ToCpp.Phases.stopTasks """
    linuxTimer.quit();
    """
  }

  # ----------------------------------------------------------------------
  # Layer 1 — Drivers
  # ----------------------------------------------------------------------
  #
  # WSL host build: generate with -DFPRIME_USE_STUBBED_DRIVERS=ON so
  # LinuxI2cDriver compiles its stub (open() returns true, handlers return
  # I2C_OK with zero-filled buffers). There is no /dev/i2c-* on WSL.
  #
  # BeagleBone Black build: generate with the arm-hf-linux toolchain and omit
  # that flag, which selects the real chardev-backed LinuxI2cDriver.

  # GDS link. TcpClient (not TcpServer): the GDS acts as the TCP server and this
  # deployment connects out to it. configure()/start() happen in Topology.cpp
  # using state.hostname / state.port.
  instance comDriver: Drv.TcpClient base id 0x40014000

  # BQ25756E I2C bus on the BMS board.
  # NOTE: the device path below is the BeagleBone Black default. The BQ25756E
  # sits on the PC/104 bus, which on the BBB is /dev/i2c-2 (P9_19/P9_20).
  # Verify against your wiring before flight-adjacent testing.
  instance i2cDriverBms: Drv.LinuxI2cDriver base id 0x4001A000 \
  {
    phase Fpp.ToCpp.Phases.configComponents """
    // Stubbed build returns true regardless; real build returns false if the
    // bus is absent. Deliberately not asserted so the deployment still comes
    // up on a host without the BMS board attached (I2C errors then surface as
    // SimplifiedMpptIcManager i2cReadError/i2cWriteError events).
    (void) i2cDriverBms.open("/dev/i2c-2");
    """
  }

}
