#include "TestState.hpp"

namespace FeatherCdh {

// ---------------------------------------------------------------------------
// Rule: BatteryState::Receive
//   batteryStateIn is cache-only — no events on receipt
// ---------------------------------------------------------------------------

bool EPSApplicationTestState::precondition__BatteryState__Receive() const {
    return true;
}

void EPSApplicationTestState::action__BatteryState__Receive() {
    this->clearHistory();

    BatteryState bs;
    bs.set_vbatt_mV(12000);
    bs.set_chargingState(BQ25756EChargingState::FAST_CHARGE_CC);
    bs.set_faultStatus(0);
    sendBatteryState(bs);

    ASSERT_EVENTS_SIZE(0);
}

// ---------------------------------------------------------------------------
// Rule: Tick::Nominal
//   vbatt well above thresholds → no warning events
// ---------------------------------------------------------------------------

bool EPSApplicationTestState::precondition__Tick__Nominal() const {
    return true;
}

void EPSApplicationTestState::action__Tick__Nominal() {
    this->clearHistory();
    m_powerThreshold = 0;
    m_criticalThreshold = 0;
    setParams();

    BatteryState bs;
    bs.set_vbatt_mV(15000);
    sendBatteryState(bs);
    sendSchedTick();

    ASSERT_EVENTS_SIZE(0);
    ASSERT_EVENTS_lowBattery_SIZE(0);
    ASSERT_EVENTS_criticalBattery_SIZE(0);
}

// ---------------------------------------------------------------------------
// Rule: Tick::LowBattery
//   vbatt below POWER_THRESHOLD but above CRITICAL_THRESHOLD → lowBattery only
// ---------------------------------------------------------------------------

bool EPSApplicationTestState::precondition__Tick__LowBattery() const {
    return true;
}

void EPSApplicationTestState::action__Tick__LowBattery() {
    this->clearHistory();
    m_powerThreshold = 10000;
    m_criticalThreshold = 5000;
    setParams();

    BatteryState bs;
    bs.set_vbatt_mV(8000);
    sendBatteryState(bs);
    sendSchedTick();

    ASSERT_EVENTS_lowBattery_SIZE(1);
    ASSERT_EVENTS_lowBattery(0, 8000);
    ASSERT_EVENTS_criticalBattery_SIZE(0);
}

// ---------------------------------------------------------------------------
// Rule: Tick::CriticalBattery
//   vbatt below both thresholds → both events fire
// ---------------------------------------------------------------------------

bool EPSApplicationTestState::precondition__Tick__CriticalBattery() const {
    return true;
}

void EPSApplicationTestState::action__Tick__CriticalBattery() {
    this->clearHistory();
    m_powerThreshold = 10000;
    m_criticalThreshold = 5000;
    setParams();

    BatteryState bs;
    bs.set_vbatt_mV(3000);
    sendBatteryState(bs);
    sendSchedTick();

    ASSERT_EVENTS_lowBattery_SIZE(1);
    ASSERT_EVENTS_lowBattery(0, 3000);
    ASSERT_EVENTS_criticalBattery_SIZE(1);
    ASSERT_EVENTS_criticalBattery(0, 3000);
}

// ---------------------------------------------------------------------------
// Rule: Tick::StaleBattery
//   Tick with no prior batteryStateIn (default 0 mV, thresholds 0) → no events
// ---------------------------------------------------------------------------

bool EPSApplicationTestState::precondition__Tick__StaleBattery() const {
    return true;
}

void EPSApplicationTestState::action__Tick__StaleBattery() {
    EPSApplicationTestState freshState;
    freshState.clearHistory();
    freshState.invoke_to_schedIn(0, 0);
    EPSApplicationTesterBase::dispatchOne(freshState.component);
    // 0 mV is not < 0 threshold
    ASSERT_EVENTS_SIZE(0);
}

// ---------------------------------------------------------------------------
// Rules: RegOp::*
//   Each of the six commands must fan out to its own output port, emit the
//   width-matched forwarding event tagged with the right operation, and return OK.
//   EPSApplication forwards only — the read-modify-write for SET/CLEAR happens in
//   MpptIcManager, so what is asserted here is the mask, not a post-modify value.
// ---------------------------------------------------------------------------

bool EPSApplicationTestState::precondition__RegOp__Write8() const {
    return true;
}

void EPSApplicationTestState::action__RegOp__Write8() {
    this->clearHistory();
    m_reg8Called = false;

    this->sendCmd_WRITE_REG8(TEST_INSTANCE_ID, 1, BQ25756Reg8::MPPT_CONT, 0x01);
    EPSApplicationTesterBase::dispatchOne(this->component);

    ASSERT_from_writeReg8_SIZE(1);
    ASSERT_from_writeReg8(0, BQ25756Reg8::MPPT_CONT, static_cast<U8>(0x01));
    // The other five ports must stay silent
    ASSERT_from_setBitsReg8_SIZE(0);
    ASSERT_from_clearBitsReg8_SIZE(0);
    ASSERT_from_writeReg16_SIZE(0);
    ASSERT_from_setBitsReg16_SIZE(0);
    ASSERT_from_clearBitsReg16_SIZE(0);

    ASSERT_TRUE(m_reg8Called);
    ASSERT_EQ(m_lastRegOp, BQ25756RegOp::WRITE);
    ASSERT_EQ(m_lastReg8Addr, BQ25756Reg8::MPPT_CONT);
    ASSERT_EQ(m_lastReg8Value, static_cast<U8>(0x01));

    ASSERT_EVENTS_icRegister8Forwarded_SIZE(1);
    ASSERT_EVENTS_icRegister8Forwarded(0, BQ25756RegOp::WRITE, BQ25756Reg8::MPPT_CONT,
                                       static_cast<U8>(0x01));
    ASSERT_EVENTS_icRegister16Forwarded_SIZE(0);
    ASSERT_CMD_RESPONSE_SIZE(1);
    ASSERT_CMD_RESPONSE(0, 0x0, 1,
                        Fw::CmdResponse::OK);
}

bool EPSApplicationTestState::precondition__RegOp__SetBits8() const {
    return true;
}

void EPSApplicationTestState::action__RegOp__SetBits8() {
    this->clearHistory();
    m_reg8Called = false;

    this->sendCmd_SET_BITS_REG8(TEST_INSTANCE_ID, 1, BQ25756Reg8::ADC_CONT, 0x80);
    EPSApplicationTesterBase::dispatchOne(this->component);

    ASSERT_from_setBitsReg8_SIZE(1);
    ASSERT_from_setBitsReg8(0, BQ25756Reg8::ADC_CONT, static_cast<U8>(0x80));
    ASSERT_from_writeReg8_SIZE(0);
    ASSERT_from_clearBitsReg8_SIZE(0);

    ASSERT_TRUE(m_reg8Called);
    ASSERT_EQ(m_lastRegOp, BQ25756RegOp::SET_BITS);
    ASSERT_EQ(m_lastReg8Addr, BQ25756Reg8::ADC_CONT);
    ASSERT_EQ(m_lastReg8Value, static_cast<U8>(0x80));

    ASSERT_EVENTS_icRegister8Forwarded_SIZE(1);
    ASSERT_EVENTS_icRegister8Forwarded(0, BQ25756RegOp::SET_BITS, BQ25756Reg8::ADC_CONT,
                                       static_cast<U8>(0x80));
    ASSERT_CMD_RESPONSE_SIZE(1);
    ASSERT_CMD_RESPONSE(0, 0x1, 1,
                        Fw::CmdResponse::OK);
}

bool EPSApplicationTestState::precondition__RegOp__ClearBits8() const {
    return true;
}

void EPSApplicationTestState::action__RegOp__ClearBits8() {
    this->clearHistory();
    m_reg8Called = false;

    this->sendCmd_CLEAR_BITS_REG8(TEST_INSTANCE_ID, 1, BQ25756Reg8::MPPT_CONT, 0x01);
    EPSApplicationTesterBase::dispatchOne(this->component);

    ASSERT_from_clearBitsReg8_SIZE(1);
    ASSERT_from_clearBitsReg8(0, BQ25756Reg8::MPPT_CONT, static_cast<U8>(0x01));
    ASSERT_from_writeReg8_SIZE(0);
    ASSERT_from_setBitsReg8_SIZE(0);

    ASSERT_TRUE(m_reg8Called);
    ASSERT_EQ(m_lastRegOp, BQ25756RegOp::CLEAR_BITS);
    ASSERT_EQ(m_lastReg8Addr, BQ25756Reg8::MPPT_CONT);
    ASSERT_EQ(m_lastReg8Value, static_cast<U8>(0x01));

    ASSERT_EVENTS_icRegister8Forwarded_SIZE(1);
    ASSERT_EVENTS_icRegister8Forwarded(0, BQ25756RegOp::CLEAR_BITS, BQ25756Reg8::MPPT_CONT,
                                       static_cast<U8>(0x01));
    ASSERT_CMD_RESPONSE_SIZE(1);
    ASSERT_CMD_RESPONSE(0, 0x2, 1,
                        Fw::CmdResponse::OK);
}

bool EPSApplicationTestState::precondition__RegOp__Write16() const {
    return true;
}

void EPSApplicationTestState::action__RegOp__Write16() {
    this->clearHistory();
    m_reg16Called = false;

    this->sendCmd_WRITE_REG16(TEST_INSTANCE_ID, 1, BQ25756Reg16::CHARGE_VOLT_LIM, 0x1234);
    EPSApplicationTesterBase::dispatchOne(this->component);

    ASSERT_from_writeReg16_SIZE(1);
    ASSERT_from_writeReg16(0, BQ25756Reg16::CHARGE_VOLT_LIM, static_cast<U16>(0x1234));
    ASSERT_from_setBitsReg16_SIZE(0);
    ASSERT_from_clearBitsReg16_SIZE(0);
    // A 16-bit command must not touch the 8-bit path
    ASSERT_from_writeReg8_SIZE(0);

    ASSERT_TRUE(m_reg16Called);
    ASSERT_EQ(m_lastRegOp, BQ25756RegOp::WRITE);
    ASSERT_EQ(m_lastReg16Addr, BQ25756Reg16::CHARGE_VOLT_LIM);
    ASSERT_EQ(m_lastReg16Value, static_cast<U16>(0x1234));

    ASSERT_EVENTS_icRegister16Forwarded_SIZE(1);
    ASSERT_EVENTS_icRegister16Forwarded(0, BQ25756RegOp::WRITE, BQ25756Reg16::CHARGE_VOLT_LIM,
                                        static_cast<U16>(0x1234));
    ASSERT_EVENTS_icRegister8Forwarded_SIZE(0);
    ASSERT_CMD_RESPONSE_SIZE(1);
    ASSERT_CMD_RESPONSE(0, 0x3, 1,
                        Fw::CmdResponse::OK);
}

bool EPSApplicationTestState::precondition__RegOp__SetBits16() const {
    return true;
}

void EPSApplicationTestState::action__RegOp__SetBits16() {
    this->clearHistory();
    m_reg16Called = false;

    this->sendCmd_SET_BITS_REG16(TEST_INSTANCE_ID, 1, BQ25756Reg16::CHARGE_CURR_LIM, 0x07FC);
    EPSApplicationTesterBase::dispatchOne(this->component);

    ASSERT_from_setBitsReg16_SIZE(1);
    ASSERT_from_setBitsReg16(0, BQ25756Reg16::CHARGE_CURR_LIM, static_cast<U16>(0x07FC));
    ASSERT_from_writeReg16_SIZE(0);
    ASSERT_from_clearBitsReg16_SIZE(0);

    ASSERT_TRUE(m_reg16Called);
    ASSERT_EQ(m_lastRegOp, BQ25756RegOp::SET_BITS);
    ASSERT_EQ(m_lastReg16Addr, BQ25756Reg16::CHARGE_CURR_LIM);
    ASSERT_EQ(m_lastReg16Value, static_cast<U16>(0x07FC));

    ASSERT_EVENTS_icRegister16Forwarded_SIZE(1);
    ASSERT_EVENTS_icRegister16Forwarded(0, BQ25756RegOp::SET_BITS, BQ25756Reg16::CHARGE_CURR_LIM,
                                        static_cast<U16>(0x07FC));
    ASSERT_CMD_RESPONSE_SIZE(1);
    ASSERT_CMD_RESPONSE(0, 0x4, 1,
                        Fw::CmdResponse::OK);
}

bool EPSApplicationTestState::precondition__RegOp__ClearBits16() const {
    return true;
}

void EPSApplicationTestState::action__RegOp__ClearBits16() {
    this->clearHistory();
    m_reg16Called = false;

    this->sendCmd_CLEAR_BITS_REG16(TEST_INSTANCE_ID, 1, BQ25756Reg16::TERM_CURR_LIM, 0xFF00);
    EPSApplicationTesterBase::dispatchOne(this->component);

    ASSERT_from_clearBitsReg16_SIZE(1);
    ASSERT_from_clearBitsReg16(0, BQ25756Reg16::TERM_CURR_LIM, static_cast<U16>(0xFF00));
    ASSERT_from_writeReg16_SIZE(0);
    ASSERT_from_setBitsReg16_SIZE(0);

    ASSERT_TRUE(m_reg16Called);
    ASSERT_EQ(m_lastRegOp, BQ25756RegOp::CLEAR_BITS);
    ASSERT_EQ(m_lastReg16Addr, BQ25756Reg16::TERM_CURR_LIM);
    ASSERT_EQ(m_lastReg16Value, static_cast<U16>(0xFF00));

    ASSERT_EVENTS_icRegister16Forwarded_SIZE(1);
    ASSERT_EVENTS_icRegister16Forwarded(0, BQ25756RegOp::CLEAR_BITS, BQ25756Reg16::TERM_CURR_LIM,
                                        static_cast<U16>(0xFF00));
    ASSERT_CMD_RESPONSE_SIZE(1);
    ASSERT_CMD_RESPONSE(0, 0x5, 1,
                        Fw::CmdResponse::OK);
}

// ---------------------------------------------------------------------------
// Rule: PowerStateGet::Check
//   After receive+tick, powerStateGet returns cached PowerState with correct fields
// ---------------------------------------------------------------------------

bool EPSApplicationTestState::precondition__PowerStateGet__Check() const {
    return true;
}

void EPSApplicationTestState::action__PowerStateGet__Check() {
    this->clearHistory();
    m_powerThreshold = 0;
    m_criticalThreshold = 0;
    setParams();

    BatteryState bs;
    bs.set_vbatt_mV(21000);
    bs.set_chargingState(BQ25756EChargingState::TAPER_CHARGE_CV);
    bs.set_faultStatus(0x00);
    sendBatteryState(bs);
    sendSchedTick();

    PowerState ps = this->invoke_to_powerStateGet(0);

    ASSERT_EQ(ps.get_vbatt_mV(), static_cast<U32>(21000));
    ASSERT_EQ(ps.get_chargingState(), BQ25756EChargingState::TAPER_CHARGE_CV);
    ASSERT_EQ(ps.get_faultStatus(), static_cast<U8>(0x00));
}

}  // namespace FeatherCdh
