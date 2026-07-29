// ======================================================================
// \title  SimplifiedMpptIcManager.hpp
// \author john_tensorflow
// \brief  hpp file for SimplifiedMpptIcManager component implementation class
// ======================================================================

#ifndef FeatherCdh_SimplifiedMpptIcManager_HPP
#define FeatherCdh_SimplifiedMpptIcManager_HPP

#include "FeatherCdh/Components/SimplifiedMpptIcManager/SimplifiedMpptIcManagerComponentAc.hpp"

namespace FeatherCdh {

class SimplifiedMpptIcManager final : public SimplifiedMpptIcManagerComponentBase {
  public:
    // ----------------------------------------------------------------------
    // Component construction and destruction
    // ----------------------------------------------------------------------

    //! Construct SimplifiedMpptIcManager object
    SimplifiedMpptIcManager(const char* const compName  //!< The component name
    );

    //! Destroy SimplifiedMpptIcManager object
    ~SimplifiedMpptIcManager();

  private:
    // ----------------------------------------------------------------------
    // Constants
    // ----------------------------------------------------------------------

    //! BQ25756E I2C device address
    static constexpr U8 BQ25756E_ADDR = 0x6A;

    // ----------------------------------------------------------------------
    // Handler implementations for typed input ports
    // ----------------------------------------------------------------------

    //! Handler implementation for intPin
    //!
    //! BQ25756E INT pin interrupt — driven by LinuxGpioDriver.gpioInterrupt.
    //! INT is a 256 µs active-low pulse; it self-deasserts and requires no register read to release.
    //! Handler reads FAULT_STATUS and FAULT_FLAG to capture the source, then emits faultInterrupt.
    void intPin_handler(FwIndexType portNum,     //!< The port number
                        Os::RawTime& cycleStart  //!< Cycle start timestamp
                        ) override;

    //! Handler implementation for schedIn
    //!
    //! 1 Hz rate group tick; reads all measurement registers and emits BatteryState
    void schedIn_handler(FwIndexType portNum,  //!< The port number
                         U32 context           //!< The call order
                         ) override;

    //! Handler implementation for writeReg8
    //!
    //! Verbatim 8-bit register write forwarded from EPSApplication; always honored
    void writeReg8_handler(FwIndexType portNum,  //!< The port number
                           const FeatherCdh::BQ25756Reg8& regAddr,
                           U8 value) override;

    //! Handler implementation for setBitsReg8
    //!
    //! 8-bit set-bits (reg |= mask) forwarded from EPSApplication; read-modify-write
    void setBitsReg8_handler(FwIndexType portNum,  //!< The port number
                             const FeatherCdh::BQ25756Reg8& regAddr,
                             U8 mask) override;

    //! Handler implementation for clearBitsReg8
    //!
    //! 8-bit clear-bits (reg &= ~mask) forwarded from EPSApplication; read-modify-write
    void clearBitsReg8_handler(FwIndexType portNum,  //!< The port number
                               const FeatherCdh::BQ25756Reg8& regAddr,
                               U8 mask) override;

    //! Handler implementation for writeReg16
    //!
    //! Verbatim 16-bit register write forwarded from EPSApplication; always honored
    void writeReg16_handler(FwIndexType portNum,  //!< The port number
                            const FeatherCdh::BQ25756Reg16& regAddr,
                            U16 value) override;

    //! Handler implementation for setBitsReg16
    //!
    //! 16-bit set-bits (reg |= mask) forwarded from EPSApplication; read-modify-write
    void setBitsReg16_handler(FwIndexType portNum,  //!< The port number
                              const FeatherCdh::BQ25756Reg16& regAddr,
                              U16 mask) override;

    //! Handler implementation for clearBitsReg16
    //!
    //! 16-bit clear-bits (reg &= ~mask) forwarded from EPSApplication; read-modify-write
    void clearBitsReg16_handler(FwIndexType portNum,  //!< The port number
                                const FeatherCdh::BQ25756Reg16& regAddr,
                                U16 mask) override;

    // ----------------------------------------------------------------------
    // Private helpers
    // ----------------------------------------------------------------------

    //! Read-modify-write an 8-bit register: op selects |= mask or &= ~mask. Aborts without
    //! writing if the read fails (i2cReadError already emitted). Emits register8Written
    //! with the post-modify byte on success.
    void readModifyWrite8(BQ25756RegOp::T op, BQ25756Reg8 reg, U8 mask);

    //! Read-modify-write a 16-bit register. Same abort-on-read-failure contract as above.
    void readModifyWrite16(BQ25756RegOp::T op, BQ25756Reg16 reg, U16 mask);

    //! Write an 8-bit register. Emits i2cWriteError on failure.
    Drv::I2cStatus writeReg8(BQ25756Reg8 reg, U8 value);

    //! Write a 16-bit register (little-endian, LSB first). Emits i2cWriteError on failure.
    Drv::I2cStatus writeReg16(BQ25756Reg16 reg, U16 value);

    //! Read an 8-bit register into value. Emits i2cReadError on failure.
    Drv::I2cStatus readReg8(BQ25756Reg8 reg, U8& value);

    //! Read a 16-bit register (little-endian, LSB first) into value. Emits i2cReadError on failure.
    Drv::I2cStatus readReg16(BQ25756Reg16 reg, U16& value);
};

}  // namespace FeatherCdh

#endif
