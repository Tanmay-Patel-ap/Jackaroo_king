cmake_minimum_required(VERSION 3.16)
project(jackaroo_king VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Sources
set(SOURCES
    src/card.cpp
    src/deck.cpp
    src/board.cpp
    src/player.cpp
    src/rule_engine.cpp
    src/turn_manager.cpp
    src/game.cpp
)

set(HEADERS
    include/types.h
    include/position.h
    include/card.h
    include/deck.h
    include/marble.h
    include/board.h
    include/player.h
    include/rule_engine.h
    include/turn_manager.h
    include/game.h
)

# Library target
add_library(jackaroo_core ${SOURCES} ${HEADERS})
target_include_directories(jackaroo_core PUBLIC include)

# Server executable
add_executable(jackaroo_server
    src/main.cpp
    src/room_manager.cpp
    include/room_manager.h
)
target_link_libraries(jackaroo_server PRIVATE jackaroo_core)
target_include_directories(jackaroo_server PRIVATE
    include
    third_party
)

if(WIN32)
    target_link_libraries(jackaroo_server PRIVATE ws2_32 mswsock)
endif()

if(MSVC)
    target_compile_options(jackaroo_server PRIVATE /W3 /wd4996)
endif()

# ASIO needs _WIN32_WINNT set
target_compile_definitions(jackaroo_server PRIVATE _WIN32_WINNT=0x0601)

# Tests
find_package(GTest REQUIRED)

add_executable(jackaroo_tests tests/test_all.cpp)
target_link_libraries(jackaroo_tests PRIVATE jackaroo_core GTest::GTest GTest::Main)
target_include_directories(jackaroo_tests PRIVATE include)
