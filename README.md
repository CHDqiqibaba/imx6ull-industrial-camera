# 基于 i.MX6ULL 的嵌入式 Linux 工业图像采集终端

项目标识：`imx6ull-industrial-camera`

本项目面向 i.MX6ULL Pro 嵌入式 Linux 设备，实现 USB UVC 摄像头实时预览、触摸拍照、本地相册、运行状态监控、摄像头热插拔恢复、进程监督重启和 BusyBox/SysV 开机启动。项目不是 LVGL 官方 Demo，而是一套覆盖采集、显示、存储、恢复、部署和验证流程的板端图像采集应用。

> 开发流程：Windows 编辑源码 → Ubuntu 使用 Buildroot SDK 交叉编译 → NFS 调试 → 安装到 i.MX6ULL Pro。正式构建以 `Makefile` 为准；`CMakeLists.txt` 仅同步工程元数据和目标名。

## 1. 硬件与软件平台

- 主控：NXP i.MX6ULL（ARM Cortex-A7）
- 摄像头：USB UVC 摄像头，V4L2 capture/streaming 设备
- 显示：Linux framebuffer，默认 `/dev/fb0`
- 输入：Linux evdev 触摸设备，默认 `/dev/input/event1`
- 板端系统：Buildroot/BusyBox，SysV init
- GUI：LVGL 9.3 + GUI Guider
- 语言与并发：C99、pthread、互斥锁、条件变量
- 关键接口：V4L2、`ioctl`、`mmap`、`poll`、libudev、`statvfs`、`fsync`、`rename`

## 2. 已实现功能

- 自动扫描 `/dev/video*`，过滤不可用节点；也可通过配置固定设备。
- 枚举并协商像素格式、分辨率和帧率，支持 YUYV、MJPEG、RGB565 输入降级选择。
- 使用 V4L2 MMAP 多缓冲和阻塞式 `poll` 获取帧，检查 `bytesused`、buffer index 和 QBUF/DQBUF 异常路径。
- 采集线程与 LVGL UI 线程解耦，通过双缓冲发布最新完整帧；UI 线程只复制并显示已发布帧。
- 软件完成 YUYV/MJPEG/RGB565 到 XRGB8888 或 RGB565 的转换；MJPEG 解码使用 LVGL 内置 TJPGD。
- 支持 fit/fill/stretch 预览缩放策略。
- 拍照任务异步保存 BMP，使用临时文件、`fflush`、`fsync`、原子 `rename` 和父目录同步降低掉电损坏风险。
- 相册采用动态索引、分页和缩略图，支持浏览与删除；按数量、目录容量、剩余空间和预留空间限制保存。
- 摄像头五态状态机、连续读错误阈值、陈旧帧检测、libudev 热插拔通知、周期扫描兜底和 3s～30s 指数退避重连。
- 状态页显示设备、格式、分辨率、采集/显示 FPS、恢复计数和最近错误；后台周期输出 FPS、丢帧、转换耗时等指标日志。
- LVGL 框架自带的屏幕性能浮层已关闭，避免与业务状态页重复。
- Supervisor 在应用退出后延时拉起，SysV init 负责开机启动；可选 BusyBox `watchdog` 服务负责系统级硬件看门狗。

## 3. 软件架构

```text
USB UVC Camera
      │
      ▼
camera_hal.c
V4L2 枚举/协商/MMAP/poll/DQBUF/QBUF/格式转换
      │
      ▼
camera_pipeline.c（采集线程）
双缓冲 + 帧序号 + 时间戳 + FPS/丢帧/转换耗时
      │                         │
      │ 最新完整帧             └─ 五态恢复状态机 + libudev/扫描
      ▼
camera_app.c（LVGL 主线程）
预览刷新/状态页/触摸事件
      │
      ├─ photo_save_thread.c → photo_store.c → BMP/缩略图/原子提交
      └─ album_ui.c + photo_index.c → 分页相册/删除
```

线程职责：

- LVGL 主线程：唯一访问 LVGL 对象，刷新预览、状态和相册。
- 采集线程：独占 V4L2 数据面，采集、转换并发布最新帧。
- 拍照保存线程：异步写 BMP 和生成缩略图，避免文件 IO 阻塞 UI。
- 热插拔线程：监听 libudev `video4linux` 事件，只上报事件，不直接操作 LVGL。

双缓冲按“正在写入”和“已发布”分工。采集线程只在一帧转换完成后交换索引，UI 始终读取完整帧；如果 UI 来不及消费，系统优先保留最新帧，不堆积高延迟旧帧。

## 4. V4L2 采集流程

1. 打开显式配置的设备，或扫描 `/dev/video0`～`/dev/video63`。
2. 使用 `VIDIOC_QUERYCAP` 验证 capture 与 streaming 能力。
3. 使用 `VIDIOC_ENUM_FMT`、`VIDIOC_ENUM_FRAMESIZES`、`VIDIOC_ENUM_FRAMEINTERVALS` 输出能力。
4. 根据配置与设备能力选择 YUYV、MJPEG 或 RGB565，协商最接近的分辨率和 FPS。
5. `VIDIOC_REQBUFS` 申请缓冲，`VIDIOC_QUERYBUF` 后 `mmap`，逐个 QBUF 并 STREAMON。
6. 采集循环用 `poll` 等待，DQBUF 后检查 index 与 `bytesused`，转换成功或失败都按状态安全 QBUF。
7. 退出或恢复时 STREAMOFF、`munmap`、关闭 fd，再由状态机决定重连。

## 5. LVGL 显示流程

LVGL 使用 fbdev 后端输出到配置的 framebuffer，并通过 evdev 接收触摸。采集线程不访问 LVGL；`camera_app` 的 UI timer 获取最新帧快照，根据 fit/fill/stretch 计算显示区域，再更新图像对象。状态页保留业务指标，`LV_USE_PERF_MONITOR=0` 只关闭 LVGL 自带右下角浮层，不删除后台统计。

## 6. 配置

配置优先级：环境变量 > 显式 `CAMERA_CONFIG` 文件 > 板端默认配置 > 当前目录 `camera.conf` > 内置默认值。

开发配置位于 `camera.conf`，板端配置模板位于 `deploy/camera.local.conf`。正式安装路径为：

```text
/etc/imx6ull-industrial-camera/camera.conf
```

常用配置项：

```ini
video_device=
touch_device=/dev/input/event1
fb_device=/dev/fb0
photo_dir=/data/photos
width=800
height=600
fps=15
poll_timeout_ms=10
format=AUTO
output_format=XRGB8888
scale_mode=fit
reconnect_enabled=1
udev_enabled=1
metrics_log_interval_sec=60
```

`video_device` 为空时自动扫描；常用环境变量包括 `CAMERA_VIDEO_DEVICE`、`CAMERA_TOUCH_DEVICE`、`CAMERA_FB_DEVICE`、`CAMERA_WIDTH`、`CAMERA_HEIGHT`、`CAMERA_FPS` 和 `CAMERA_CONFIG`。

## 7. Ubuntu 交叉编译

默认工具链前缀为：

```text
/home/book/100ask_imx6ull-sdk/ToolChain/arm-buildroot-linux-gnueabihf_sdk-buildroot/bin/arm-buildroot-linux-gnueabihf-
```

编译：

```sh
cd /home/book/nfs_rootfs/imx6ull-industrial-camera
make clean
make -j4
```

输出：

```text
build/bin/imx6ull-industrial-camera
```

Makefile 默认强制使用上述已验证的 SDK 路径，避免 Ubuntu 环境中已有的短 `CROSS_COMPILE` 变量意外覆盖。工具链安装位置不同，仍可通过 make 命令行覆盖完整前缀（命令行变量优先级高于 Makefile）：

```sh
make -j4 CROSS_COMPILE=/opt/imx6ull-sdk/bin/arm-buildroot-linux-gnueabihf-
```

检查产物与依赖：

```sh
file build/bin/imx6ull-industrial-camera
arm-buildroot-linux-gnueabihf-readelf -d \
  build/bin/imx6ull-industrial-camera | grep NEEDED
```

目标 rootfs 需要与 SDK 匹配，并提供 `libudev.so.1`。Windows 只用于编辑，不能将 Windows 可执行文件放到板端运行。

## 8. NFS 调试

将工程放到板端 `/mnt/imx6ull-industrial-camera` 后运行：

```sh
chmod +x deploy/*.sh
./deploy/imx6ull-industrial-camera-launch-nfs.sh
```

挂载目录不同可覆盖：

```sh
IMX6ULL_CAMERA_NFS_DIR=/mnt/other/path \
  ./deploy/imx6ull-industrial-camera-launch-nfs.sh
```

## 9. 板端正式安装与 SysV 开机启动

```sh
mkdir -p /opt/imx6ull-industrial-camera/bin \
  /etc/imx6ull-industrial-camera /data/photos /var/log

cp build/bin/imx6ull-industrial-camera \
  /opt/imx6ull-industrial-camera/bin/
cp deploy/imx6ull-industrial-camera-launch-local.sh \
  /opt/imx6ull-industrial-camera/
cp deploy/imx6ull-industrial-camera-supervisor.sh \
  /opt/imx6ull-industrial-camera/
cp deploy/imx6ull-industrial-camera-stress-monitor.sh \
  /opt/imx6ull-industrial-camera/
cp deploy/camera.local.conf \
  /etc/imx6ull-industrial-camera/camera.conf
cp deploy/S99imx6ull-industrial-camera \
  /etc/init.d/S99imx6ull-industrial-camera

chmod +x /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera \
  /opt/imx6ull-industrial-camera/*.sh \
  /etc/init.d/S99imx6ull-industrial-camera
sync
```

服务管理：

```sh
/etc/init.d/S99imx6ull-industrial-camera start
/etc/init.d/S99imx6ull-industrial-camera status
/etc/init.d/S99imx6ull-industrial-camera restart
/etc/init.d/S99imx6ull-industrial-camera stop
tail -f /var/log/imx6ull-industrial-camera.log
```

Supervisor 的 PID 文件是 `/var/run/imx6ull-industrial-camera.pid`。Supervisor 在自身进程内重新打开日志，适配 BusyBox `start-stop-daemon -b` 将输出重定向到 `/dev/null` 的行为。

## 10. Watchdog 与异常恢复

恢复分三层：

1. 摄像头故障：应用内五态状态机、libudev 和周期扫描自动重连。
2. 应用进程退出：Supervisor 记录退出并在 3 秒后重新拉起。
3. Linux 长时间无法调度用户态：可选 BusyBox `watchdog` 服务通过 `/dev/watchdog0` 触发整板复位。

`deploy/watchdog.init.template` 不会自动启用。必须先在现场验证板级 watchdog 的停止语义、超时参数和 PID 管理，再复制为 `/etc/init.d/S98imx6ull-industrial-camera-watchdog`。应用本身不直接操作 `/dev/watchdog0`，不要把该方案描述成“应用内喂狗”。

## 11. 性能与稳定性测试

工程已保留后台统计和 `deploy/imx6ull-industrial-camera-stress-monitor.sh`，但尚未取得可公开的 i.MX6ULL Pro 实测数值，因此不在文档中虚构 FPS、CPU 或内存结果。

运行监控：

```sh
/opt/imx6ull-industrial-camera/imx6ull-industrial-camera-stress-monitor.sh \
  60 /data/log/imx6ull-industrial-camera-stress.csv
```

建议完成 24 h 后再进行 72 h 测试，记录以下数据：

| 项目 | 测试条件 | 实测结果 |
|---|---|---|
| 采集/显示 FPS | 800×600、15 FPS、指定输入格式 | 待实机测试 |
| CPU 占用 | 稳态预览与连续拍照 | 待实机测试 |
| RSS/FD | 24 h、72 h 趋势 | 待实机测试 |
| 丢帧与转换耗时 | YUYV、MJPEG 分别测试 | 待实机测试 |
| 热插拔恢复 | 连续拔插 10 次 | 待实机测试 |
| Supervisor 拉起 | 主动终止应用进程 | 待实机测试 |

## 12. 常见问题

- 没有画面：检查 `ls -l /dev/video*`、配置文件、`VIDIOC_QUERYCAP` 日志和摄像头支持格式。
- 触摸无响应：使用 `evtest` 确认 event 节点，再修改 `touch_device`。
- framebuffer 打不开：确认 `/dev/fb0` 权限、分辨率和 LVGL fbdev 配置。
- `check-toolchain` 报错：先执行 `command -v arm-buildroot-linux-gnueabihf-gcc` 和 `make info`。Makefile 使用 `command -v`，既支持 PATH 中的短命令，也支持完整工具链路径；旧版 `test -x` 会把 PATH 中可用的编译器误判为不存在。
- 找不到 `libudev.h` 或 `-ludev`：确认使用 Buildroot SDK，而不是 Ubuntu 主机 gcc。
- BusyBox 提示 `pgrep: command not found`：不要继续使用空的 `APP_PID`。本项目压力监控脚本通过读取 `/proc/[0-9]*/status` 中的 `PPid` 查找 Supervisor 的直接子进程，不依赖 `pgrep`。
- 服务 `restart` 后出现 `VIDIOC_S_FMT ... Device or resource busy`：旧版停止流程可能在 BusyBox shell 等待子进程时遗留应用。新版 SysV 脚本在停止 Supervisor 后按 `/proc/<pid>/exe` 精确清理本项目残留进程，避免多个实例争用摄像头；不要用宽泛的 `killall` 误杀其他相机程序。
- `/proc/<pid>/fd/1` 显示 `/tmp/imx6ull-industrial-camera.log`：Buildroot 可能把 `/var/log` 链接到 `/tmp`，应使用 `readlink -f /var/log/imx6ull-industrial-camera.log` 比较规范路径或使用 `ls -li` 比较 inode；两者一致时不是日志重定向错误。需要持久保存日志时，应将日志路径改到板端持久化分区。
- SysV 服务有进程但没有日志：确认使用新版 Supervisor，检查应用 fd 1/2 是否指向正式日志。
- 摄像头离线后反复重试：检查 udev 事件、周期扫描和 3s～30s 退避参数。
- 拍照被拒绝：检查 `/data/photos` 数量、目录容量、剩余空间和预留空间阈值。

## 13. 当前边界与后续扩展

当前真实边界：只使用 framebuffer，不使用 DRM；转换为 C 软件实现，没有接入 libyuv、NEON 或 PXP；使用 `poll` 而非 `epoll`；拍照只保存 BMP，不保存 JPEG；板端使用 BusyBox/SysV，不使用 systemd；性能数值待实机测试。

后续可评估：

- 对比 libyuv、ARM NEON 与 i.MX6ULL PXP 的转换/缩放收益。
- 增加 JPEG 拍照保存和质量参数。
- 在目标系统支持后评估 DRM/KMS 显示路径。
- 增加网络上传、远程配置、设备心跳和结构化日志。
- 用应用心跳扩展 Supervisor，使其能识别“进程存在但业务卡死”。

## 14. 目录说明

```text
ui/app/       采集、转换、线程、拍照、相册和恢复业务代码
ui/custom/    GUI Guider 自定义接入层
ui/generated/ GUI Guider 生成的页面、字体和图片
deploy/       NFS/本地启动、Supervisor、SysV、压力监控和 Watchdog 模板
docs/         阶段改造和学习文档
lvgl/         LVGL 9.3 源码
camera.conf   开发/NFS 配置
Makefile      Ubuntu 正式交叉编译入口
```

许可证见 `LICENSE`。
