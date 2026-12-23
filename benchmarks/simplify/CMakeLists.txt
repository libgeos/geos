################################################################################
# Part of CMake configuration for GEOS
#
# This is free software; you can redistribute and/or modify it under
# the terms of the GNU Lesser General Public Licence as published
# by the Free Software Foundation.
# See the COPYING file for more information.
################################################################################

if (benchmark_FOUND)
    add_executable(perf_topology_preserving_simplifier TopologyPreservingSimplifierPerfTest.cpp)
    target_include_directories(perf_topology_preserving_simplifier PUBLIC
            $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
            $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/include>
            $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/benchmarks>)
    target_link_libraries(perf_topology_preserving_simplifier PRIVATE
            benchmark::benchmark geos geos_cxx_flags)
endif()
