// ======================================================================
// \title  SimplifiedMpptIcManager.cpp
// \author john_tensorflow
// \brief  cpp file for SimplifiedMpptIcManager component implementation class
// ======================================================================

#include "FeatherCdh/Components/SimplifiedMpptIcManager/SimplifiedMpptIcManager.hpp"

namespace FeatherCdh {

// ----------------------------------------------------------------------
// Component construction and destruction
// ----------------------------------------------------------------------

SimplifiedMpptIcManager::SimplifiedMpptIcManager(const char* const compName)
    : SimplifiedMpptIcManagerComponentBase(compName) {}

SimplifiedMpptIcManager::~SimplifiedMpptIcManager() {}

// ----------------------------------------------------------------------
// Handler implementations for typed input ports
// ----------------------------------------------------------------------

void SimplifiedMpptIcManager::intPin_handler(FwIndexType portNum, Os::RawTime& cycleStart) {
    // Note for the MVP we don't check fault registers, we just give off a warning
    this->log_WARNING_HI_faultInterrupt();
}

void SimplifiedMpptIcManager::schedIn_handler(FwIndexType portNum, U32 context) {
    BatteryState state;

    // --- ADC readings (16-bit) ---
    U16 raw16 = 0;

    if (readReg16(BQ25756Reg16::VBAT_ADC, raw16) == Drv::I2cStatus::I2C_OK) {
        state.set_vbatt_mV(static_cast<U32>(raw16) * 2);  // 2 mV/LSB
    }
    if (readReg16(BQ25756Reg16::VAC_ADC, raw16) == Drv::I2cStatus::I2C_OK) {
        state.set_vac_mV(static_cast<U32>(raw16) * 2);    // 2 mV/LSB
    }
    if (readReg16(BQ25756Reg16::VFB_ADC, raw16) == Drv::I2cStatus::I2C_OK) {
        state.set_vfb_mV(static_cast<U32>(raw16) * 2);    // 2 mV/LSB
    }
    if (readReg16(BQ25756Reg16::IBAT_ADC, raw16) == Drv::I2cStatus::I2C_OK) {
        state.set_ibatt_raw(raw16);
    }
    if (readReg16(BQ25756Reg16::IAC_ADC, raw16) == Drv::I2cStatus::I2C_OK) {
        state.set_iac_raw(raw16);
    }
    if (readReg16(BQ25756Reg16::TS_ADC, raw16) == Drv::I2cStatus::I2C_OK) {
        state.set_ts_raw(raw16);
    }

    // --- Status registers (8-bit) ---
    U8 raw8 = 0;

    if (readReg8(BQ25756Reg8::CHARGER_STATUS_1, raw8) == Drv::I2cStatus::I2C_OK) {
        state.set_chargingState(static_cast<BQ25756EChargingState::T>(raw8 & 0x07));
    }
    if (readReg8(BQ25756Reg8::CHARGER_STATUS_2, raw8) == Drv::I2cStatus::I2C_OK) {
        state.set_chargerStatus2(raw8);
    }
    if (readReg8(BQ25756Reg8::CHARGER_STATUS_3, raw8) == Drv::I2cStatus::I2C_OK) {
        state.set_chargerStatus3(raw8);
    }
    if (readReg8(BQ25756Reg8::FAULT_STATUS, raw8) == Drv::I2cStatus::I2C_OK) {
        state.set_faultStatus(raw8);
    }
    if (readReg8(BQ25756Reg8::FAULT_FLAG, raw8) == Drv::I2cStatus::I2C_OK) {
        state.set_faultFlag(raw8);
    }
    if (readReg8(BQ25756Reg8::MPPT_CONT, raw8) == Drv::I2cStatus::I2C_OK) {
        state.set_mppt_enabled((raw8 & 0x01) != 0);
    }

    // Emit telemetry
    this->tlmWrite_VBATT_MV(state.get_vbatt_mV());
    this->tlmWrite_IBATT_RAW(state.get_ibatt_raw());
    this->tlmWrite_VAC_MV(state.get_vac_mV());
    this->tlmWrite_IAC_RAW(state.get_iac_raw());
    this->tlmWrite_CHARGING_STATE(state.get_chargingState());

    // Push BatteryState to EPSApplication
    this->batteryStateOut_out(0, state);
}

void SimplifiedMpptIcManager::writeReg8_handler(FwIndexType portNum,
                                                 const FeatherCdh::BQ25756Reg8& regAddr,
                                                 U8 value) {
    if (writeReg8(regAddr, value) == Drv::I2cStatus::I2C_OK) {
        this->log_ACTIVITY_HI_register8Written(BQ25756RegOp::WRITE, regAddr, value);
    }
    // i2cWriteError already emitted inside writeReg8 on failure
}

void SimplifiedMpptIcManager::setBitsReg8_handler(FwIndexType portNum,
                                                   const FeatherCdh::BQ25756Reg8& regAddr,
                                                   U8 mask) {
    readModifyWrite8(BQ25756RegOp::SET_BITS, regAddr, mask);
}

void SimplifiedMpptIcManager::clearBitsReg8_handler(FwIndexType portNum,
                                                     const FeatherCdh::BQ25756Reg8& regAddr,
                                                     U8 mask) {
    readModifyWrite8(BQ25756RegOp::CLEAR_BITS, regAddr, mask);
}

void SimplifiedMpptIcManager::writeReg16_handler(FwIndexType portNum,
                                                  const FeatherCdh::BQ25756Reg16& regAddr,
                                                  U16 value) {
    if (writeReg16(regAddr, value) == Drv::I2cStatus::I2C_OK) {
        this->log_ACTIVITY_HI_register16Written(BQ25756RegOp::WRITE, regAddr, value);
    }
    // i2cWriteError already emitted inside writeReg16 on failure
}

void SimplifiedMpptIcManager::setBitsReg16_handler(FwIndexType portNum,
                                                    const FeatherCdh::BQ25756Reg16& regAddr,
                                                    U16 mask) {
    readModifyWrite16(BQ25756RegOp::SET_BITS, regAddr, mask);
}

void SimplifiedMpptIcManager::clearBitsReg16_handler(FwIndexType portNum,
                                                      const FeatherCdh::BQ25756Reg16& regAddr,
                                                      U16 mask) {
    readModifyWrite16(BQ25756RegOp::CLEAR_BITS, regAddr, mask);
}

// ----------------------------------------------------------------------
// Private helpers
// ----------------------------------------------------------------------

void SimplifiedMpptIcManager::readModifyWrite8(BQ25756RegOp::T op, BQ25756Reg8 reg, U8 mask) {
    U8 current = 0;
    if (readReg8(reg, current) != Drv::I2cStatus::I2C_OK) {
        // i2cReadError already emitted; do not write a value derived from a bad read
        return;
    }

    const U8 updated = (op == BQ25756RegOp::SET_BITS) ? static_cast<U8>(current | mask)
                                                      : static_cast<U8>(current & ~mask);

    if (writeReg8(reg, updated) == Drv::I2cStatus::I2C_OK) {
        this->log_ACTIVITY_HI_register8Written(op, reg, updated);
    }
}

void SimplifiedMpptIcManager::readModifyWrite16(BQ25756RegOp::T op, BQ25756Reg16 reg, U16 mask) {
    U16 current = 0;
    if (readReg16(reg, current) != Drv::I2cStatus::I2C_OK) {
        // i2cReadError already emitted; do not write a value derived from a bad read
        return;
    }

    const U16 updated = (op == BQ25756RegOp::SET_BITS) ? static_cast<U16>(current | mask)
                                                       : static_cast<U16>(current & ~mask);

    if (writeReg16(reg, updated) == Drv::I2cStatus::I2C_OK) {
        this->log_ACTIVITY_HI_register16Written(op, reg, updated);
    }
}

Drv::I2cStatus SimplifiedMpptIcManager::writeReg8(BQ25756Reg8 reg, U8 value) {
    U8 buf[2] = { static_cast<U8>(reg.e), value };
    Fw::Buffer txBuf(buf, sizeof(buf));
    Drv::I2cStatus status = this->busWrite_out(0, BQ25756E_ADDR, txBuf);
    if (status != Drv::I2cStatus::I2C_OK) {
        this->log_WARNING_HI_i2cWriteError(static_cast<U8>(reg.e), status);
    }
    return status;
}

Drv::I2cStatus SimplifiedMpptIcManager::writeReg16(BQ25756Reg16 reg, U16 value) {
    // Little-endian: LSB first
    U8 buf[3] = { static_cast<U8>(reg.e),
                  static_cast<U8>(value & 0xFF),
                  static_cast<U8>(value >> 8) };
    Fw::Buffer txBuf(buf, sizeof(buf));
    Drv::I2cStatus status = this->busWrite_out(0, BQ25756E_ADDR, txBuf);
    if (status != Drv::I2cStatus::I2C_OK) {
        this->log_WARNING_HI_i2cWriteError(static_cast<U8>(reg.e), status);
    }
    return status;
}

Drv::I2cStatus SimplifiedMpptIcManager::readReg8(BQ25756Reg8 reg, U8& value) {
    U8 regByte = static_cast<U8>(reg.e);
    Fw::Buffer txBuf(&regByte, 1);
    Fw::Buffer rxBuf(&value, 1);
    Drv::I2cStatus status = this->busWriteRead_out(0, BQ25756E_ADDR, txBuf, rxBuf);
    if (status != Drv::I2cStatus::I2C_OK) {
        this->log_WARNING_HI_i2cReadError(static_cast<U8>(reg.e), status);
    }
    return status;
}

Drv::I2cStatus SimplifiedMpptIcManager::readReg16(BQ25756Reg16 reg, U16& value) {
    U8 regByte = static_cast<U8>(reg.e);
    U8 rxBytes[2] = {};
    Fw::Buffer txBuf(&regByte, 1);
    Fw::Buffer rxBuf(rxBytes, 2);
    Drv::I2cStatus status = this->busWriteRead_out(0, BQ25756E_ADDR, txBuf, rxBuf);
    if (status != Drv::I2cStatus::I2C_OK) {
        this->log_WARNING_HI_i2cReadError(static_cast<U8>(reg.e), status);
        return status;
    }
    // Little-endian: rxBytes[0] is LSB, rxBytes[1] is MSB
    value = static_cast<U16>((static_cast<U16>(rxBytes[1]) << 8) | rxBytes[0]);
    return status;
}

}  // namespace FeatherCdh
