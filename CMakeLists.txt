cmake_minimum_required(VERSION 3.20)

project(URBAN_Urban_Development_Scenario_Simulation_System
    VERSION 1.1.0
    DESCRIPTION "A transparent C++17 urban land-use scenario simulation tool"
    LANGUAGES CXX
)

include(CTest)
include(GNUInstallDirs)

add_library(urban_core
    src/csv.cpp
    src/report.cpp
    src/urban_simulator.cpp
)
add_library(urban::core ALIAS urban_core)

target_include_directories(urban_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_features(urban_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(urban_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(urban_core PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
endif()

add_executable(urban-sim main.cpp)
target_link_libraries(urban-sim PRIVATE urban::core)
target_compile_features(urban-sim PRIVATE cxx_std_17)
target_compile_definitions(urban-sim PRIVATE URBAN_VERSION="${PROJECT_VERSION}")

if(MSVC)
    target_compile_options(urban-sim PRIVATE /W4 /permissive-)
else()
    target_compile_options(urban-sim PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(urban-tests tests/test_main.cpp)
    target_link_libraries(urban-tests PRIVATE urban::core)
    target_compile_features(urban-tests PRIVATE cxx_std_17)

    if(MSVC)
        target_compile_options(urban-tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(urban-tests PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
    endif()

    add_test(NAME urban-unit-tests COMMAND urban-tests)
endif()

install(TARGETS urban-sim
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Keep the default parcel and factor CSV files beside the installed prefix so
# the documented default relative paths work when launched from that prefix.
install(DIRECTORY data/ DESTINATION data)
