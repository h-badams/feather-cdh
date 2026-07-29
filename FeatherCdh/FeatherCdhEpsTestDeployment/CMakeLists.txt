#####
# 'FeatherCdhEpsTestDeployment' Deployment:
#
# EPS-only hardware test deployment. Targets Linux exclusively:
#   * native  — WSL host, for software development and GDS testing
#   * arm-hf-linux — BeagleBone Black (ARMv7 Cortex-A8, hard float)
#
# Contains only the EPS signal chain (SimplifiedMpptIcManager + EPSApplication)
# plus CDH/comms boilerplate. There is no radio: the ComCcsds subtopology's
# stock Svc.ComStub is used as the Com Adapter over a TCP link to the GDS.
#
# See README.md in this directory for build instructions.
#####

# Linux only. This deployment uses Svc.LinuxTimer, Svc.PosixTime, and
# Drv.LinuxI2cDriver, none of which exist on the Arduino/baremetal platforms.
restrict_platforms(Linux)

###
# Topology and Components
###
add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/Top/")

register_fprime_deployment(
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/Main.cpp"
    DEPENDS
        ${FPRIME_CURRENT_MODULE}_Top
)
