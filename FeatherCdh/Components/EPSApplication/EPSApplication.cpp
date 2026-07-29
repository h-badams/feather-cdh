// ======================================================================
// \title  EPSApplication.cpp
// \author john_tensorflow
// \brief  cpp file for EPSApplication component implementation class
// ======================================================================

#include "FeatherCdh/Components/EPSApplication/EPSApplication.hpp"

namespace FeatherCdh {

// ----------------------------------------------------------------------
// Component construction and destruction
// ----------------------------------------------------------------------

EPSApplication ::EPSApplication(const char* const compName) : EPSApplicationComponentBase(compName) {}

EPSApplication ::~EPSApplication() {}

// ----------------------------------------------------------------------
// Handler implementations for typed input ports
// ----------------------------------------------------------------------

void EPSApplication ::batteryStateIn_handler(FwIndexType portNum, FeatherCdh::BatteryState& batteryState) {
    m_batteryState = batteryState;
}

void EPSApplication ::pingIn_handler(FwIndexType portNum, U32 key) {
    this->pingOut_out(0, key);
}

FeatherCdh::PowerState EPSApplication ::powerStateGet_handler(FwIndexType portNum) {
    return m_powerState;
}

void EPSApplication ::schedIn_handler(FwIndexType portNum, U32 context) {
    Fw::ParamValid valid;
    U32 powerThreshold = this->paramGet_POWER_THRESHOLD(valid);
    U32 criticalThreshold = this->paramGet_CRITICAL_THRESHOLD(valid);

    U32 vbatt = m_batteryState.get_vbatt_mV();

    if (vbatt < powerThreshold) {
        this->log_WARNING_HI_lowBattery(vbatt);
    }
    if (vbatt < criticalThreshold) {
        this->log_WARNING_HI_criticalBattery(vbatt);
    }

    m_powerState.set_vbatt_mV(vbatt);
    m_powerState.set_chargingState(m_batteryState.get_chargingState());
    m_powerState.set_faultStatus(m_batteryState.get_faultStatus());
}

// ----------------------------------------------------------------------
// Handler implementations for commands
// ----------------------------------------------------------------------

// All six handlers are pure forwarding: the operation is encoded by which output port
// is invoked, and MpptIcManager does the read-modify-write for the set/clear variants.

void EPSApplication ::WRITE_REG8_cmdHandler(FwOpcodeType opCode,
                                            U32 cmdSeq,
                                            FeatherCdh::BQ25756Reg8 regAddr,
                                            U8 value) {
    this->writeReg8_out(0, regAddr, value);
    this->log_ACTIVITY_HI_icRegister8Forwarded(BQ25756RegOp::WRITE, regAddr, value);
    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

void EPSApplication ::SET_BITS_REG8_cmdHandler(FwOpcodeType opCode,
                                               U32 cmdSeq,
                                               FeatherCdh::BQ25756Reg8 regAddr,
                                               U8 mask) {
    this->setBitsReg8_out(0, regAddr, mask);
    this->log_ACTIVITY_HI_icRegister8Forwarded(BQ25756RegOp::SET_BITS, regAddr, mask);
    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

void EPSApplication ::CLEAR_BITS_REG8_cmdHandler(FwOpcodeType opCode,
                                                 U32 cmdSeq,
                                                 FeatherCdh::BQ25756Reg8 regAddr,
                                                 U8 mask) {
    this->clearBitsReg8_out(0, regAddr, mask);
    this->log_ACTIVITY_HI_icRegister8Forwarded(BQ25756RegOp::CLEAR_BITS, regAddr, mask);
    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

void EPSApplication ::WRITE_REG16_cmdHandler(FwOpcodeType opCode,
                                             U32 cmdSeq,
                                             FeatherCdh::BQ25756Reg16 regAddr,
                                             U16 value) {
    this->writeReg16_out(0, regAddr, value);
    this->log_ACTIVITY_HI_icRegister16Forwarded(BQ25756RegOp::WRITE, regAddr, value);
    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

void EPSApplication ::SET_BITS_REG16_cmdHandler(FwOpcodeType opCode,
                                                U32 cmdSeq,
                                                FeatherCdh::BQ25756Reg16 regAddr,
                                                U16 mask) {
    this->setBitsReg16_out(0, regAddr, mask);
    this->log_ACTIVITY_HI_icRegister16Forwarded(BQ25756RegOp::SET_BITS, regAddr, mask);
    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

void EPSApplication ::CLEAR_BITS_REG16_cmdHandler(FwOpcodeType opCode,
                                                  U32 cmdSeq,
                                                  FeatherCdh::BQ25756Reg16 regAddr,
                                                  U16 mask) {
    this->clearBitsReg16_out(0, regAddr, mask);
    this->log_ACTIVITY_HI_icRegister16Forwarded(BQ25756RegOp::CLEAR_BITS, regAddr, mask);
    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

}  // namespace FeatherCdh
