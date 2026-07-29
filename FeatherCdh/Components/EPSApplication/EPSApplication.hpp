// ======================================================================
// \title  EPSApplication.hpp
// \author john_tensorflow
// \brief  hpp file for EPSApplication component implementation class
// ======================================================================

#ifndef FeatherCdh_EPSApplication_HPP
#define FeatherCdh_EPSApplication_HPP

#include "FeatherCdh/Components/EPSApplication/EPSApplicationComponentAc.hpp"

namespace FeatherCdh {

class EPSApplication final : public EPSApplicationComponentBase {
  public:
    // ----------------------------------------------------------------------
    // Component construction and destruction
    // ----------------------------------------------------------------------

    //! Construct EPSApplication object
    EPSApplication(const char* const compName  //!< The component name
    );

    //! Destroy EPSApplication object
    ~EPSApplication();

  private:
    BatteryState m_batteryState;
    PowerState m_powerState;

    // ----------------------------------------------------------------------
    // Handler implementations for typed input ports
    // ----------------------------------------------------------------------

    //! Handler implementation for batteryStateIn
    //!
    //! Battery state pushed by MpptIcManager each tick; cached for next schedIn processing
    void batteryStateIn_handler(FwIndexType portNum,  //!< The port number
                                FeatherCdh::BatteryState& batteryState) override;

    //! Handler implementation for pingIn
    //!
    //! Health ping input from Svc.Health
    void pingIn_handler(FwIndexType portNum,  //!< The port number
                        U32 key               //!< Value to return to pinger
                        ) override;

    //! Handler implementation for powerStateGet
    //!
    //! Sync get called by SatStateMachine on its own thread; returns cached PowerState
    FeatherCdh::PowerState powerStateGet_handler(FwIndexType portNum  //!< The port number
                                                 ) override;

    //! Handler implementation for schedIn
    //!
    //! 1 Hz rate group tick; assembles and caches PowerState
    void schedIn_handler(FwIndexType portNum,  //!< The port number
                         U32 context           //!< The call order
                         ) override;

  private:
    // ----------------------------------------------------------------------
    // Handler implementations for commands
    // ----------------------------------------------------------------------

    //! Handler implementation for command WRITE_REG8
    //!
    //! Write a verbatim byte to an 8-bit BQ25756E register. Forwarded unconditionally.
    void WRITE_REG8_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                               U32 cmdSeq,           //!< The command sequence number
                               FeatherCdh::BQ25756Reg8 regAddr,
                               U8 value) override;

    //! Handler implementation for command SET_BITS_REG8
    //!
    //! reg |= mask on an 8-bit BQ25756E register. Forwarded unconditionally.
    void SET_BITS_REG8_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                                  U32 cmdSeq,           //!< The command sequence number
                                  FeatherCdh::BQ25756Reg8 regAddr,
                                  U8 mask) override;

    //! Handler implementation for command CLEAR_BITS_REG8
    //!
    //! reg &= ~mask on an 8-bit BQ25756E register. Forwarded unconditionally.
    void CLEAR_BITS_REG8_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                                    U32 cmdSeq,           //!< The command sequence number
                                    FeatherCdh::BQ25756Reg8 regAddr,
                                    U8 mask) override;

    //! Handler implementation for command WRITE_REG16
    //!
    //! Write a verbatim halfword to a 16-bit BQ25756E register. Forwarded unconditionally.
    void WRITE_REG16_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                                U32 cmdSeq,           //!< The command sequence number
                                FeatherCdh::BQ25756Reg16 regAddr,
                                U16 value) override;

    //! Handler implementation for command SET_BITS_REG16
    //!
    //! reg |= mask on a 16-bit BQ25756E register. Forwarded unconditionally.
    void SET_BITS_REG16_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                                   U32 cmdSeq,           //!< The command sequence number
                                   FeatherCdh::BQ25756Reg16 regAddr,
                                   U16 mask) override;

    //! Handler implementation for command CLEAR_BITS_REG16
    //!
    //! reg &= ~mask on a 16-bit BQ25756E register. Forwarded unconditionally.
    void CLEAR_BITS_REG16_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                                     U32 cmdSeq,           //!< The command sequence number
                                     FeatherCdh::BQ25756Reg16 regAddr,
                                     U16 mask) override;
};

}  // namespace FeatherCdh

#endif
