cmake_minimum_required(VERSION 3.14)
project(SignalSlot CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find threads (for AsyncDispatcher)
find_package(Threads REQUIRED)

# ── Interface library (header-only) ──────────────────────────────────────────
add_library(signalslot INTERFACE)
target_include_directories(signalslot INTERFACE 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(signalslot INTERFACE Threads::Threads)

# Install targets
include(GNUInstallDirs)
install(TARGETS signalslot
    EXPORT SignalSlotTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT SignalSlotTargets FILE SignalSlotTargets.cmake
    NAMESPACE signalslot::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/SignalSlot
)
export(TARGETS signalslot NAMESPACE signalslot:: FILE SignalSlotTargets.cmake)

# ── Examples ─────────────────────────────────────────────────────────────────
option(BUILD_EXAMPLES "Build example programs" ON)
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()