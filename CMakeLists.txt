cmake_minimum_required(VERSION 3.7)
project(Filters)

include(filters.cmake)

add_definitions(-fpic)

SET(SER_SRC
        ${CMAKE_CURRENT_SOURCE_DIR}/dec_ser.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ser.c
        ${CMAKE_CURRENT_SOURCE_DIR}/sensor.c
)

SET(SER_INC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}
)

add_filter(ser
        "${SER_SRC}"
        ""
        []
        ""
        "${SER_INC}"
        ""
        "1")
