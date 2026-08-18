# 基于 i.MX6ULL 的嵌入式 Linux 工业图像采集终端
# Product ID: imx6ull-industrial-camera
#

# ============================================================
# 交叉编译工具链
# ============================================================

TOOLCHAIN_DIR := /home/book/100ask_imx6ull-sdk/ToolChain/arm-buildroot-linux-gnueabihf_sdk-buildroot/bin
CROSS_COMPILE := $(TOOLCHAIN_DIR)/arm-buildroot-linux-gnueabihf-

CC      := $(CROSS_COMPILE)gcc
CXX     := $(CROSS_COMPILE)g++
AR      := $(CROSS_COMPILE)ar
RANLIB  := $(CROSS_COMPILE)ranlib
STRIP   := $(CROSS_COMPILE)strip

# ============================================================
# 工程目录
# ============================================================

LVGL_PATH      := ./lvgl
UI_DIR         := ./ui
UI_GENERATED_DIR := $(UI_DIR)/generated
UI_CUSTOM_DIR    := $(UI_DIR)/custom
UI_APP_DIR       := $(UI_DIR)/app

BUILD_DIR      := ./build
BUILD_OBJ_DIR  := $(BUILD_DIR)/obj
BUILD_BIN_DIR  := $(BUILD_DIR)/bin

BIN            := imx6ull-industrial-camera

# ============================================================
# C 编译警告参数
# ============================================================

C_WARNINGS := \
	-Wall \
	-Wshadow \
	-Wundef \
	-Wmissing-prototypes \
	-Wno-discarded-qualifiers \
	-Wextra \
	-Wno-unused-function \
	-Wno-error=strict-prototypes \
	-Wpointer-arith \
	-fno-strict-aliasing \
	-Wno-error=cpp \
	-Wuninitialized \
	-Wmaybe-uninitialized \
	-Wno-unused-parameter \
	-Wno-missing-field-initializers \
	-Wtype-limits \
	-Wsizeof-pointer-memaccess \
	-Wno-format-nonliteral \
	-Wno-cast-qual \
	-Wunreachable-code \
	-Wno-switch-default \
	-Wreturn-type \
	-Wmultichar \
	-Wformat-security \
	-Wno-ignored-qualifiers \
	-Wno-error=pedantic \
	-Wno-sign-compare \
	-Wno-error=missing-prototypes \
	-Wdouble-promotion \
	-Wclobbered \
	-Wdeprecated \
	-Wempty-body \
	-Wshift-negative-value \
	-Wstack-usage=2048 \
	-Wno-unused-value

# ============================================================
# C++ 编译警告参数
#
# 不要把 -std=gnu99、-Wmissing-prototypes 等 C 专用选项
# 直接传给 C++ 编译器。
# ============================================================

CXX_WARNINGS := \
	-Wall \
	-Wextra \
	-Wshadow \
	-Wundef \
	-Wno-unused-function \
	-Wno-unused-parameter \
	-Wno-missing-field-initializers \
	-Wno-sign-compare \
	-Wno-format-nonliteral

# ============================================================
# 头文件目录
#
# 自动添加 ui 下所有子目录，避免字体、图片目录找不到头文件。
# ============================================================

UI_INCLUDE_DIRS := $(shell find $(UI_DIR) -type d 2>/dev/null)

INCLUDES := \
	-I. \
	-I$(LVGL_PATH) \
	$(addprefix -I,$(UI_INCLUDE_DIRS)) \
	-DLV_CONF_INCLUDE_SIMPLE

# ============================================================
# 编译参数
# ============================================================

CFLAGS := \
	-O2 \
	-g0 \
	-std=gnu99 \
	-ffunction-sections \
	-fdata-sections \
	-pthread \
	$(C_WARNINGS) \
	$(INCLUDES)

CXXFLAGS := \
	-O2 \
	-g0 \
	-std=gnu++17 \
	-ffunction-sections \
	-fdata-sections \
	-pthread \
	$(CXX_WARNINGS) \
	$(INCLUDES)

# ============================================================
# 链接参数
# ============================================================

LDFLAGS := \
	-Wl,--gc-sections

LDLIBS := \
	-lm \
	-pthread \
	-ludev

# 如果开发板没有 libstdc++.so.6，可以使用：
#
# make STATIC_CXX_RUNTIME=1
#
# 这会把 C++ 运行库静态链接进程序，但程序体积会增大。
STATIC_CXX_RUNTIME ?= 0

ifeq ($(STATIC_CXX_RUNTIME),1)
LDFLAGS += -static-libstdc++ -static-libgcc
endif

# ============================================================
# 源文件
# ============================================================

# 程序入口
MAINSRC := ./main.c

# 导入 LVGL 源文件列表
#
# lvgl.mk 会设置：
#   CSRCS
#   CXXSRCS
#   ASRCS
include $(LVGL_PATH)/lvgl.mk

# 不编译 LVGL 官方 demos 和 examples
CSRCS := $(filter-out \
	$(LVGL_PATH)/demos/% \
	$(LVGL_PATH)/examples/%, \
	$(CSRCS))

# GUI Guider generated UI code.
#
# Keep generated/custom and app code separated:
#   ui/generated: GUI Guider generated screens, fonts and images
#   ui/custom:    GUI Guider custom extension file
#   ui/app:       camera application logic written by us
UI_SRCS := $(shell find $(UI_GENERATED_DIR) $(UI_CUSTOM_DIR) \
	-type f \
	-name '*.c' \
	! -name 'main.c' \
	2>/dev/null)

APP_SRCS := $(shell find $(UI_APP_DIR) -maxdepth 1 \
	-type f \
	-name '*.c' \
	! -name 'main.c' \
	2>/dev/null)

# Only compile the video2lcd modules that are actually used by ui/app.
# Do not compile video2lcd/display, video2lcd/render, or video2lcd/main.c:
# LVGL owns the framebuffer in this project.
VIDEO2LCD_SRCS := \
	$(UI_APP_DIR)/video2lcd/convert/color.c

CSRCS += $(UI_SRCS) $(APP_SRCS) $(VIDEO2LCD_SRCS)

# ============================================================
# 对象文件
# ============================================================

OBJEXT := .o

AOBJS   := $(ASRCS:.S=$(OBJEXT))
COBJS   := $(CSRCS:.c=$(OBJEXT))
CXXOBJS := $(CXXSRCS:.cpp=$(OBJEXT))
MAINOBJ := $(MAINSRC:.c=$(OBJEXT))

OBJS := \
	$(AOBJS) \
	$(COBJS) \
	$(CXXOBJS) \
	$(MAINOBJ)

# 将源文件路径映射到 build/obj
#
# 例如：
#   ./ui/generated/gui_guider.c
# 转换为：
#   ./build/obj/ui/generated/gui_guider.o
TARGET := $(addprefix $(BUILD_OBJ_DIR)/, \
	$(patsubst ./%,%,$(OBJS)))

# ============================================================
# 安装目录
# ============================================================

prefix  ?= /usr
bindir  ?= $(prefix)/bin

# ============================================================
# 构建规则
# ============================================================

.PHONY: all default clean install uninstall strip info check-toolchain

all: default

# 所有目标文件必须等待工具链检查成功后再开始编译。
# 使用 order-only prerequisite，避免 `make -j` 时检查与编译并行。
$(TARGET): | check-toolchain

# 编译 C 文件
$(BUILD_OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "CC  $<"

# 编译 C++ 文件，包括 ThorVG
$(BUILD_OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@
	@echo "CXX $<"

# 编译汇编文件
$(BUILD_OBJ_DIR)/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "AS  $<"

# 最终链接
#
# 必须使用 g++ 链接，以自动链接 C++ 标准库。
default: $(TARGET)
	@mkdir -p $(BUILD_BIN_DIR)
	$(CXX) \
		-o $(BUILD_BIN_DIR)/$(BIN) \
		$(TARGET) \
		$(LDFLAGS) \
		$(LDLIBS)
	@echo
	@echo "========================================"
	@echo "Build completed"
	@echo "Output: $(BUILD_BIN_DIR)/$(BIN)"
	@echo "========================================"

# 检查编译器是否存在
check-toolchain:
	@command -v "$(CC)" >/dev/null 2>&1 || { \
		echo "Error: C compiler not found: $(CC)"; \
		echo "PATH=$$PATH"; \
		exit 1; \
	}
	@command -v "$(CXX)" >/dev/null 2>&1 || { \
		echo "Error: C++ compiler not found: $(CXX)"; \
		echo "PATH=$$PATH"; \
		exit 1; \
	}

# 查看构建配置
info:
	@echo "CC:                  $(CC)"
	@echo "CXX:                 $(CXX)"
	@echo "LVGL path:           $(LVGL_PATH)"
	@echo "UI path:             $(UI_DIR)"
	@echo "C source count:      $(words $(CSRCS))"
	@echo "C++ source count:    $(words $(CXXSRCS))"
	@echo "UI source count:     $(words $(UI_SRCS))"
	@echo "App source count:    $(words $(APP_SRCS))"
	@echo "Static C++ runtime:  $(STATIC_CXX_RUNTIME)"
	@echo
	@echo "ThorVG/C++ source examples:"
	@printf '%s\n' $(CXXSRCS) | head -n 10
	@echo
	@echo "GUI Guider sources:"
	@printf '%s\n' $(UI_SRCS)
	@echo
	@echo "App sources:"
	@printf '%s\n' $(APP_SRCS) $(VIDEO2LCD_SRCS)

# 去除符号
strip: default
	$(STRIP) $(BUILD_BIN_DIR)/$(BIN)
	@echo "Stripped: $(BUILD_BIN_DIR)/$(BIN)"

# 清理
clean:
	rm -rf $(BUILD_DIR)

# 安装
install: default
	install -d $(DESTDIR)$(bindir)
	install $(BUILD_BIN_DIR)/$(BIN) $(DESTDIR)$(bindir)

# 卸载
uninstall:
	$(RM) $(DESTDIR)$(bindir)/$(BIN)
