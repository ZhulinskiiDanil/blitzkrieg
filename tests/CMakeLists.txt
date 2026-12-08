cmake_minimum_required(VERSION 3.21)

# Tests of the plain logic of the mod: the run assignment rules and the streamer mode
# name mask. They build without Geode and without the game:
#   cmake -S tests -B tests/build
#   cmake --build tests/build
#   ctest --test-dir tests/build --output-on-failure
project(blitzkrieg-tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(MOD_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)

add_executable(run-assignment-tests
    run_assignment.cpp
    ${MOD_SRC}/store/GlobalStore/RunWindow.cpp
    ${MOD_SRC}/store/GlobalStore/RunAssignment.cpp
)

target_include_directories(run-assignment-tests PRIVATE ${MOD_SRC})

add_executable(mask-name-tests
    mask_name.cpp
    ${MOD_SRC}/utils/maskName.cpp
)

target_include_directories(mask-name-tests PRIVATE ${MOD_SRC})

enable_testing()
add_test(NAME run-assignment COMMAND run-assignment-tests)
add_test(NAME mask-name COMMAND mask-name-tests)
