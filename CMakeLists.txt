cmake_minimum_required(VERSION 3.16)
project(concurrent_link_state_router LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(router_core
    src/RouterNode.cpp
    src/Topology.cpp
)
target_include_directories(router_core PUBLIC include)
target_compile_options(router_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(routerd src/main.cpp)
target_link_libraries(routerd PRIVATE router_core pthread)

add_executable(routerctl src/routerctl.cpp)
target_link_libraries(routerctl PRIVATE router_core pthread)

enable_testing()

add_executable(topology_test tests/topology_test.cpp)
target_link_libraries(topology_test PRIVATE router_core pthread)
add_test(NAME topology_test COMMAND topology_test)

add_executable(router_integration_test tests/router_integration_test.cpp)
target_link_libraries(router_integration_test PRIVATE router_core pthread)
add_test(NAME router_integration_test COMMAND router_integration_test)
