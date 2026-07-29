#pragma once
#include "EPSApplicationGTestBase.hpp"
#include "FeatherCdh/Components/EPSApplication/EPSApplication.hpp"

namespace FeatherCdh {

class EPSApplicationTester : public EPSApplicationGTestBase {
  public:
    static constexpr FwEnumStoreType TEST_INSTANCE_ID = 0;
    static constexpr FwSizeType TEST_INSTANCE_QUEUE_DEPTH = 10;
    static constexpr U32 MAX_HISTORY_SIZE = 32;

    EPSApplication component;

    // Injectable state
    U32 m_powerThreshold = 0;
    U32 m_criticalThreshold = 0;
    // Last register op seen on any of the six forwarding ports. m_lastRegOp records which
    // port fired, so a rule can assert the operation as well as the address and value.
    BQ25756RegOp::T m_lastRegOp = BQ25756RegOp::WRITE;
    BQ25756Reg8 m_lastReg8Addr = BQ25756Reg8::PRECHARGE_TERM_CONT;
    U8 m_lastReg8Value = 0;
    BQ25756Reg16 m_lastReg16Addr = BQ25756Reg16::CHARGE_VOLT_LIM;
    U16 m_lastReg16Value = 0;
    bool m_reg8Called = false;
    bool m_reg16Called = false;

    EPSApplicationTester()
        : EPSApplicationGTestBase("EPSApplicationTester", MAX_HISTORY_SIZE),
          component("EPSApplication") {
        this->initComponents();
        this->connectPorts();
        this->clearHistory();
    }

    // Bodies provided by UT_AUTO_HELPERS
    void connectPorts();
    void initComponents();

    // Helpers used by rules
    void sendBatteryState(const BatteryState& bs) {
        this->invoke_to_batteryStateIn(0, const_cast<BatteryState&>(bs));
        EPSApplicationTesterBase::dispatchOne(this->component);
    }

    void sendSchedTick() {
        this->invoke_to_schedIn(0, 0);
        EPSApplicationTesterBase::dispatchOne(this->component);
    }

    void setParams() {
        this->paramSet_POWER_THRESHOLD(m_powerThreshold, Fw::ParamValid::VALID);
        this->paramSet_CRITICAL_THRESHOLD(m_criticalThreshold, Fw::ParamValid::VALID);
        this->component.loadParameters();
    }

  protected:
    void recordReg8(BQ25756RegOp::T op, const BQ25756Reg8& regAddr, U8 value) {
        m_lastRegOp = op;
        m_lastReg8Addr = regAddr;
        m_lastReg8Value = value;
        m_reg8Called = true;
    }

    void recordReg16(BQ25756RegOp::T op, const BQ25756Reg16& regAddr, U16 value) {
        m_lastRegOp = op;
        m_lastReg16Addr = regAddr;
        m_lastReg16Value = value;
        m_reg16Called = true;
    }

    void from_writeReg8_handler(FwIndexType portNum,
                                const BQ25756Reg8& regAddr, U8 value) override {
        this->pushFromPortEntry_writeReg8(regAddr, value);
        recordReg8(BQ25756RegOp::WRITE, regAddr, value);
    }

    void from_setBitsReg8_handler(FwIndexType portNum,
                                  const BQ25756Reg8& regAddr, U8 value) override {
        this->pushFromPortEntry_setBitsReg8(regAddr, value);
        recordReg8(BQ25756RegOp::SET_BITS, regAddr, value);
    }

    void from_clearBitsReg8_handler(FwIndexType portNum,
                                    const BQ25756Reg8& regAddr, U8 value) override {
        this->pushFromPortEntry_clearBitsReg8(regAddr, value);
        recordReg8(BQ25756RegOp::CLEAR_BITS, regAddr, value);
    }

    void from_writeReg16_handler(FwIndexType portNum,
                                 const BQ25756Reg16& regAddr, U16 value) override {
        this->pushFromPortEntry_writeReg16(regAddr, value);
        recordReg16(BQ25756RegOp::WRITE, regAddr, value);
    }

    void from_setBitsReg16_handler(FwIndexType portNum,
                                   const BQ25756Reg16& regAddr, U16 value) override {
        this->pushFromPortEntry_setBitsReg16(regAddr, value);
        recordReg16(BQ25756RegOp::SET_BITS, regAddr, value);
    }

    void from_clearBitsReg16_handler(FwIndexType portNum,
                                     const BQ25756Reg16& regAddr, U16 value) override {
        this->pushFromPortEntry_clearBitsReg16(regAddr, value);
        recordReg16(BQ25756RegOp::CLEAR_BITS, regAddr, value);
    }

    void from_pingOut_handler(FwIndexType portNum, U32 key) override {
        this->pushFromPortEntry_pingOut(key);
    }
};

}  // namespace FeatherCdh
