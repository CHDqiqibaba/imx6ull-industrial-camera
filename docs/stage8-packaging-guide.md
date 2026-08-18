# camera_10 第八阶段：文档与项目包装最终改造说明

## 1. 本阶段目标

第八阶段只处理总改造清单中的第 1、2 条：重写 README，并把项目从 LVGL/Linux 示例定位统一为“基于 i.MX6ULL 的嵌入式 Linux 工业图像采集终端”。

本阶段以 `camera_10` 的真实代码为唯一依据，继承第一至第六阶段已经完成的功能，明确放弃第七阶段，不再进行 UI 事件架构重组。包装工作不能把“计划使用”写成“已经实现”，因此同时核对了源码、Makefile、配置和部署脚本。

统一名称如下：

| 类型 | 最终名称 |
|---|---|
| 中文项目名 | 基于 i.MX6ULL 的嵌入式 Linux 工业图像采集终端 |
| 英文项目标识 | `imx6ull-industrial-camera` |
| 可执行文件 | `build/bin/imx6ull-industrial-camera` |
| 安装目录 | `/opt/imx6ull-industrial-camera` |
| 配置目录 | `/etc/imx6ull-industrial-camera` |
| SysV 服务 | `/etc/init.d/S99imx6ull-industrial-camera` |
| 日志 | `/var/log/imx6ull-industrial-camera.log` |
| PID 文件 | `/var/run/imx6ull-industrial-camera.pid` |
| NFS 工程目录 | `/mnt/imx6ull-industrial-camera` |
| 照片目录 | `/data/photos` |

## 2. 前六阶段成果如何进入最终项目

### 2.1 第一阶段：采集链路

保留并核实了以下实现：

- 扫描 `/dev/video*` 并用 `VIDIOC_QUERYCAP` 过滤节点；
- 枚举格式、分辨率和帧率；
- 协商最接近配置值的采集参数；
- V4L2 MMAP 多缓冲、`poll`、DQBUF/QBUF；
- 对 buffer index、`bytesused` 和异常后的重新入队进行检查；
- 状态页显示设备、格式和错误。

这些能力使项目不再依赖固定 `/dev/video1`、800×600 或 15 FPS。

### 2.2 第二阶段：配置化

保留 `app_config`，继续支持配置文件和环境变量覆盖。第八阶段只把板端默认配置从：

```text
/etc/camera.conf
```

改为：

```text
/etc/imx6ull-industrial-camera/camera.conf
```

这样可以避免多个板端应用共用 `/etc` 根目录下的模糊文件名。

### 2.3 第三阶段：线程解耦和双缓冲

保留采集线程与 LVGL UI 线程的职责边界。格式转换仍在采集线程内完成，没有虚构独立 conversion thread。双缓冲发布最新完整帧，UI timer 只复制并显示可用快照。

### 2.4 第四阶段：格式与响应优化

保留真实能力：YUYV、MJPEG、RGB565 输入，XRGB8888/RGB565 输出，MJPEG 使用 LVGL 内置 TJPGD 解码；拍照保存线程降低文件 IO 对 UI 的影响；fit/fill/stretch 提供显示策略。

本阶段没有把 libyuv、NEON 或 PXP 写成已实现优化，因为源码中没有这些调用。

### 2.5 第五阶段：可靠拍照和相册

保留 BMP 异步保存、缩略图、动态照片索引、分页相册、数量和空间限制。文件提交链路为：

```text
写 .tmp → fflush → fsync(文件) → rename → fsync(父目录)
```

当前只能声明 BMP 保存。MJPEG 是摄像头输入，不等于 JPEG 拍照保存。

### 2.6 第六阶段：异常恢复和部署

保留五态摄像头状态机、libudev 热插拔、周期扫描、连续错误阈值、陈旧帧检测和指数退避重连。板端实际为 Buildroot/BusyBox SysV init，因此最终项目继续使用 SysV，不增加无法运行的 systemd 服务。

恢复边界保持三层：摄像头状态机恢复设备、Supervisor 恢复应用进程、可选 BusyBox watchdog 恢复整板。

## 3. 为什么第八阶段仍需要修改代码和工程文件

第八阶段不是重新实现业务，但如果只改 README，会出现文档与产物不一致：README 叫工业终端，实际编译结果仍叫 `main`；服务仍安装到 `/opt/imx_camera`；配置代码仍查找 `/etc/camera.conf`；LVGL 自带 FPS 浮层仍显示。

所以本阶段修改的是“工程入口和运行契约”：构建名、配置路径、部署文件名、脚本内部路径、项目清单和显示开关。V4L2、相册、状态机等核心业务逻辑不做重构。

## 4. 逐文件修改说明

### 4.1 `Makefile`

修改前：

```make
TOOLCHAIN_DIR := /home/book/.../bin
CROSS_COMPILE := $(TOOLCHAIN_DIR)/arm-buildroot-linux-gnueabihf-
BIN := main
```

修改后：

```make
TOOLCHAIN_DIR := /home/book/.../bin
CROSS_COMPILE := $(TOOLCHAIN_DIR)/arm-buildroot-linux-gnueabihf-
BIN := imx6ull-industrial-camera
```

原因：最初为了可移植性把 `:=` 改成了 `?=`，但第一次 Ubuntu 实编译发现，用户环境中已经定义了 `CROSS_COMPILE=arm-buildroot-linux-gnueabihf-`。`?=` 不会覆盖任何已定义变量，即使变量来自环境，结果导致工程丢失 `/home/book/.../bin/` 绝对路径。最终恢复与已经验证可用的 camera_9 相同的 `:=`，保证直接执行 `make` 时使用固定 SDK。GNU Make 的命令行变量优先级仍高于普通 Makefile 赋值，所以其他 SDK 依然可以这样覆盖：

```sh
make CROSS_COMPILE=/other/sdk/bin/arm-buildroot-linux-gnueabihf- -j4
```

可执行文件使用产品标识，便于 `ps`、日志、部署和简历演示识别。

第一次 Ubuntu 实际编译暴露出工具链检查的兼容性问题：当 `CROSS_COMPILE` 由环境变量设置为 `arm-buildroot-linux-gnueabihf-`、编译器依靠 PATH 查找时，旧代码 `test -x "$(CC)"` 只会检查当前目录下是否有同名文件，即使编译器可以被 shell 正常执行也会误报不存在。现改为：

```make
command -v "$(CC)" >/dev/null 2>&1
command -v "$(CXX)" >/dev/null 2>&1
```

此外，原 `default: check-toolchain $(TARGET)` 在 `make -j4` 下会让工具链检查和目标文件编译同时运行，造成“一边报检查失败、一边仍输出编译命令”。现在给全部 `$(TARGET)` 增加对 `check-toolchain` 的 order-only prerequisite，并让 `default` 只依赖 `$(TARGET)`，确保检查成功后才开始并行编译。

正式输出从 `build/bin/main` 改为 `build/bin/imx6ull-industrial-camera`。旧名不保留兼容副本。

### 4.2 `CMakeLists.txt`

项目名从 `imx6ull_gui` 改为 `imx6ull_industrial_camera`，target 改为 `imx6ull-industrial-camera`，run 目标同步新文件名，并补充 `udev` 链接。

同时让 CMake 的源码集合与 Makefile 的业务边界一致：递归包含 generated/custom，只包含 `ui/app` 根目录业务文件，并额外加入实际使用的 `video2lcd/convert/color.c`，避免把已经被 Makefile 排除的旧 display/render/video 模块误编译。

正式编译仍以 Makefile 为准。CMake 的目的主要是避免工程元数据继续使用旧名。

### 4.3 `manifest.json`

修改前包含 LVGL 官方示例名称、LVGL maintainer、SDL/DRM 选项和“Show performance monitor”。修改后：

- 名称改为 `i.MX6ULL Industrial Image Acquisition Terminal`；
- maintainer 改为 `Independent Developer`；
- 描述改为真实 V4L2/LVGL/相册/恢复/SysV 功能；
- 运行环境聚焦 Linux、Make 和 ARM Buildroot 工具链；
- 显示驱动只保留真实使用的 framebuffer；
- 删除可重新开启 LVGL 屏幕性能浮层的清单选项。

### 4.4 `lv_conf.h` 与 `lv_conf.defaults`

修改：

```c
#define LV_USE_PERF_MONITOR 1
```

变为：

```c
#define LV_USE_PERF_MONITOR 0
```

`lv_conf.defaults` 同步加入关闭值。这里只关闭 LVGL 框架自动绘制在屏幕右下角的 FPS/CPU 浮层，没有删除项目状态页，也没有删除 `camera_pipeline` 的采集 FPS、显示 FPS、丢帧、转换耗时和周期日志。

### 4.5 `app_config.h`

板端默认配置路径从 `/etc/camera.conf` 改为 `/etc/imx6ull-industrial-camera/camera.conf`。环境变量 `CAMERA_CONFIG` 和当前目录 `./camera.conf` 仍可覆盖，原有配置优先级不变。

### 4.6 `camera.conf` 与 `deploy/camera.local.conf`

只修改项目说明和正式配置路径，保留开发配置与本地板端配置的职责差异：

- 根目录 `camera.conf`：NFS/开发使用；
- `deploy/camera.local.conf`：复制到板端正式配置目录，照片放 `/data/photos`。

### 4.7 `main.c`

安全退出日志前缀从 `[main]` 改为 `[imx6ull-industrial-camera]`，使 Supervisor 日志更容易定位。入口函数仍必须叫标准 C `main()`，不能也不需要修改函数名。

### 4.8 `deploy/S99imx6ull-industrial-camera`

旧文件：`S99imx_camera`。

新文件：`S99imx6ull-industrial-camera`。

内部 NAME、PID、Supervisor 和 Launcher 路径全部统一。仍保留已经过板端验证的 BusyBox `start-stop-daemon -S -b -m -p` 方式，以及 start/stop/restart/status 接口。针对板端实测中 `restart` 后旧应用残留并占用 `/dev/video1` 的问题，停止流程增加 `/proc/<pid>/exe` 精确匹配：先停止 Supervisor，再只清理 `/opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera` 的残留实例，避免宽泛进程名匹配造成误杀。

### 4.9 本地与 NFS Launcher

旧文件名：

```text
imx_camera_launch_local.sh
imx_camera_launch_nfs.sh
```

新文件名：

```text
imx6ull-industrial-camera-launch-local.sh
imx6ull-industrial-camera-launch-nfs.sh
```

本地 Launcher 执行：

```text
/opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera
```

NFS Launcher 默认执行：

```text
/mnt/imx6ull-industrial-camera/build/bin/imx6ull-industrial-camera
```

新增 `IMX6ULL_CAMERA_APP_DIR`、`IMX6ULL_CAMERA_NFS_DIR` 和 `IMX6ULL_CAMERA_CONFIG` 环境变量覆盖，方便临时调试而不修改脚本。

### 4.10 Supervisor

旧文件：`imx_camera_supervisor.sh`。

新文件：`imx6ull-industrial-camera-supervisor.sh`。

日志改为 `/var/log/imx6ull-industrial-camera.log`。保留第六阶段实机修复：由 Supervisor 自己执行 `exec >>"$LOGFILE" 2>&1`，不能把日志重定向只写在 `start-stop-daemon -b` 外层，否则 BusyBox 后台化可能再次把 fd 1/2 指向 `/dev/null`。

板端实测 `/proc/<pid>/fd/1` 和 `fd/2` 显示 `/tmp/imx6ull-industrial-camera.log`，而 `/var/log/imx6ull-industrial-camera.log` 仍持续增长。这是 Buildroot 将 `/var/log` 链接到 `/tmp` 后的规范路径显示，不是重定向失败。验收时应比较 `readlink -f` 的结果或 inode，不能只比较未解析的路径字符串；该目录位于 RAM 时，重启后历史日志不会持久保留。

### 4.11 压力监控脚本

旧文件：`imx_camera_stress_monitor.sh`。

新文件：`imx6ull-industrial-camera-stress-monitor.sh`。

CSV、PID、日志和进程查找全部适配新名称。脚本遍历 `/proc/[0-9]*/status`，根据 `PPid` 查找 Supervisor 的直接子进程，不依赖精简 BusyBox 可能缺少的 `pgrep`；同时避免 Linux 进程 `comm` 字段只有 15 个字符时无法匹配较长产品名，`pidof` 新名称作为兜底。脚本仍采集 uptime、CPU、RSS、FD、照片数量、loadavg、采集/显示 FPS、掉线和重连计数。

### 4.12 Watchdog 模板

硬件 watchdog 脚本仍叫 `watchdog.init.template`，因为模板默认不能随工程复制而自动启用。文档建议通过实机验证后安装为：

```text
/etc/init.d/S98imx6ull-industrial-camera-watchdog
```

保留已经实测修复的 `watchdog -F`：只让 `start-stop-daemon` 后台化一次，使 PID 文件指向真正喂狗进程。

### 4.13 `README.md`

旧 README 是待改造问题清单，无法说明当前代码已经完成什么。新 README 包含：项目背景、硬件平台、真实功能、软件架构、V4L2/LVGL 流程、多线程双缓冲、配置、Ubuntu 交叉编译、NFS 调试、板端 SysV 安装、Watchdog、性能测试、常见问题、边界和后续计划。

性能章节没有填写虚构数字，而是提供监控命令和“待实机测试”表格。

### 4.14 `简历3.md`

项目时间更新为 `2026.06 - 2026.08`。删除未实现或与目标系统不符的 `epoll`、libyuv、NEON、PXP、DRM、JPEG 保存和 systemd，替换为真实实现的 TJPGD、BMP、framebuffer、libudev、原子文件提交、BusyBox/SysV、Supervisor 和系统级硬件 Watchdog。

## 5. 已实现、未实现和容易混淆的技术

| 技术项 | 结论 | 源码/工程依据 |
|---|---|---|
| V4L2/UVC | 已实现 | `camera_hal.c` 的 ioctl、格式枚举和 MMAP |
| `poll` | 已实现 | 摄像头采集和 libudev monitor |
| `epoll` | 未实现 | 无 `epoll_create/epoll_ctl/epoll_wait` |
| YUYV/MJPEG/RGB565 输入 | 已实现 | HAL 格式顺序和转换分支 |
| BMP 保存 | 已实现 | `photo_store_save_*_bmp` |
| JPEG 保存 | 未实现 | MJPEG 只用于输入解码，照片扩展名为 BMP |
| 双缓冲 | 已实现 | `camera_pipeline` 的发布/读取缓冲 |
| pthread | 已实现 | 采集、保存、热插拔线程 |
| framebuffer | 已实现 | `lv_linux_fbdev_create` |
| DRM | 未实现 | 没有实际 DRM 初始化和链接 |
| libudev | 已实现 | `camera_hotplug.c`、Makefile `-ludev` |
| libyuv/NEON/PXP | 未实现 | 无库调用、intrinsics 或 PXP 设备调用 |
| SysV init | 已实现并实测 | `S99...` + BusyBox start-stop-daemon |
| systemd | 不适用 | 板端为 Buildroot/BusyBox SysV |
| Supervisor | 已实现并实测 | 应用退出后延时拉起和日志继承 |
| Hardware Watchdog | 部署层已实现 | BusyBox watchdog + `/dev/watchdog0` 模板 |

## 6. Windows、Ubuntu、板端三阶段工作流

### 6.1 Windows 修改

Windows 保存源码后，应完整同步工程到 Ubuntu，避免只复制 C 文件而遗漏 Makefile、deploy、配置和文档。Shell 脚本必须保持 LF 换行；若出现 `/bin/sh^M`，在 Ubuntu 执行 `dos2unix deploy/*.sh deploy/S99*`。

### 6.2 Ubuntu 编译

```sh
cd /home/book/nfs_rootfs/imx6ull-industrial-camera
make clean
make -j4
file build/bin/imx6ull-industrial-camera
```

工具链路径不同：

```sh
make -j4 CROSS_COMPILE=/your/sdk/bin/arm-buildroot-linux-gnueabihf-
```

### 6.3 NFS 验证

```sh
cd /mnt/imx6ull-industrial-camera
chmod +x deploy/*.sh deploy/S99*
./deploy/imx6ull-industrial-camera-launch-nfs.sh
```

先验证预览、触摸、拍照、相册、摄像头拔插和重新插入，再进行本地安装。

### 6.4 板端正式安装

安装命令以 README 第 9 节为准。安装完成后执行：

```sh
/etc/init.d/S99imx6ull-industrial-camera start
/etc/init.d/S99imx6ull-industrial-camera status
tail -f /var/log/imx6ull-industrial-camera.log
```

重新上电后检查服务、日志、摄像头状态和相册。不要继续调用旧的 `S99imx_camera` 或 `/opt/imx_camera`。

## 7. 性能数据为什么写“待实机测试”

源码具有指标采集能力，不等于已经取得可用于简历的性能结论。FPS、CPU、RSS、FD、丢帧率和转换耗时依赖摄像头格式、分辨率、LCD、SDK、系统负载和测试时长。

正确流程：固定测试条件，运行压力监控，保存 CSV，再计算平均值、P95、最大值和趋势。未完成该流程前，README 和简历只说明“实现统计并用于定位”，不写“CPU 降低多少”或“FPS 提升多少”。

## 8. 验收清单

### 8.1 静态一致性

- `Makefile` 输出名为 `imx6ull-industrial-camera`；
- CMake project/target/run 使用相同名称；
- `manifest.json` 可被 JSON 解析；
- `LV_USE_PERF_MONITOR` 为 0；
- 项目状态页的 FPS/恢复信息仍存在；
- deploy 中不存在旧 `imx_camera_*` 和 `S99imx_camera`；
- 正式配置路径、日志、PID、安装目录全部统一；
- README 和简历不把未实现项写成已完成。

### 8.2 Ubuntu 构建

- `make info` 显示正确交叉编译器；
- `make clean && make -j4` 成功；
- 输出路径正确；
- `file` 显示 32 位 ARM EABI；
- 动态依赖与 Buildroot rootfs 匹配。

### 8.3 板端功能

- 有摄像头和无摄像头两种启动场景都能进入 GUI；
- 预览、拍照、相册、删除和分页正常；
- 连续拔插至少 10 次均能恢复；
- 状态页保留业务 FPS、恢复和错误信息；
- 右下角不再出现 LVGL 自带性能浮层；
- SIGTERM 后 Supervisor 在约 3 秒后拉起新进程；
- 开机自动启动，日志非空；
- 硬件 watchdog 只在单独验证后启用。

## 9. 当前最终版边界

- 第七阶段 UI 事件/代码结构改造已放弃；
- 相册进入性能问题不在本阶段重新优化；
- framebuffer、软件转换、BMP、poll、SysV 是当前真实实现；
- libyuv、NEON、PXP、DRM、JPEG 保存、epoll、systemd 只可写入后续计划；
- 还没有 i.MX6ULL Pro 性能实测数字；
- Windows 无法完成 ARM 板端最终编译和运行验证，必须在 Ubuntu 和板卡继续验收。

## 10. 本阶段结果

项目的代码产物、运行目录、服务、脚本、清单、README 和简历已经使用同一产品定位。第八阶段没有夸大技术栈，也没有为了包装引入与目标 Buildroot 系统不匹配的 systemd 文件。最终交付能够清楚回答四个问题：项目解决什么问题、代码如何工作、如何编译部署、哪些能力已经验证以及哪些仍待实机测试。
