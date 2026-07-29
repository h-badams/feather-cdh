# Include project-wide components here
#
# EPS test branch: only the two components on the EPS signal chain are built.
# The remainder are still present in the working tree but excluded from the build:
#
#   SatStateMachine  — cut together with CommsApplication: SatStateMachine's
#   CommsApplication   commsModeOut output port has no other sink, so neither can
#                      be built without the other.
#   HC12Manager      — no radio on this branch; ComCcsds.Subtopology's stock
#                      Svc.ComStub serves as the Com Adapter instead.
#   INA3221Manager   — PDS-dependent, pending PDS bring-up.
#   WatchdogPinger   — PDS-dependent, pending PDS bring-up.
#
# The full five-state MpptIcManager is NOT in this tree — it was deleted on this
# branch (it was an all-TODO skeleton, and its BQ25756Reg references no longer
# compile against the width-split BQ25756Reg8/BQ25756Reg16 enums).
# SimplifiedMpptIcManager is the one exercised against real BQ25756E hardware.
# The design spec survives at docs/EPS/MpptIcManager.md; the implementation
# survives on the freertos-m4-wip branch.
#
# Re-enable by uncommenting. Note that SatStateMachine and HC12Manager contain
# fprime v4.1.1 API usages on the freertos-m4-wip branch; the copies here are the
# v4.2.x-compatible versions.
add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/EPSApplication")
add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/SimplifiedMpptIcManager")

# add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/SatStateMachine")
# add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/CommsApplication")
# add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/HC12Manager")
# add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/INA3221Manager")
# add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/WatchdogPinger")
