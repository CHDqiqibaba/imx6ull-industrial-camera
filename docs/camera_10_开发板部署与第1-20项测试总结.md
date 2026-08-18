# camera_10 开发板部署与第 1—20 项测试总结

## 1. 文档目的

本文记录 `camera_10` 从 Windows 源码、Ubuntu 交叉编译、NFS 调试到 i.MX6ULL Pro 本地部署的完整测试过程，重点说明：测试了什么、为什么测试、实际遇到什么问题、如何定位根因、代码或脚本从什么修改成什么，以及最终是否通过。

本文同时作为以后重新部署开发板时的操作手册。所有结论以本次真实源码、终端输出和板端运行结果为准，不把计划写成已实现，不把短时观察值写成长期性能结论。

## 2. 项目与测试环境

| 项目 | 实际值 |
|---|---|
| 项目名称 | 基于 i.MX6ULL 的嵌入式 Linux 工业图像采集终端 |
| 产品标识/可执行文件 | `imx6ull-industrial-camera` |
| Windows 源码 | `F:\linux\lvgl\V9.3\camera\camera_10` |
| Ubuntu/NFS 工程 | `/home/book/nfs_rootfs/imx6ull-industrial-camera` |
| 板端 NFS 路径 | `/mnt/imx6ull-industrial-camera` |
| 板端正式安装 | `/opt/imx6ull-industrial-camera` |
| 正式配置 | `/etc/imx6ull-industrial-camera/camera.conf` |
| 照片目录 | `/data/photos` |
| 相机服务 | `/etc/init.d/S99imx6ull-industrial-camera` |
| Watchdog 服务 | `/etc/init.d/S98imx6ull-industrial-camera-watchdog` |
| 相机服务日志 | `/var/log/imx6ull-industrial-camera.log`，在本机规范路径解析为 `/tmp/imx6ull-industrial-camera.log` |
| 板端系统 | Buildroot/BusyBox、SysV init、可写 ext4 根文件系统 |
| 显示 | `/dev/fb0`，1024×600，32 bpp，stride 4096 |
| 摄像头 | USB UVC，实测 `/dev/video1`，YUYV 800×600@15 FPS |
| Watchdog | `/dev/watchdog0`，i.MX2 WDT，60 s 超时、20 s 喂狗 |
| 测试日期 | 2026-08-11 |

## 3. 证据等级和结论规则

本文使用三种证据等级：

- **实机已验证**：保留了板端命令、PID、日志、状态迁移或重启后的实际输出。
- **结果确认但原始输出不完整**：可由二进制哈希、后续运行状态、文件内容或前后 PID 变化确认，但没有保留该步骤全部终端文本。
- **未执行/待测试**：只存在方案或脚本，没有形成约定时长和条件下的实际结果。

“通过”只代表该测试项的约定目标通过，不代表没有任何后续优化空间。例如短时日志显示约 12～14 FPS，只能证明实时链路在运行，不能替代 24 h/72 h 压力测试。

## 4. 总体测试结论

| 编号 | 测试项 | 证据等级 | 最终结论 |
|---:|---|---|---|
| 1 | 三端路径与目标系统确认 | 实机已验证 | 通过 |
| 2 | 旧项目、旧服务和资源占用排查 | 实机已验证 | 通过，保留旧目录但停止旧运行入口 |
| 3 | Windows 到 Ubuntu 工程同步 | 结果确认但原始输出不完整 | 通过 |
| 4 | Shell 权限与换行检查 | 实机已验证 | 通过，修复 `Permission denied` |
| 5 | Buildroot 工具链与 Makefile 检查 | 实机已验证 | 通过，修复工具链变量覆盖 |
| 6 | Makefile 正式构建 | 实机结果确认 | 通过，生成目标程序 |
| 7 | 目标架构与动态依赖兼容 | 结果确认但原始输出不完整 | 通过运行结果确认；建议以后保留 `file/readelf` 输出 |
| 8 | NFS 目录与板端访问 | 实机已验证 | 通过 |
| 9 | framebuffer、触摸、摄像头节点检查 | 实机已验证 | 通过 |
| 10 | NFS 前台启动 | 实机已验证 | 通过 |
| 11 | NFS 功能与资源冲突测试 | 实机已验证 | 基本功能通过；发现并解决多实例争用 |
| 12 | 安装到板端本地存储 | 实机已验证 | 通过 |
| 13 | 本地配置、权限和文件一致性 | 实机已验证 | 通过，NFS 与 `/opt` 二进制 MD5 一致 |
| 14 | 本地 Launcher 前台运行 | 实机已验证 | 通过 |
| 15 | SysV 服务管理 | 实机已验证 | 通过，修复 stop/restart 遗留子进程 |
| 16 | Supervisor 自动拉起 | 结果确认但完整输出未保留 | 通过，应用 PID 变化且 Supervisor 持续运行 |
| 17 | 日志文件描述符 | 实机已验证 | 通过，`/var/log` 规范路径为 `/tmp` |
| 18 | 相机服务开机自动启动 | 实机已验证 | 通过，脱离 NFS 本地启动 |
| 19 | 24 h/72 h 压力监控 | 未执行/待测试 | 按决定跳过，不提供长期性能结论 |
| 20 | Hardware Watchdog 前台、后台和开机启动 | 实机已验证 | 通过 |

## 5. 第 1 项：确认三端路径和目标系统

### 测试目的

避免把 Windows 编辑路径、Ubuntu 编译路径、板端 NFS 路径和板端正式安装路径混为一谈，并确认目标板实际使用 SysV 而不是 systemd。

### 操作命令

```sh
cat /proc/cmdline
cat /proc/mounts | grep ' / '
df -h / /opt /etc /data
ls -l /etc/init.d/
```

### 预期结果

根文件系统可写；存在 BusyBox SysV 启动脚本；`/opt`、`/etc` 和 `/data` 可以持久保存文件。

### 实际结果

板端根文件系统为 `/dev/root`、ext4、`rw`，内核命令行为 `root=/dev/mmcblk1p2 rootwait rw`；`/opt`、`/etc`、`/data` 都位于同一可写根文件系统。

### 遇到的问题

早期建议中包含 systemd，但目标板没有使用 systemd。

### 原因分析

Buildroot/BusyBox 的系统管理方式与常规 Ubuntu 不同，不能把桌面 Linux 的服务方案直接照搬到目标板。

### 修改方案

正式部署统一使用 `S98/S99 + start-stop-daemon + Supervisor`，systemd 只保留为未来系统升级方向。

### 最终结论

**通过，实机已验证。**

## 6. 第 2 项：排查旧项目、旧服务和资源占用

### 测试目的

确保旧 `/opt/imx_camera`、旧 `S99imx_camera` 或残留进程不会与新项目争用 framebuffer、触摸和摄像头。

### 操作命令

```sh
ps w | grep -E 'imx_camera|imx6ull|supervisor|/bin/main' | grep -v grep
ls -l /etc/init.d/*camera* 2>/dev/null
ls -ld /opt/imx_camera /opt/imx6ull-industrial-camera 2>/dev/null
```

旧启动脚本采用可恢复方式停用：

```sh
if [ -e /etc/init.d/S99imx_camera ]; then
    mv /etc/init.d/S99imx_camera /root/S99imx_camera.disabled
fi
```

### 预期结果

只保留一个正在运行的相机应用；旧目录可以保留作为参考，但不能自动启动或占用设备。

### 实际结果

旧 `/opt/imx_camera` 目录保留，新 `/opt/imx6ull-industrial-camera` 成功安装；旧服务入口被停用。后续曾发现遗留 Supervisor PID 340 和应用进程，这成为 `Device or resource busy` 的直接原因。

### 遇到的问题

旧进程未退出时，新程序执行 `VIDIOC_S_FMT YUYV 800x600` 返回 `Device or resource busy`，实时画面闪烁。

### 原因分析

V4L2 摄像头正在被另一个应用实例占用。仅查看服务 PID 文件不足以发现失管的旧 Supervisor 和孤儿应用。

### 修改方案

先精确检查 `/proc/<pid>/exe`，再停止残留 Supervisor 和应用；不使用宽泛 `killall`。旧目录不删除，但旧服务不再启动。

### 最终结论

**通过，实机已验证。** 保留旧文件不等于允许旧进程运行。

## 7. 第 3 项：Windows 源码同步到 Ubuntu

### 测试目的

确保 Ubuntu 编译的不是旧工程，并同步 Makefile、deploy、配置和文档，而不只是同步 C 文件。

### 操作命令

Windows 源码：

```text
F:\linux\lvgl\V9.3\camera\camera_10
```

Ubuntu 目标：

```text
/home/book/nfs_rootfs/imx6ull-industrial-camera
```

同步后检查关键文件：

```sh
ls -l Makefile README.md deploy/
grep -n 'imx6ull-industrial-camera' Makefile CMakeLists.txt manifest.json
```

### 预期结果

Ubuntu 工程包含完整最终源码和部署文件，命名统一为 `imx6ull-industrial-camera`。

### 实际结果

Ubuntu 成功生成新目标程序，板端 `/mnt/imx6ull-industrial-camera` 能访问 deploy 和 build 输出；后续 NFS 与 `/opt` 二进制哈希一致。

### 遇到的问题

Windows、Ubuntu、板端三份脚本若版本不一致，会重新引入旧日志、旧进程管理或 `pgrep` 依赖。

### 原因分析

该项目不只有 C 源码，部署行为还由 Makefile、配置和 Shell 脚本共同决定。

### 修改方案

以后始终同步完整工程；修改部署脚本后必须同时更新 Ubuntu NFS 工程和板端 `/opt`/`/etc/init.d`。

### 最终结论

**通过，结果已确认，但没有保留完整同步工具输出。**

## 8. 第 4 项：Shell 权限和换行检查

### 测试目的

确保 Windows 编辑的 Shell 脚本能在 BusyBox `/bin/sh` 中执行。

### 操作命令

```sh
chmod +x deploy/*.sh deploy/S99*
```

如出现 CRLF：

```sh
dos2unix deploy/*.sh deploy/S99*
```

### 预期结果

Launcher 可直接执行，不出现 `Permission denied` 或 `/bin/sh^M`。

### 实际结果

第一次执行 `./deploy/imx6ull-industrial-camera-launch-nfs.sh` 返回 `Permission denied`；补充执行权限后能够运行。

### 遇到的问题

NFS 中的脚本没有执行位。

### 原因分析

Windows 文件复制和 NFS 导出过程不一定保留 Linux 可执行权限。

### 修改方案

部署前统一执行 `chmod +x`；若解释器包含 `^M`，在 Ubuntu 使用 `dos2unix` 转换为 LF。

### 最终结论

**通过，实机已验证。**

## 9. 第 5 项：Buildroot 工具链和 Makefile 检查

### 测试目的

确保唯一正式构建方式 Makefile 使用正确的 Buildroot ARM 交叉编译器。

### 操作命令

```sh
make info
command -v arm-buildroot-linux-gnueabihf-gcc
make -j4
```

### 预期结果

Makefile 使用已验证 SDK 的完整前缀，`check-toolchain` 先于编译执行。

### 实际结果

最初出现：

```text
Error: C compiler not found: arm-buildroot-linux-gnueabihf-gcc
```

同时 `make -j4` 的其他任务仍尝试调用短编译器名称。

### 遇到的问题

`camera_9` Makefile 可用，`camera_10` Makefile 被 Ubuntu 环境中的 `CROSS_COMPILE` 覆盖。

### 原因分析

`?=` 会接受环境中已有的短 `CROSS_COMPILE`；旧检查还可能把 PATH 中的命令与完整路径混淆。并行依赖关系不严谨时，工具链检查失败后其他编译任务仍会启动。

### 修改方案

- 默认交叉编译前缀由条件赋值改为确定赋值，保持命令行参数仍可覆盖；
- `check-toolchain` 使用 `command -v`；
- 编译目标通过 order-only prerequisite 等待工具链检查；
- Makefile 作为唯一正式构建方式，CMakeLists 只同步名称和输出配置。

### 最终结论

**通过，实机前的 Ubuntu 构建已验证。**

## 10. 第 6 项：Makefile 正式构建

### 测试目的

生成最终产品名的 ARM 可执行文件。

### 操作命令

```sh
cd /home/book/nfs_rootfs/imx6ull-industrial-camera
make clean
make -j4
ls -lh build/bin/imx6ull-industrial-camera
```

### 预期结果

生成：

```text
build/bin/imx6ull-industrial-camera
```

### 实际结果

修复工具链后生成目标程序，并成功在板端 NFS 和 `/opt` 运行。曾记录 NFS 与正式安装二进制 MD5：

```text
509cbea4cd49cd8985239180d2d73d20
```

### 遇到的问题

工具链检查失败时自然不会生成 `build/bin/imx6ull-industrial-camera`。

### 原因分析

这是第 5 项工具链变量错误的结果，不是链接输出目录自身故障。

### 修改方案

先修复 Makefile 和 SDK 路径，再执行干净构建，不在失败状态下继续查找不存在的产物。

### 最终结论

**通过，运行结果和哈希已确认。**

## 11. 第 7 项：目标架构和动态依赖检查

### 测试目的

避免把 Ubuntu x86 程序或不匹配 rootfs 的 ARM 程序复制到开发板。

### 操作命令

```sh
file build/bin/imx6ull-industrial-camera
arm-buildroot-linux-gnueabihf-readelf -d \
  build/bin/imx6ull-industrial-camera | grep NEEDED
```

板端可补充：

```sh
file /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera
```

### 预期结果

目标为 32 位 ARM EABI，动态解释器和 `libudev.so.1` 与 Buildroot rootfs 匹配。

### 实际结果

程序在 i.MX6ULL 上成功启动、加载 libudev、打开 framebuffer 和 UVC 摄像头，运行结果证明架构和主要动态依赖匹配。

### 遇到的问题

本次记录没有保留完整 `file/readelf` 原始输出。

### 原因分析

运行成功是强证据，但不如构建归档中同时保存静态检查输出完整。

### 修改方案

以后每次发布将 `file`、`readelf -d` 和 MD5/SHA256 一起保存到版本测试记录。

### 最终结论

**通过运行结果确认；原始静态检查证据不完整。**

## 12. 第 8 项：NFS 目录和板端访问

### 测试目的

在正式复制到 `/opt` 前，通过 NFS 快速验证 Ubuntu 构建产物。

### 操作命令

```sh
cd /mnt/imx6ull-industrial-camera
ls -l build/bin/imx6ull-industrial-camera deploy/
```

### 预期结果

板端能够读取 Ubuntu NFS 工程和最新构建产物。

### 实际结果

板端成功进入 `/mnt/imx6ull-industrial-camera` 并执行 Launcher。重启后 NFS 没有自动挂载，`cmp` 返回 2 和 `No such file or directory`，这不影响 `/opt` 本地项目运行。

### 遇到的问题

把“重启后 NFS 文件不存在”误认为文件内容不同。

### 原因分析

`cmp` 返回 2 表示 I/O/路径错误，不表示两个文件内容不同；重启后 `/mnt` 未重新挂载。

### 修改方案

NFS 只用于开发调试，不作为最终运行依赖；比较文件前先确认挂载和路径存在。

### 最终结论

**通过，实机已验证。**

## 13. 第 9 项：板端显示、输入和摄像头基础检查

### 测试目的

确认应用依赖的设备节点和显示参数与配置一致。

### 操作命令

```sh
fbset -i
cat /sys/class/graphics/fb0/virtual_size
cat /sys/class/graphics/fb0/bits_per_pixel
cat /proc/fb
ls -l /dev/video*
cat /proc/bus/input/devices
```

### 预期结果

`/dev/fb0` 为 1024×600、32 bpp；UVC 视频节点存在；触摸节点与配置一致。

### 实际结果

fb0 为 `mxs-lcdif`，1024×600、32 bpp、LineLength 4096；摄像头最终使用 `/dev/video1`；配置使用 `/dev/input/event1`。

### 遇到的问题

曾出现黑屏、`mxs wait for pan flip timeout` 和画面闪烁。

### 原因分析

framebuffer 参数本身正确。后续确认持续闪烁的直接原因是多个应用实例争用摄像头；单凭 `pan flip timeout` 不能断言应用显示代码失败。黑屏事件没有足够证据全部归因于同一个根因。

### 修改方案

同时检查 framebuffer、应用进程数量、摄像头占用和服务日志，不只检查一个设备节点。

### 最终结论

**基础设备检查通过；黑屏事件按证据边界记录。**

## 14. 第 10 项：NFS 前台运行

### 测试目的

在不修改板端正式安装的情况下验证最新构建。

### 操作命令

```sh
cd /mnt/imx6ull-industrial-camera
chmod +x deploy/*.sh
./deploy/imx6ull-industrial-camera-launch-nfs.sh
```

### 预期结果

加载 NFS 配置，进入 GUI，打开摄像头并进入 `STREAMING`。

### 实际结果

权限修复后 Launcher 能运行；应用枚举 YUYV/MJPEG，选择 YUYV 800×600@15 FPS，并启动 pipeline、hotplug 和 photo_save 线程。

### 遇到的问题

第一次执行返回 `Permission denied`；已有本地程序运行时出现 `Device or resource busy`。

### 原因分析

分别由脚本缺少执行位和摄像头被另一进程占用导致。

### 修改方案

先 `chmod +x`，再确保旧服务和旧应用完全停止，最后前台启动 NFS 版本。

### 最终结论

**通过，实机已验证。**

## 15. 第 11 项：NFS 功能和资源冲突测试

### 测试目的

验证预览、页面切换、相册、状态日志和摄像头异常恢复，同时识别多实例问题。

### 操作命令

```sh
ps w | grep -E 'imx_camera|imx6ull|supervisor' | grep -v grep
tail -f /var/log/imx6ull-industrial-camera.log
```

在界面执行主页、预览、相册切换，并观察日志状态。

### 预期结果

页面切换正常；摄像头只被一个应用占用；异常后能够回到 `STREAMING`。

### 实际结果

日志记录 `enter preview/main/album`；单实例时采集和显示正常。多实例时 `VIDIOC_S_FMT` 返回 busy，并进入 `ERROR -> RECONNECTING`。

### 遇到的问题

连续快速拔插 UVC 摄像头出现 `Failed to resubmit video URB (-19)` 和 `sysfs_remove_group` 内核警告。

### 原因分析

资源 busy 属于用户态多实例；快速反复拔插触发的是目标板旧内核 UVC/input 移除路径问题，两者不能混为一谈。

### 修改方案

只保留一个相机实例；热插拔测试之间保留足够枚举和恢复时间，不用连续快速拔插制造无意义的内核噪声。

### 最终结论

**基本功能通过；规范化 10 次热插拔和长期统计没有形成完整测试报告。**

## 16. 第 12 项：安装到开发板本地存储

### 测试目的

让项目脱离 Ubuntu、NFS、网线和开发机独立运行。

### 操作命令

```sh
mkdir -p /opt/imx6ull-industrial-camera/bin \
  /etc/imx6ull-industrial-camera /data/photos /var/log

cp /mnt/imx6ull-industrial-camera/build/bin/imx6ull-industrial-camera \
  /opt/imx6ull-industrial-camera/bin/
cp /mnt/imx6ull-industrial-camera/deploy/imx6ull-industrial-camera-launch-local.sh \
  /opt/imx6ull-industrial-camera/
cp /mnt/imx6ull-industrial-camera/deploy/imx6ull-industrial-camera-supervisor.sh \
  /opt/imx6ull-industrial-camera/
cp /mnt/imx6ull-industrial-camera/deploy/camera.local.conf \
  /etc/imx6ull-industrial-camera/camera.conf
```

### 预期结果

二进制、Launcher、Supervisor 和本地配置都位于持久化根文件系统。

### 实际结果

`/opt`、`/etc`、`/data` 均位于 `/dev/root` ext4；断电重启后文件仍存在。

### 遇到的问题

旧 `/opt/imx_camera` 与新目录同时存在，容易误判重启后运行的是哪个版本。

### 原因分析

保留旧目录是用户选择，但必须通过 cmdline、MD5 和服务脚本确认实际运行路径。

### 修改方案

不删除旧目录；停用旧服务，正式服务只执行 `/opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera`。

### 最终结论

**通过，实机已验证。**

## 17. 第 13 项：本地配置、权限和文件一致性

### 测试目的

避免本地运行仍引用 NFS 路径或复制了旧二进制。

### 操作命令

```sh
chmod +x /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera \
  /opt/imx6ull-industrial-camera/*.sh

md5sum \
  /mnt/imx6ull-industrial-camera/build/bin/imx6ull-industrial-camera \
  /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera

grep -E 'video_device|fb_device|touch_device|photo_dir' \
  /etc/imx6ull-industrial-camera/camera.conf
```

### 预期结果

两个二进制哈希一致；正式照片目录为 `/data/photos`；设备路径符合板端实际节点。

### 实际结果

两个二进制 MD5 均为 `509cbea4cd49cd8985239180d2d73d20`；配置加载 `/dev/fb0`、`/dev/input/event1`、`/data/photos`，摄像头为自动扫描。

### 遇到的问题

仅凭目录名或屏幕外观无法判断是否运行了新程序。

### 原因分析

第八阶段没有重做 UI，camera_9 和 camera_10 的画面可能相似；必须检查可执行路径、哈希和日志前缀。

### 修改方案

部署后固定执行 MD5、`/proc/<pid>/cmdline` 和配置文件检查。

### 最终结论

**通过，实机已验证。**

## 18. 第 14 项：本地 Launcher 前台运行

### 测试目的

在启用 SysV 服务前证明 `/opt` 本地安装不依赖 NFS。

### 操作命令

```sh
/opt/imx6ull-industrial-camera/imx6ull-industrial-camera-launch-local.sh
```

### 预期结果

从 `/etc` 加载配置，使用 `/data/photos`，进入 `STREAMING`，按 Ctrl+C 优雅退出。

### 实际结果

单实例清理后成功打开 `/dev/video1 YUYV 800x600 fps=15`；日志显示页面切换、指标输出和各线程在 Ctrl+C 后停止。

### 遇到的问题

第一次本地前台验证仍出现 busy，因为旧程序或 Supervisor 没有退出。

### 原因分析

“本地 Launcher 正确”与“设备当前没有被别的进程占用”是两个独立条件。

### 修改方案

前台测试前停止 SysV 服务，并精确扫描 `/proc/*/exe`；确认没有相机实例后再启动。

### 最终结论

**通过，实机已验证。**

## 19. 第 15 项：SysV 服务管理

### 测试目的

验证 start、stop、restart、status、PID 文件和服务日志，并保证 restart 不遗留旧应用。

### 操作命令

```sh
/etc/init.d/S99imx6ull-industrial-camera start
/etc/init.d/S99imx6ull-industrial-camera status
/etc/init.d/S99imx6ull-industrial-camera restart
/etc/init.d/S99imx6ull-industrial-camera stop
```

### 预期结果

服务状态准确；stop 后 Supervisor 和应用都退出；restart 后只有一组新进程。

### 实际结果

干净启动得到 Supervisor 1581、应用 1587；修复后 restart 得到 Supervisor 1874、应用 1881，旧 PID 均消失，`APP_COUNT=1`，摄像头重新进入 `STREAMING`。

### 遇到的问题

旧脚本停止 PID 文件中的 Supervisor 后，曾遗留 PID 340/401 等失管进程，导致新应用 busy 和画面闪烁。

### 原因分析

精简 BusyBox shell 在 Supervisor 等待子进程时可能延后处理 trap；只停止 PID 文件对应的 Supervisor 不能保证所有旧应用都已退出。

### 修改方案

`S99imx6ull-industrial-camera` 增加 `find_installed_app_pids` 和 `stop_remaining_apps`：停止 Supervisor 后按 `/proc/<pid>/exe` 精确匹配正式 `/opt` 可执行文件，先 TERM，等待 5 s 后才对无响应进程 KILL。

### 最终结论

**通过，实机已验证，且真实问题已同步修复到最终源码。**

## 20. 第 16 项：Supervisor 自动拉起

### 测试目的

验证应用退出后 Supervisor 仍在，并在约 3 s 后拉起新应用。

### 操作命令

```sh
SUP_PID=$(cat /var/run/imx6ull-industrial-camera.pid)
# BusyBox 没有 pgrep，测试时通过 /proc/<pid>/status 的 PPid 查找子进程。
kill -TERM "$APP_PID"
sleep 10
```

### 预期结果

Supervisor PID 不变，旧应用消失，新应用 PID 不同，日志最终回到 `STREAMING`。

### 实际结果

后续检查中 Supervisor 仍为 1874，应用 PID 已由 1881 变化为 2211，服务持续运行。

### 遇到的问题

原测试命令使用 `pgrep -P`，板端 BusyBox 返回 `pgrep: command not found`；空 `APP_PID` 使 `/proc/$APP_PID/cmdline` 退化为 `/proc/cmdline`，显示内核启动参数。

### 原因分析

最小 BusyBox rootfs 没有安装 `pgrep`。空变量直接拼接路径会访问错误对象，甚至可能让后续 `kill` 变得危险。

### 修改方案

临时诊断通过 `/proc/[0-9]*/status` 的 `PPid` 查找子进程；最终压力监控脚本内置同等逻辑，不依赖 `pgrep`。临时函数不是应用运行依赖，不要求每次登录定义。

### 最终结论

**通过，前后 PID 和后续运行状态已确认；完整测试终端输出未单独归档。**

## 21. 第 17 项：日志文件描述符

### 测试目的

验证 Supervisor 和应用的 stdout/stderr 都进入项目日志，而不是 `/dev/null`。

### 操作命令

```sh
readlink /proc/$SUP_PID/fd/1
readlink /proc/$SUP_PID/fd/2
readlink /proc/$APP_PID/fd/1
readlink /proc/$APP_PID/fd/2
readlink -f /var/log/imx6ull-industrial-camera.log
```

### 预期结果

四个 fd 指向同一个规范日志文件，日志每 60 s 增加 `[metric]`。

### 实际结果

四个 fd 均显示 `/tmp/imx6ull-industrial-camera.log`；通过 `/var/log/imx6ull-industrial-camera.log` 读取时日志持续增长到 uptime 300 s。

### 遇到的问题

最初按字符串与 `/var/log/...` 比较，自动判定为 FAIL。

### 原因分析

Buildroot 将 `/var/log` 链接到 `/tmp`，`/proc/<pid>/fd` 显示解析后的规范路径。两者是同一个文件，不是重定向错误。

### 修改方案

使用 `readlink -f` 或 inode 比较，不直接比较未解析字符串；明确 `/tmp` 日志重启后可能丢失，关键证据应复制到 `/data/log`。

### 最终结论

**通过，实机已验证。**

功能验证期间观察到采集/显示约 12～14 FPS；这只是短时观察值，不能替代第 19 项压力测试结论。

## 22. 第 18 项：相机服务开机自动启动

### 测试目的

验证断电/重启后项目不依赖 NFS 和人工命令，能够从 `/opt` 自动启动。

### 操作命令

```sh
sync
reboot

/etc/init.d/S99imx6ull-industrial-camera status
cat /var/run/imx6ull-industrial-camera.pid
tail -n 100 /var/log/imx6ull-industrial-camera.log
```

### 预期结果

重启后 S99 自动启动 Supervisor 和应用，GUI、摄像头、触摸和日志正常。

### 实际结果

用户确认所有验收条件满足，第 18 项通过。重启后 NFS 路径缺失但 `/opt` 服务正常，进一步证明本地部署独立运行。

### 遇到的问题

重启后曾误以为又运行旧项目；需要区分相似 UI 与真实可执行路径。

### 原因分析

第八阶段主要是工程包装和部署，不是 UI 改版。视觉相似不能作为版本判断依据。

### 修改方案

通过服务状态、PID、`/proc/<pid>/cmdline`、MD5 和新日志前缀确认版本。

### 最终结论

**通过，实机已验证。**

## 23. 第 19 项：长期压力监控

### 测试目的

通过 24 h/72 h CSV 记录评估 CPU、RSS、FD、FPS、丢帧、重连和进程稳定性。

### 操作命令

计划命令为：

```sh
/opt/imx6ull-industrial-camera/imx6ull-industrial-camera-stress-monitor.sh \
  60 /data/log/imx6ull-industrial-camera-stress.csv
```

### 预期结果

固定条件下形成连续 CSV，再计算平均值、P5/P95、最大值和趋势。

### 实际结果

未运行正式压力监控，没有 24 h 或 72 h CSV。

### 遇到的问题

无运行问题；该项由用户明确决定跳过。

### 原因分析

项目具备监控能力不等于已经取得长期测试结果。

### 修改方案

保持脚本和后台指标能力，未来需要正式性能数据时再测试。开始前还应补充 CSV 中的 state、frames、drop、timeout、readerr 和 convert_ms，并处理板端 1970 时间问题。

### 最终结论

**未执行/待测试。** README、简历和项目总结不得声称“通过 24 h/72 h 压力测试”，也不得把短时 12～14 FPS 写成正式性能指标。

## 24. 第 20 项：Hardware Watchdog

### 测试目的

验证 `/dev/watchdog0`、BusyBox 用户态喂狗、停止语义、前台 Ctrl+C、安全超时、后台 PID 管理和 S98 开机启动。

### 操作命令

只读检查：

```sh
ls -l /dev/watchdog*
zcat /proc/config.gz | grep -E 'CONFIG_WATCHDOG|NOWAYOUT'
/sbin/watchdog --help
dmesg | grep -i -E 'watchdog|wdog|wdt'
```

前台验证：

```sh
/sbin/watchdog -F -T 60 -t 20 /dev/watchdog0
# 运行至少 45 s 后按 Ctrl+C，再等待 75 s。
```

后台服务：

```sh
/etc/init.d/S98imx6ull-industrial-camera-watchdog start
/etc/init.d/S98imx6ull-industrial-camera-watchdog status
```

### 预期结果

`nowayout=0`；前台和后台均能喂狗；停止后等待超过 60 s 不复位；后台 PID 文件与实际进程一致；重启后 S98 自动启动且无循环复位。

### 实际结果

- `/dev/watchdog` 和 `/dev/watchdog0` 存在；
- 内核配置 `CONFIG_WATCHDOG=y`、`CONFIG_WATCHDOG_NOWAYOUT is not set`、`CONFIG_WATCHDOG_SYSFS is not set`；
- dmesg：`imx2-wdt ... timeout 60 sec (nowayout=0)`；
- BusyBox 1.31.1 支持 `-F/-T/-t`；
- 服务 stop 后 PID 307 消失，等待 75 s 未重启；
- 前台 Ctrl+C 后只剩 `[watchdogd]`，uptime 1407.10 增长到 1482.56；
- 旧通用服务名 `S98watchdog` 改为 `S98imx6ull-industrial-camera-watchdog`；
- 后台启动时 PIDFILE 与 `pidof watchdog` 一致；
- 重启后 PID 294 自动运行，fd 3 指向 `/dev/watchdog0`；
- uptime 52.86 增长到 128.33，Watchdog 和相机服务均保持 running。

### 遇到的问题

1. sysfs 的 identity/state/timeout 等均为 `not_available`；
2. 前台测试前已经存在 `/sbin/watchdog` PID 307；
3. NFS 未挂载导致模板 `cmp` 返回 2；
4. 服务仍为旧通用名称 `S98watchdog`。

### 原因分析

1. 内核未启用 `CONFIG_WATCHDOG_SYSFS`，不是硬件不存在；
2. 旧服务已在开机时自动喂狗，不能再启动第二个实例；
3. `cmp` 的源路径不存在，不代表内容不同；
4. 模板曾被手工复制为旧名称，未使用最终产品命名。

### 修改方案

先通过旧服务接口安全停止，再进行前台验证；验证 `nowayout=0` 和 Ctrl+C 安全后，将脚本重命名为正式 S98 名称并只启动一个用户态 Watchdog。应用本身不直接操作 `/dev/watchdog0`。

### 最终结论

**前台安全、后台服务和开机自动启动全部通过，实机已验证。**

## 25. 测试过程中形成的真实工程修改

### 25.1 Makefile

改造前：默认工具链可能被 Ubuntu 环境中的短 `CROSS_COMPILE` 覆盖，`check-toolchain` 与并行编译关系不严谨。

改造后：默认使用已验证 Buildroot SDK 完整前缀；命令行仍可显式覆盖；使用 `command -v` 检查；编译等待检查完成；输出统一为 `build/bin/imx6ull-industrial-camera`。

### 25.2 CMakeLists.txt、manifest 和项目命名

Makefile 是唯一正式构建方式；CMakeLists 同步 project/target/output 名称。README、manifest、可执行文件、配置路径、服务和日志统一为工业终端定位。

### 25.3 LVGL 性能浮层

关闭 LVGL 自带屏幕性能浮层，不在界面右下角显示 FPS；应用后台 `[metric]` 和业务状态数据仍保留。

### 25.4 BusyBox `pgrep` 兼容

压力监控脚本从 `pgrep -P` 改为遍历 `/proc/[0-9]*/status` 并读取 `PPid`，`pidof` 只作为兜底。避免最小 BusyBox 缺命令和长进程名截断。

### 25.5 SysV stop/restart 残留进程修复

S99 新增按 `/proc/<pid>/exe` 精确查找正式安装应用的逻辑。停止 Supervisor 后清理残留应用，TERM 后等待，再对无响应进程 KILL；不误杀其他相机项目。

### 25.6 Supervisor 日志

Supervisor 自己执行：

```sh
exec >>"$LOGFILE" 2>&1
```

避免 BusyBox `start-stop-daemon -b` 让 stdout/stderr 留在 `/dev/null`。

### 25.7 Watchdog

使用一次后台化：`start-stop-daemon -b` 负责后台运行，BusyBox watchdog 保留 `-F`，使 PID 文件指向真正喂狗进程。板端服务统一为 `S98imx6ull-industrial-camera-watchdog`。

## 26. 最终部署状态

```text
S98imx6ull-industrial-camera-watchdog
  └─ /sbin/watchdog -F -T 60 -t 20 /dev/watchdog0

S99imx6ull-industrial-camera
  └─ imx6ull-industrial-camera-supervisor.sh
       └─ imx6ull-industrial-camera-launch-local.sh
            └─ /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera
```

恢复边界：

```text
摄像头故障 → 应用五态状态机、libudev、周期扫描恢复
应用退出   → Supervisor 延时拉起
系统卡死   → Hardware Watchdog 整板复位
```

第 19 项未执行，因此不能宣称三层恢复已经经过 24 h/72 h 联合压力验证。

## 27. 日常服务管理

### 27.1 查看状态

```sh
/etc/init.d/S98imx6ull-industrial-camera-watchdog status
/etc/init.d/S99imx6ull-industrial-camera status
tail -n 100 /var/log/imx6ull-industrial-camera.log
```

### 27.2 重启相机服务

```sh
/etc/init.d/S99imx6ull-industrial-camera restart
```

不要使用宽泛 `killall`。新版 S99 会清理本项目正式 `/opt` 路径的残留应用。

### 27.3 安全重启开发板

```sh
sync
reboot
```

## 28. 以后更新程序的标准流程

### 28.1 Windows 到 Ubuntu

完整同步 `camera_10`，包括 Makefile、deploy、配置和 docs。

### 28.2 Ubuntu 重新构建

```sh
cd /home/book/nfs_rootfs/imx6ull-industrial-camera
make clean
make -j4
file build/bin/imx6ull-industrial-camera
```

### 28.3 板端更新

```sh
/etc/init.d/S99imx6ull-industrial-camera stop

cp /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera \
  /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera.bak

cp /mnt/imx6ull-industrial-camera/build/bin/imx6ull-industrial-camera \
  /opt/imx6ull-industrial-camera/bin/

cp /mnt/imx6ull-industrial-camera/deploy/imx6ull-industrial-camera-launch-local.sh \
  /opt/imx6ull-industrial-camera/
cp /mnt/imx6ull-industrial-camera/deploy/imx6ull-industrial-camera-supervisor.sh \
  /opt/imx6ull-industrial-camera/
cp /mnt/imx6ull-industrial-camera/deploy/S99imx6ull-industrial-camera \
  /etc/init.d/

chmod +x /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera \
  /opt/imx6ull-industrial-camera/*.sh \
  /etc/init.d/S99imx6ull-industrial-camera

sync
/etc/init.d/S99imx6ull-industrial-camera start
```

配置文件经过现场调整时不要直接覆盖，先比较：

```sh
diff /etc/imx6ull-industrial-camera/camera.conf \
  /mnt/imx6ull-industrial-camera/deploy/camera.local.conf
```

## 29. 回滚方案

如果新程序启动失败：

```sh
/etc/init.d/S99imx6ull-industrial-camera stop

cp /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera.bak \
  /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera

chmod +x /opt/imx6ull-industrial-camera/bin/imx6ull-industrial-camera
sync
/etc/init.d/S99imx6ull-industrial-camera start
```

检查：

```sh
/etc/init.d/S99imx6ull-industrial-camera status
tail -n 100 /var/log/imx6ull-industrial-camera.log
```

## 30. 紧急停用 Watchdog

必须先停止正在运行的用户态喂狗进程，再移动启动脚本：

```sh
/etc/init.d/S98imx6ull-industrial-camera-watchdog stop

mv /etc/init.d/S98imx6ull-industrial-camera-watchdog \
  /root/S98imx6ull-industrial-camera-watchdog.disabled

sync
```

确认：

```sh
pidof watchdog
ps w | grep '[w]atchdog'
```

`[watchdogd]` 是内核线程，不表示用户态 `/sbin/watchdog` 仍在喂狗。不能只重命名脚本，因为已经运行的进程不会因此停止。

恢复服务：

```sh
mv /root/S98imx6ull-industrial-camera-watchdog.disabled \
  /etc/init.d/S98imx6ull-industrial-camera-watchdog
chmod 755 /etc/init.d/S98imx6ull-industrial-camera-watchdog
/etc/init.d/S98imx6ull-industrial-camera-watchdog start
```

## 31. 常见故障与学习结论

### 31.1 `C compiler not found`

先检查 `make info` 和 `command -v`，不要只反复执行 make。环境变量可以覆盖 Makefile 的 `?=`，这是交叉编译中常见的隐式输入。

### 31.2 `Permission denied`

文件存在不代表可执行。Windows/NFS 流程需要额外确认 Linux 执行位和 LF 换行。

### 31.3 `Device or resource busy`

优先查多实例和 `/proc/<pid>/exe`，不要先怀疑摄像头格式不支持。格式不支持常见错误与设备被占用不是同一个问题。

### 31.4 stop 后进程又出现

检查是否存在另一个 Supervisor、错误 PID 文件或孤儿应用。PID 文件只描述一个被管理进程，不等于系统里没有其他实例。

### 31.5 `/proc/$APP_PID/cmdline` 显示内核参数

当 `APP_PID` 为空时，路径会变成 `/proc//cmdline`，实际访问 `/proc/cmdline`。使用变量拼接 `/proc` 前必须验证变量非空且对应目录存在。

### 31.6 fd 显示 `/tmp` 而不是 `/var/log`

比较规范路径或 inode。Buildroot 的目录链接是部署事实，不是 Supervisor 自动改了日志目标。

### 31.7 Watchdog sysfs 属性不存在

先检查 `CONFIG_WATCHDOG_SYSFS`。属性缺失不等于硬件 Watchdog 不存在；设备节点、内核配置、dmesg 和实际 fd 更可靠。

### 31.8 蓝牙固件告警

`rtl8723b_config.bin` 加载失败与相机和 Watchdog 无关。本项目测试不能把无关内核告警误判为项目故障。

## 32. 可用于学习和面试的总结

本次部署的价值不只是“程序能运行”，而是完成了可追溯的工程闭环：

1. 将 Windows 编辑、Ubuntu Buildroot SDK 编译和 i.MX6ULL 板端部署分层；
2. 用 NFS 做开发验证，用 `/opt`、`/etc`、`/data` 做最终本地交付；
3. 通过 V4L2 日志区分格式问题、设备掉线和多实例资源争用；
4. 通过 Supervisor、SysV 和 Hardware Watchdog 建立三层恢复边界；
5. 用 PID、cmdline、fd、MD5、状态迁移和 uptime 形成证据链；
6. 对未执行的第 19 项保持诚实，不使用未经验证的长期性能数字。

最终可以准确表述为：项目已完成 i.MX6ULL Pro 本地部署、SysV 开机启动、应用级 Supervisor 恢复、摄像头异常恢复和 Hardware Watchdog 前后台安全验证；已保留后台性能统计和压力监控脚本，但尚未执行 24 h/72 h 长期压力测试。
