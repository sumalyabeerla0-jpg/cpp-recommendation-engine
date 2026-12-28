cmake_minimum_required(VERSION 3.20)
project(RecommendationEngine VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MYSQL_CONCPP_DIR "" CACHE PATH "Root directory of MySQL Connector/C++")

if(NOT MYSQL_CONCPP_DIR AND DEFINED ENV{MYSQL_CONCPP_DIR})
    set(MYSQL_CONCPP_DIR "$ENV{MYSQL_CONCPP_DIR}")
endif()

find_path(MYSQLX_INCLUDE_DIR
    NAMES mysqlx/xdevapi.h
    HINTS "${MYSQL_CONCPP_DIR}/include"
)

find_library(MYSQLX_LIBRARY
    NAMES mysqlcppconnx
    HINTS
        "${MYSQL_CONCPP_DIR}/lib64"
        "${MYSQL_CONCPP_DIR}/lib"
        "${MYSQL_CONCPP_DIR}/lib64/vs14"
        "${MYSQL_CONCPP_DIR}/lib/vs14"
)

if(NOT MYSQLX_INCLUDE_DIR OR NOT MYSQLX_LIBRARY)
    message(FATAL_ERROR
        "MySQL Connector/C++ X DevAPI not found. Set -DMYSQL_CONCPP_DIR=<connector root>. "
        "Expected include/mysqlx/xdevapi.h and mysqlcppconnx library.")
endif()

add_executable(recommendation_engine
    src/main.cpp
    src/database.cpp
    src/recommender.cpp
)

target_include_directories(recommendation_engine PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${MYSQLX_INCLUDE_DIR}"
)
target_link_libraries(recommendation_engine PRIVATE "${MYSQLX_LIBRARY}")

if(WIN32)
    target_compile_definitions(recommendation_engine PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

if(MSVC)
    target_compile_options(recommendation_engine PRIVATE /W4 /permissive-)
else()
    target_compile_options(recommendation_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy Connector/C++ runtime DLLs next to the executable when available.
if(WIN32)
    file(GLOB MYSQLX_DLLS
        "${MYSQL_CONCPP_DIR}/bin/*.dll"
        "${MYSQL_CONCPP_DIR}/lib64/*.dll"
        "${MYSQL_CONCPP_DIR}/lib/*.dll"
    )
    if(MYSQLX_DLLS)
        add_custom_command(TARGET recommendation_engine POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${MYSQLX_DLLS} $<TARGET_FILE_DIR:recommendation_engine>
        )
    endif()
endif()
