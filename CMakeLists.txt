cmake_minimum_required(VERSION 3.16)
project(nintendo_handheld_ui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)
find_package(SDL2_ttf REQUIRED)

add_executable(handheld_ui
    src/main.cpp
    src/glass_ui.cpp
    src/glass_ui.h
)

target_include_directories(handheld_ui PRIVATE
    ${SDL2_INCLUDE_DIRS}
    ${SDL2_TTF_INCLUDE_DIRS}
)

target_link_libraries(handheld_ui PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
    SDL2_ttf::SDL2_ttf
)

if(WIN32)
    add_custom_command(TARGET handheld_ui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL2::SDL2>
            $<TARGET_FILE_DIR:handheld_ui>
    )
endif()
