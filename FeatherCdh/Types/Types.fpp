module Sat {

    @ Satellite operational mode - owned by SatStateMachine; never imported by Layer 3 or below
    enum Mode : U8 {
        Safe    = 0  @< Initial and emergency mode
        Standby = 1  @< Normal operations
    }

}

module Comms {

    @ Comms subsystem mode - received by CommsApplication from SatStateMachine
    enum CommsMode : U8 {
        Safe   = 0  @< ComQueue drain suppressed; no autonomous downlink
        Normal = 1  @< ComQueue drained each 10 Hz tick; autonomous downlink active
    }

}

module FeatherCdh {

    # ------------------------------------------------------------------
    # BQ25756E enumerations
    # ------------------------------------------------------------------

    @ BQ25756E charging state - CHARGER_STATUS_1 (0x21) bits [2:0]
    enum BQ25756EChargingState : U8 {
        NOT_CHARGING    = 0x00  @< No charging in progress
        TRICKLE_CHARGE  = 0x01  @< VFB below VBAT_SHORT threshold
        PRE_CHARGE      = 0x02  @< VBAT_SHORT <= VFB < VBAT_LOWV
        FAST_CHARGE_CC  = 0x03  @< Constant-current fast charge
        TAPER_CHARGE_CV = 0x04  @< Constant-voltage taper charge
        RESERVED        = 0x05
        TOP_OFF_TIMER   = 0x06  @< Top-off timer active
        CHARGE_DONE     = 0x07  @< Charge termination done
    }

    @ Register access operation - used in the register-op events to say which of
    @ WRITE / SET_BITS / CLEAR_BITS produced the transaction
    enum BQ25756RegOp : U8 {
        WRITE      = 0x00  @< Write the verbatim value; single I2C transaction
        SET_BITS   = 0x01  @< Read-modify-write: reg |= mask
        CLEAR_BITS = 0x02  @< Read-modify-write: reg &= ~mask
    }

    @ BQ25756E 8-bit (single-byte) register addresses. Argument type of the
    @ WRITE_REG8 / SET_BITS_REG8 / CLEAR_BITS_REG8 commands, so the ground can only
    @ name a register that really is one byte wide.
    @
    @ Registers marked read-only accept no writes; the device ignores them. Note that
    @ CHARGER_FLAG_1/2 and FAULT_FLAG are additionally *cleared on read*, so aiming a
    @ SET_BITS/CLEAR_BITS (which must read first) at those three wipes the flags as a
    @ side effect and then writes nothing. Use WRITE_REG8 semantics knowingly there.
    enum BQ25756Reg8 : U8 {
        PRECHARGE_TERM_CONT     = 0x14  @< Precharge and termination control
        TIME_CONT               = 0x15  @< Timer control; disable internal watchdog here
        THR_STG_CHARGE_CONT     = 0x16  @< Three-stage charge control
        CHARGER_CONT            = 0x17  @< Charger control; bit 5 = WD_RST (watchdog kick only)
        PIN_CONT_REG            = 0x18  @< Pin control
        POW_PATH_REV_CONT       = 0x19  @< Power path and reverse mode control; bit 7 = REG_RST
        MPPT_CONT               = 0x1A  @< MPPT control; bit 0 = EN_MPPT; bits [2:1] = FULL_SWEEP_TMR
        CHARGE_THRESH_CONT      = 0x1B  @< Charging threshold control
        CHARGE_REGION_CONT      = 0x1C  @< Charging region behavior control
        REV_THRESH_CONT         = 0x1D  @< Reverse mode threshold control
        REV_UNDERVOLT_CONT      = 0x1E  @< Reverse undervoltage control
        CHARGER_STATUS_1        = 0x21  @< Charger status 1 (read-only); bits [2:0] = charging state
        CHARGER_STATUS_2        = 0x22  @< Charger status 2 (read-only)
        CHARGER_STATUS_3        = 0x23  @< Charger status 3 (read-only)
        FAULT_STATUS            = 0x24  @< Fault status (read-only)
        CHARGER_FLAG_1          = 0x25  @< Charger flag 1 (read-only, cleared on read)
        CHARGER_FLAG_2          = 0x26  @< Charger flag 2 (read-only, cleared on read)
        FAULT_FLAG              = 0x27  @< Fault flag (read-only, cleared on read)
        CHARGER_MASK_1          = 0x28  @< INT mask 1
        CHARGER_MASK_2          = 0x29  @< INT mask 2
        FAULT_MASK              = 0x2A  @< Fault INT mask
        ADC_CONT                = 0x2B  @< ADC control; enable and mode select
        ADC_CHANNEL_CONT        = 0x2C  @< ADC channel enable; ignored when EN_MPPT=1
        GATE_DRV_STRG_CONT      = 0x3B  @< Gate driver strength control
        GATE_DRV_DEATTIME_CONT  = 0x3C  @< Gate driver dead time control
        PART_INFO               = 0x3D  @< Part information / device ID (read-only)
        REV_BATT_DISCHARGE_CURR = 0x62  @< Reverse mode battery discharge current; bits [7:6] = IBAT_REV
    }

    @ BQ25756E 16-bit (two-byte, little-endian) register addresses. Argument type of the
    @ WRITE_REG16 / SET_BITS_REG16 / CLEAR_BITS_REG16 commands.
    @
    @ VAC_MAX_POW_POINT and the six *_ADC readings are read-only measurement outputs;
    @ the device ignores writes to them.
    enum BQ25756Reg16 : U8 {
        CHARGE_VOLT_LIM   = 0x00  @< Charge voltage limit; mV = raw * 2 + 1504
        CHARGE_CURR_LIM   = 0x02  @< Charge current limit; bits [10:2], 50 mA/LSB
        IMP_CURR_DPM_LIM  = 0x06  @< Input current DPM limit
        IMP_VOLT_DPM_LIM  = 0x08  @< Input voltage DPM limit
        REV_IMP_CURR_LIM  = 0x0A  @< Reverse mode input current limit
        REV_IMP_VOLT_LIM  = 0x0C  @< Reverse mode input voltage limit
        PRECHARGE_CURR_LIM = 0x10 @< Precharge current limit
        TERM_CURR_LIM     = 0x12  @< Termination current limit
        VAC_MAX_POW_POINT = 0x1F  @< VAC max power point detected (read-only)
        IAC_ADC           = 0x2D  @< Input current ADC reading (read-only)
        IBAT_ADC          = 0x2F  @< Battery current ADC reading (read-only)
        VAC_ADC           = 0x31  @< Input voltage ADC reading; 2 mV/LSB (read-only)
        VBAT_ADC          = 0x33  @< Battery voltage ADC reading; 2 mV/LSB (read-only)
        TS_ADC            = 0x37  @< Temperature sensor ADC reading (read-only)
        VFB_ADC           = 0x39  @< Feedback voltage ADC reading; 2 mV/LSB (read-only)
    }

    # ------------------------------------------------------------------
    # Shared data structs
    # ------------------------------------------------------------------

    @ Full BQ25756E measurement and status snapshot — published by MpptIcManager each tick
    struct BatteryState {
        vbatt_mV:      U32,  @< Battery voltage in mV (VBAT_ADC * 2)
        ibatt_raw:     U16,  @< Battery current raw ADC (scaling TBD)
        vac_mV:        U32,  @< Input voltage in mV (VAC_ADC * 2)
        iac_raw:       U16,  @< Input current raw ADC (scaling TBD)
        vfb_mV:        U32,  @< Feedback voltage in mV (VFB_ADC * 2)
        ts_raw:        U16,  @< Temperature sensor raw ADC (scaling TBD)
        chargingState: BQ25756EChargingState,
        chargerStatus2: U8,
        chargerStatus3: U8,
        faultStatus:   U8,
        faultFlag:     U8,
        mppt_enabled:  bool  @< EN_MPPT bit from MPPT_CONT (0x1A bit 0)
    } default {
        chargingState = BQ25756EChargingState.NOT_CHARGING
        mppt_enabled = false
    }

    @ Power state cache — assembled by EPSApplication, read by SatStateMachine via powerStateGet
    struct PowerState {
        vbatt_mV:      U32,
        chargingState: BQ25756EChargingState,
        faultStatus:   U8
    } default {
        chargingState = BQ25756EChargingState.NOT_CHARGING
    }

    # ------------------------------------------------------------------
    # Custom ports
    # ------------------------------------------------------------------

    @ Battery state from MpptIcManager to EPSApplication (async, queued)
    port BatteryStatePort(ref batteryState: BatteryState)

    @ 8-bit register operation from EPSApplication to MpptIcManager (async, queued).
    @ Shared by the writeReg8 / setBitsReg8 / clearBitsReg8 connections — the operation
    @ is carried by *which* port is invoked, not by a field.
    port Register8Port(regAddr: BQ25756Reg8, value: U8)

    @ 16-bit register operation from EPSApplication to MpptIcManager (async, queued).
    @ Shared by the writeReg16 / setBitsReg16 / clearBitsReg16 connections.
    port Register16Port(regAddr: BQ25756Reg16, value: U16)

    @ Sync get port: SatStateMachine calls into EPSApplication to retrieve cached PowerState
    port PowerStateGetPort() -> PowerState

    @ Mode command from SatStateMachine to CommsApplication
    port CommsModePort(mode: Comms.CommsMode)

}
