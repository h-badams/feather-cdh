module FeatherCdh {

  # ----------------------------------------------------------------------
  # Symbolic constants for port numbers
  # ----------------------------------------------------------------------

  enum Ports_RateGroups {
    rateGroup10Hz = 0
    rateGroup1Hz  = 1
  }

  topology FeatherCdhEpsTestDeployment {

  # ----------------------------------------------------------------------
  # Subtopology imports
  # ----------------------------------------------------------------------
    import CdhCore.Subtopology

    # ComCcsds.Subtopology (NOT FramingSubtopology): this variant already
    # instantiates Svc.ComStub as the Com Adapter and makes all 5 Svc.Com
    # connections internally. The flight design uses FramingSubtopology with
    # HC12Manager supplying those endpoints; this EPS test branch has no radio,
    # so the stock ComStub + TCP link to the GDS is used instead.
    import ComCcsds.Subtopology

    # Provides prmDb, which backs EPSApplication's POWER_THRESHOLD and
    # CRITICAL_THRESHOLD parameters.
    import FileHandling.Subtopology

  # ----------------------------------------------------------------------
  # Instances used in the topology
  # ----------------------------------------------------------------------

    # Scheduling infrastructure
    instance linuxTimer
    instance posixTime
    instance rateGroupDriver
    instance rateGroup10Hz
    instance rateGroup1Hz

    # Layer 3 — Application Components
    instance epsApplication

    # Layer 2 — Hardware Managers
    instance mpptIcManager

    # Layer 1 — Drivers
    instance i2cDriverBms
    instance comDriver

  # ----------------------------------------------------------------------
  # Pattern graph specifiers
  # ----------------------------------------------------------------------

    command   connections instance CdhCore.cmdDisp
    event     connections instance CdhCore.events
    telemetry connections instance CdhCore.tlmSend
    text event connections instance CdhCore.textLogger
    health    connections instance CdhCore.$health
    param     connections instance FileHandling.prmDb
    time      connections instance posixTime

  # ----------------------------------------------------------------------
  # Direct graph specifiers
  # ----------------------------------------------------------------------

    connections RateGroups {
      # 100 ms base tick → RateGroupDriver
      linuxTimer.CycleOut -> rateGroupDriver.CycleIn

      # 10 Hz group (divisor 1)
      rateGroupDriver.CycleOut[Ports_RateGroups.rateGroup10Hz] -> rateGroup10Hz.CycleIn
      # ComQueue drain. In the flight design CommsApplication owns this port and
      # varies the rate by satellite mode; CommsApplication is not built on this
      # branch, so the rate group drives it at a fixed 10 Hz. Without this
      # connection the build still succeeds but NOTHING is ever downlinked.
      rateGroup10Hz.RateGroupMemberOut[0] -> ComCcsds.comQueue.run
      rateGroup10Hz.RateGroupMemberOut[1] -> ComCcsds.aggregator.timeout

      # 1 Hz group (divisor 10).
      # mpptIcManager occupies slot 0 so it pushes a fresh BatteryState into
      # epsApplication's queue before epsApplication's schedIn (slot 1) runs.
      rateGroupDriver.CycleOut[Ports_RateGroups.rateGroup1Hz] -> rateGroup1Hz.CycleIn
      rateGroup1Hz.RateGroupMemberOut[0] -> mpptIcManager.schedIn
      rateGroup1Hz.RateGroupMemberOut[1] -> epsApplication.schedIn
      rateGroup1Hz.RateGroupMemberOut[2] -> CdhCore.$health.Run
      rateGroup1Hz.RateGroupMemberOut[3] -> CdhCore.tlmSend.Run
      rateGroup1Hz.RateGroupMemberOut[4] -> CdhCore.cmdDisp.run
      rateGroup1Hz.RateGroupMemberOut[5] -> FileHandling.fileDownlink.Run
      rateGroup1Hz.RateGroupMemberOut[6] -> FileHandling.fileManager.schedIn
      rateGroup1Hz.RateGroupMemberOut[7] -> ComCcsds.commsBufferManager.schedIn
    }

    connections EPS {
      # mpptIcManager ↔ BQ25756E over I2C (address 0x6A, 16-bit regs little-endian)
      mpptIcManager.busWrite     -> i2cDriverBms.write
      mpptIcManager.busWriteRead -> i2cDriverBms.writeRead

      # mpptIcManager → epsApplication: BatteryState each 1 Hz tick
      mpptIcManager.batteryStateOut -> epsApplication.batteryStateIn

      # epsApplication → mpptIcManager: register-op command forwarding. One connection
      # per (width, operation) pair, so the operation is carried by which port fires
      # and the register enum stays width-typed end to end.
      epsApplication.writeReg8      -> mpptIcManager.writeReg8
      epsApplication.setBitsReg8    -> mpptIcManager.setBitsReg8
      epsApplication.clearBitsReg8  -> mpptIcManager.clearBitsReg8
      epsApplication.writeReg16     -> mpptIcManager.writeReg16
      epsApplication.setBitsReg16   -> mpptIcManager.setBitsReg16
      epsApplication.clearBitsReg16 -> mpptIcManager.clearBitsReg16

      # NOTE: epsApplication.powerStateGet is intentionally unconnected. Its only
      # caller is SatStateMachine, which is not built on this branch. It is a
      # guarded *input* port, so leaving it unconnected is legal.
      #
      # NOTE: mpptIcManager.intPin is likewise unconnected (no GPIO interrupt
      # driver here); the BQ25756E is polled on the 1 Hz tick instead.
    }

    connections Comms {
      # comStub (supplied by ComCcsds.Subtopology) ↔ comDriver.
      # These are the Drv.ByteStreamDriverClient port names. Note ComStub keeps
      # the legacy drv* names in both v4.1.x and v4.2.x — the
      # toByteStreamDriver/byteStreamDriverReady/fromByteStreamDriver naming
      # applies only to components importing Drv.PassiveByteStreamDriverClient.
      ComCcsds.comStub.drvSendOut          -> comDriver.$send
      comDriver.ready                      -> ComCcsds.comStub.drvConnected
      comDriver.$recv                      -> ComCcsds.comStub.drvReceiveIn
      ComCcsds.comStub.drvReceiveReturnOut -> comDriver.recvReturnIn

      # comDriver borrows receive buffers from the ComCcsds buffer pool
      comDriver.allocate   -> ComCcsds.commsBufferManager.bufferGetCallee
      comDriver.deallocate -> ComCcsds.commsBufferManager.bufferSendIn
    }

    connections ComCcsds_CdhCore {
      # Events and telemetry into the ComQueue downlink pipeline
      CdhCore.events.PktSend  -> ComCcsds.comQueue.comPacketQueueIn[ComCcsds.Ports_ComPacketQueue.EVENTS]
      CdhCore.tlmSend.PktSend -> ComCcsds.comQueue.comPacketQueueIn[ComCcsds.Ports_ComPacketQueue.TELEMETRY]

      # Uplink: routed commands from ground → CmdDispatcher
      ComCcsds.fprimeRouter.commandOut -> CdhCore.cmdDisp.seqCmdBuff
      CdhCore.cmdDisp.seqCmdStatus     -> ComCcsds.fprimeRouter.cmdResponseIn
    }

    connections ComCcsds_FileHandling {
      FileHandling.fileDownlink.bufferSendOut -> ComCcsds.comQueue.bufferQueueIn[ComCcsds.Ports_ComBufferQueue.FILE]
      ComCcsds.comQueue.bufferReturnOut[ComCcsds.Ports_ComBufferQueue.FILE] -> FileHandling.fileDownlink.bufferReturn

      ComCcsds.fprimeRouter.fileOut         -> FileHandling.fileUplink.bufferSendIn
      FileHandling.fileUplink.bufferSendOut -> ComCcsds.fprimeRouter.fileBufferReturnIn
    }

    connections FeatherCdhEpsTestDeployment {

    }

  }

}
