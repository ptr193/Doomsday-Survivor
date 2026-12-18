cmake_minimum_required(VERSION 3.16)
project(DoomsdaySurvivorV2 VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(RAYLIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/raylib)
set(RAYLIB_FETCH FALSE)

if(WIN32 AND NOT EXISTS ${RAYLIB_DIR}/libraylib-win.a)
    set(RAYLIB_FETCH TRUE)
elseif(APPLE AND NOT EXISTS ${RAYLIB_DIR}/libraylib-macos.a)
    set(RAYLIB_FETCH TRUE)
elseif(NOT WIN32 AND NOT APPLE AND NOT EXISTS ${RAYLIB_DIR}/libraylib.a)
    set(RAYLIB_FETCH TRUE)
endif()

if(RAYLIB_FETCH)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)
endif()

add_executable(DoomsdaySurvivor src/main.cpp)
target_include_directories(DoomsdaySurvivor PRIVATE src third_party third_party/raylib)

if(RAYLIB_FETCH)
    target_link_libraries(DoomsdaySurvivor PRIVATE raylib)
elseif(WIN32)
    target_link_libraries(DoomsdaySurvivor PRIVATE ${RAYLIB_DIR}/libraylib-win.a opengl32 gdi32 winmm shell32 user32)
    if(MINGW)
        target_link_options(DoomsdaySurvivor PRIVATE -mwindows -static -static-libgcc -static-libstdc++)
    endif()
elseif(APPLE)
    target_link_libraries(DoomsdaySurvivor PRIVATE ${RAYLIB_DIR}/libraylib-macos.a
        "-framework OpenGL" "-framework Cocoa" "-framework IOKit" "-framework CoreVideo" "-framework CoreFoundation")
else()
    target_link_libraries(DoomsdaySurvivor PRIVATE ${RAYLIB_DIR}/libraylib.a
        m pthread dl GL X11 Xrandr Xinerama Xcursor Xi)
endif()

# 可执行文件输出到 pc/build/，运行时从 pc/ 或 pc/build/ 均可找到 assets
set_target_properties(DoomsdaySurvivor PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/build
    OUTPUT_NAME "DoomsdaySurvivor-v2"
)

# 行为层测试（不依赖图形库）
add_executable(ds_tests tests/test_main.cpp)
target_include_directories(ds_tests PRIVATE src third_party)
set_target_properties(ds_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/build)

enable_testing()
add_test(NAME behavior_tests COMMAND ds_tests WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

install(TARGETS DoomsdaySurvivor RUNTIME DESTINATION bin)
install(DIRECTORY assets DESTINATION .)
