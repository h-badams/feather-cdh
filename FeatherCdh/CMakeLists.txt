# This CMake file is intended to register project-wide objects.
# This allows for reuse between deployments, or other projects.

add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/Types")
add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/Components")

# EPS test branch: a single Linux-only deployment. The Desktop, Partial, and
# Esp32 deployments were removed here; the FeatherM4 deployment lives on the
# freertos-m4-wip branch.
add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/FeatherCdhEpsTestDeployment/")
