module FeatherCdh {

    @ Layer 2 Active component. Sole owner of BQ25756E MPPT charge controller over I2C.
    @ No init sequence — device runs on power-on register defaults until the operator
    @ register-access commands from the ground. Notably, ADC_CONT (0x2B) must be
    @ written by the operator before measurement telemetry reflects real values.
    @ Fault interrupts are logged and the INT line is cleared; no re-init is performed.
    active component SimplifiedMpptIcManager {

        # ----------------------------------------------------------------------
        # Ports
        # ----------------------------------------------------------------------

        @ 1 Hz rate group tick; reads all measurement registers and emits BatteryState
        async input port schedIn: Svc.Sched

        @ Write BQ25756E registers
        output port busWrite: Drv.I2c

        @ Read BQ25756E registers (write address then read in one repeated-start transaction)
        output port busWriteRead: Drv.I2cWriteRead

        @ BQ25756E INT pin interrupt — driven by LinuxGpioDriver.gpioInterrupt.
        @ INT is a 256 µs active-low pulse; it self-deasserts and requires no register read to release.
        @ Handler reads FAULT_STATUS and FAULT_FLAG to capture the source, then emits faultInterrupt.
        async input port intPin: Svc.Cycle

        @ Battery state output to EPSApplication on each tick
        output port batteryStateOut: FeatherCdh.BatteryStatePort

        @ Verbatim 8-bit register write forwarded from EPSApplication; always honored
        async input port writeReg8: FeatherCdh.Register8Port

        @ 8-bit set-bits (reg |= mask) forwarded from EPSApplication; read-modify-write
        async input port setBitsReg8: FeatherCdh.Register8Port

        @ 8-bit clear-bits (reg &= ~mask) forwarded from EPSApplication; read-modify-write
        async input port clearBitsReg8: FeatherCdh.Register8Port

        @ Verbatim 16-bit register write forwarded from EPSApplication; always honored
        async input port writeReg16: FeatherCdh.Register16Port

        @ 16-bit set-bits (reg |= mask) forwarded from EPSApplication; read-modify-write
        async input port setBitsReg16: FeatherCdh.Register16Port

        @ 16-bit clear-bits (reg &= ~mask) forwarded from EPSApplication; read-modify-write
        async input port clearBitsReg16: FeatherCdh.Register16Port

        # ----------------------------------------------------------------------
        # Events
        # ----------------------------------------------------------------------

        @ I2C read failed for a measurement or status register during a schedIn tick
        event i2cReadError(
            regAddr: U8,
            status: Drv.I2cStatus
        ) severity warning high \
          format "BQ25756E I2C read error at register 0x{x} with status {}" \
          throttle 5

        @ I2C write failed during a register-access call
        event i2cWriteError(
            regAddr: U8,
            status: Drv.I2cStatus
        ) severity warning high \
          format "BQ25756E I2C write error at register 0x{x} with status {}" \
          throttle 5

        @ BQ25756E INT pin asserted
        event faultInterrupt severity warning high \
          format "BQ25756E fault interrupt"

        @ An 8-bit register operation completed successfully. value is the byte actually
        @ written to the device, i.e. the post-modify contents for SET_BITS/CLEAR_BITS.
        event register8Written(
            op: FeatherCdh.BQ25756RegOp,
            regAddr: FeatherCdh.BQ25756Reg8,
            value: U8
        ) severity activity high \
          format "BQ25756E {} on 8-bit reg {}: wrote 0x{x}"

        @ A 16-bit register operation completed successfully. value is the halfword actually
        @ written to the device, i.e. the post-modify contents for SET_BITS/CLEAR_BITS.
        event register16Written(
            op: FeatherCdh.BQ25756RegOp,
            regAddr: FeatherCdh.BQ25756Reg16,
            value: U16
        ) severity activity high \
          format "BQ25756E {} on 16-bit reg {}: wrote 0x{x}"

        # ----------------------------------------------------------------------
        # Telemetry
        # ----------------------------------------------------------------------

        @ Battery voltage in mV (VBAT_ADC raw × 2); zero until ADC enabled via ground command
        telemetry VBATT_MV: U32

        @ Battery current raw ADC (scaling TBD); zero until ADC enabled via ground command
        telemetry IBATT_RAW: U16

        @ Input voltage in mV (VAC_ADC raw × 2); zero until ADC enabled via ground command
        telemetry VAC_MV: U32

        @ Input current raw ADC (scaling TBD); zero until ADC enabled via ground command
        telemetry IAC_RAW: U16

        @ BQ25756E charging state from CHARGER_STATUS_1 bits [2:0]
        telemetry CHARGING_STATE: FeatherCdh.BQ25756EChargingState

        # ----------------------------------------------------------------------
        # Standard ports
        # ----------------------------------------------------------------------

        time get port timeCaller

        telemetry port tlmOut

        event port Log

        text event port LogText

    }

}
