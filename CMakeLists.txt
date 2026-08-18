cmake_minimum_required(VERSION 3.10)

project(imx6ull_industrial_camera LANGUAGES C CXX)

set(APP_TARGET imx6ull-industrial-camera)

# LVGL 9.3 支持 C99
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 与 Makefile 一致，输出到 build/bin
set(
    CMAKE_RUNTIME_OUTPUT_DIRECTORY
    "${PROJECT_SOURCE_DIR}/build/bin"
)

# 不编译 LVGL 官方 Demo 和 Example
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

# 加入 LVGL 源码
add_subdirectory(lvgl)

# 让 LVGL 找到工程根目录中的 lv_conf.h
target_include_directories(
    lvgl
    PUBLIC
    "${PROJECT_SOURCE_DIR}"
)

# ============================================================
# 查找 GUI Guider 生成的所有 C 源文件
#
# 你的 UI 位于工程根目录的 ui 文件夹中。
# GLOB_RECURSE 会递归查找字体、图片和页面源码。
# ============================================================
file(
    GLOB_RECURSE GUI_GUIDER_SOURCES
    CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/ui/generated/*.c"
    "${PROJECT_SOURCE_DIR}/ui/custom/*.c"
)

file(
    GLOB APP_SOURCES
    CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/ui/app/*.c"
)

set(
    VIDEO2LCD_SOURCES
    "${PROJECT_SOURCE_DIR}/ui/app/video2lcd/convert/color.c"
)

# 防止 GUI Guider 导出目录中存在另一个 main.c
list(
    FILTER GUI_GUIDER_SOURCES
    EXCLUDE REGEX ".*/main\\.c$"
)

# 打印找到的 GUI Guider 源文件，便于检查
message(STATUS "GUI Guider source files:")
foreach(GUI_SOURCE ${GUI_GUIDER_SOURCES})
    message(STATUS "  ${GUI_SOURCE}")
endforeach()

# 创建可执行程序
add_executable(
    ${APP_TARGET}
    main.c
    ${GUI_GUIDER_SOURCES}
    ${APP_SOURCES}
    ${VIDEO2LCD_SOURCES}
)

# ============================================================
# GUI Guider 头文件路径
# ============================================================
target_include_directories(
    ${APP_TARGET}
    PRIVATE

    "${PROJECT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}/ui"
    "${PROJECT_SOURCE_DIR}/ui/generated"
    "${PROJECT_SOURCE_DIR}/ui/custom"
    "${PROJECT_SOURCE_DIR}/ui/app"

    "${PROJECT_SOURCE_DIR}/ui/generated/guider_fonts"
    "${PROJECT_SOURCE_DIR}/ui/generated/guider_customer_fonts"
    "${PROJECT_SOURCE_DIR}/ui/generated/images"
)

# 告诉 LVGL 使用工程根目录中的 lv_conf.h
target_compile_definitions(
    ${APP_TARGET}
    PRIVATE
    LV_CONF_INCLUDE_SIMPLE
)

# 编译参数
target_compile_options(
    ${APP_TARGET}
    PRIVATE
    -O2
    -Wall
    -Wextra
)

# framebuffer 和 evdev 驱动都在 LVGL 内部
# 不需要 SDL2、SDL2_image 或 libdrm
target_link_libraries(
    ${APP_TARGET}
    PRIVATE
    lvgl
    m
    pthread
    udev
)

# 可选：生成 make run 目标
add_custom_target(
    run
    COMMAND "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${APP_TARGET}"
    DEPENDS ${APP_TARGET}
)
