module FeatherCdh {

    @ Layer 3 Active component. Monitors battery health, caches PowerState for SatStateMachine,
    @ and forwards SET_IC_REGISTER commands to MpptIcManager. No state machine — runs
    @ continuously regardless of satellite mode.
    active component EPSApplication {

        # ----------------------------------------------------------------------
        # Ports
        # ----------------------------------------------------------------------

        @ 1 Hz rate group tick; assembles and caches PowerState
        async input port schedIn: Svc.Sched

        @ Battery state pushed by MpptIcManager each tick; cached for next schedIn processing
        async input port batteryStateIn: FeatherCdh.BatteryStatePort

        @ Sync get called by SatStateMachine on its own thread; returns cached PowerState
        guarded input port powerStateGet: FeatherCdh.PowerStateGetPort

        @ Verbatim 8-bit register write, forwarded unconditionally to MpptIcManager
        output port writeReg8: FeatherCdh.Register8Port

        @ 8-bit set-bits (reg |= mask), forwarded unconditionally to MpptIcManager
        output port setBitsReg8: FeatherCdh.Register8Port

        @ 8-bit clear-bits (reg &= ~mask), forwarded unconditionally to MpptIcManager
        output port clearBitsReg8: FeatherCdh.Register8Port

        @ Verbatim 16-bit register write, forwarded unconditionally to MpptIcManager
        output port writeReg16: FeatherCdh.Register16Port

        @ 16-bit set-bits (reg |= mask), forwarded unconditionally to MpptIcManager
        output port setBitsReg16: FeatherCdh.Register16Port

        @ 16-bit clear-bits (reg &= ~mask), forwarded unconditionally to MpptIcManager
        output port clearBitsReg16: FeatherCdh.Register16Port

        @ Health ping input from Svc.Health
        async input port pingIn: Svc.Ping

        @ Health ping response back to Svc.Health
        output port pingOut: Svc.Ping

        # ----------------------------------------------------------------------
        # Commands
        # ----------------------------------------------------------------------

        @ Write a verbatim byte to an 8-bit BQ25756E register via MpptIcManager.
        @ Forwarded unconditionally.
        async command WRITE_REG8(
            regAddr: FeatherCdh.BQ25756Reg8,
            value: U8
        )

        @ Set (drive to 1) every bit of mask in an 8-bit BQ25756E register: reg |= mask.
        @ Read-modify-write; the read happens on MpptIcManager's thread.
        async command SET_BITS_REG8(
            regAddr: FeatherCdh.BQ25756Reg8,
            mask: U8
        )

        @ Clear (drive to 0) every bit of mask in an 8-bit BQ25756E register: reg &= ~mask.
        @ Read-modify-write; the read happens on MpptIcManager's thread.
        async command CLEAR_BITS_REG8(
            regAddr: FeatherCdh.BQ25756Reg8,
            mask: U8
        )

        @ Write a verbatim halfword to a 16-bit BQ25756E register via MpptIcManager.
        @ Forwarded unconditionally.
        async command WRITE_REG16(
            regAddr: FeatherCdh.BQ25756Reg16,
            value: U16
        )

        @ Set (drive to 1) every bit of mask in a 16-bit BQ25756E register: reg |= mask.
        @ Read-modify-write; the read happens on MpptIcManager's thread.
        async command SET_BITS_REG16(
            regAddr: FeatherCdh.BQ25756Reg16,
            mask: U16
        )

        @ Clear (drive to 0) every bit of mask in a 16-bit BQ25756E register: reg &= ~mask.
        @ Read-modify-write; the read happens on MpptIcManager's thread.
        async command CLEAR_BITS_REG16(
            regAddr: FeatherCdh.BQ25756Reg16,
            mask: U16
        )

        # ----------------------------------------------------------------------
        # Parameters
        # ----------------------------------------------------------------------

        @ Battery voltage threshold (mV) for LOW_BATTERY warning event
        param POWER_THRESHOLD: U32 default 0

        @ Battery voltage threshold (mV) for CRITICAL_BATTERY warning event
        param CRITICAL_THRESHOLD: U32 default 0

        # ----------------------------------------------------------------------
        # Events
        # ----------------------------------------------------------------------

        event lowBattery(
            vbatt_mV: U32
        ) severity warning high \
          format "Battery voltage {} mV is below POWER_THRESHOLD"

        event criticalBattery(
            vbatt_mV: U32
        ) severity warning high \
          format "Battery voltage {} mV is below CRITICAL_THRESHOLD"

        event icRegister8Forwarded(
            op: FeatherCdh.BQ25756RegOp,
            regAddr: FeatherCdh.BQ25756Reg8,
            value: U8
        ) severity activity high \
          format "{} forwarded for 8-bit reg {}: 0x{x}"

        event icRegister16Forwarded(
            op: FeatherCdh.BQ25756RegOp,
            regAddr: FeatherCdh.BQ25756Reg16,
            value: U16
        ) severity activity high \
          format "{} forwarded for 16-bit reg {}: 0x{x}"

        # ----------------------------------------------------------------------
        # Standard ports
        # ----------------------------------------------------------------------

        time get port timeCaller

        event port Log

        text event port LogText

        command recv port CmdDisp

        command reg port CmdReg

        command resp port CmdStatus

        param get port prmGet

        param set port prmSet

    }

}
