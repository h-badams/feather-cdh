####
# F Prime CMakeLists.txt:
#
# SOURCES: list of source files (to be compiled)
# AUTOCODER_INPUTS: list of files to be passed to the autocoders
# DEPENDS: list of libraries that this module depends on
#
# More information in the F´ CMake API documentation:
# https://fprime.jpl.nasa.gov/latest/docs/reference/api/cmake/API/
####
#
# Note: unlike the flight deployments, this topology does NOT override
# CdhCore.tlmSend. It uses the stock Svc.TlmChan supplied by
# CdhCore.Subtopology, so there is no CdhCoreTlmConfig.fpp override and no
# TlmPacketizer packet list to keep in sync with the channel set.

register_fprime_module(
    AUTOCODER_INPUTS
        "${CMAKE_CURRENT_LIST_DIR}/instances.fpp"
        "${CMAKE_CURRENT_LIST_DIR}/topology.fpp"
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/FeatherCdhEpsTestDeploymentTopology.cpp"
    DEPENDS
        Fw_Logger
)
