# BananaOS 上的 armhf（32 位）兼容根方案

让 32 位 ARM 程序（标记 `PORT_32BIT="Y"` 的移植，如 God of War Collection）跑在**纯 64 位**的 BananaOS 上。
只读固件不动，所有东西放在 `/data`。已在 RG DS Plus 的 0.5.3.4 / 0.5.3.6 上跑通战神 1+2。

## 一、为什么需要它

BananaOS 是 64 位系统，缺三样东西：

1. `/lib/ld-linux-armhf.so.3` —— 32 位动态加载器（没有它，32 位 ELF 直接 `cannot execute: required file not found`）
2. armhf 运行库 —— EGL / GLESv2 / SDL2 / ALSA / libstdc++ 等的 32 位版本
3. 32 位 Mesa 的 `dri/panfrost_dri.so` —— Mali-G52 的开源驱动

本方案用 **chroot 兼容根** 把这三层补齐，不修改系统分区。

## 二、组件说明

```
scripts/
  mkroot.sh          建立 /data/a32root（64 位库 + 32 位库 + bind mount）
  bindusr.sh         把 /usr/lib 条目逐个 bind 进根，但跳过 arm-linux-gnueabihf
  launch.sh          启动器：准备显示/声音 → chroot → 跑目标程序 → 清理
  asound.conf        ALSA：指向功放 card 1，48k/S16/立体声，走 dmix
  50_mesa.json       GLVND ICD：让 libEGL 找到 libEGL_mesa.so.0
src/
  a32kms.c           LD_PRELOAD 中间层：让 SDL 的 KMSDRM 挑指定 DSI 屏
lib/
  ld-linux-armhf.so.3  32 位加载器
  a32kms.so            编译好的选屏中间层
  libnxpm.so.0.3.2     战神包内工具的兼容替代（按需）
tools/
  eglinfo           32 位 EGL 信息工具（验证 Mesa/panfrost 是否生效）
```

**32 位运行库本体（`arm-linux-gnueabihf/`，约 390 MB / 489 文件）不在这个包里**——见第五节获取方式。

## 三、工作原理（关键点）

### 3.1 兼容根结构

`/data/a32root` 是一个目录树：

- `/lib` 和 `/lib64`：从 64 位系统的 `/lib/*` 拷贝（`cp -aL`），再加 32 位加载器
- `/usr/bin` `/usr/share` `/etc` 等：**bind mount** 宿主机对应目录
- `/usr/lib/arm-linux-gnueabihf`：**单独 bind** 到 `/data/a32/lib/arm-linux-gnueabihf`
- `/usr/lib/*` 其他条目：由 `bindusr.sh` 逐个 bind，**跳过 arm-linux-gnueabihf**

> ⚠️ **最重要的坑**：不能把整个 `/usr/lib` 一起 bind 进去。那样 32 位 Mesa 的
> `arm-linux-gnueabihf/dri/` 会被 64 位的覆盖，导致退回 llvmpipe 软渲染（帧率暴跌）。
> 必须逐条 bind，且 32 位库最后单独挂。

### 3.2 安全设计（针对一次误删事故）

`mkroot.sh` 重建根时：

1. 先把旧根 `mv` 成 `.stale`，再删 —— 只要根里还有任何挂载，`mv` 会因 `EBUSY` 失败，**不可能顺着挂载点删到 `/data` 里去**
2. 只 bind `/data/roms` 和 `/data/a32`，**绝不整体 bind `/data`**

重建前会循环卸载所有 `$R/` 下的挂载点，超过 80 次仍卸不净就放弃。

### 3.3 显示：强制单屏

`launch.sh` 里 `screen_only_top()` 把底屏 `DSI-1` 设成 `disconnected`，让 SDL 只枚举到顶屏 `DSI-2`；
退出时 `screen_restore()` 恢复。这是双屏机跑单屏移植的办法（Y1 那种单屏机不需要这步）。

`a32kms.c` 是备选的 LD_PRELOAD 方案：劫持 `drmModeGetResources()`，把指定 DSI 连接器换到数组首位。
但实测它是个**坑**——见第七节。

### 3.4 声音

`asound.conf` 指向功放所在的声卡（DSP 上是 `card 1`），48 kHz / S16 / 立体声，经 `dmix` 允许多个客户端。
`alsa-base.conf` 是去掉 `/etc/asound.conf` 钩子的系统 alsa.conf 副本，避免加载 64 位的 `banana_eq` 插件
（会报 `wrong ELF class`）。

## 四、部署

```bash
# 1. 放工具（假设 32 位库已经在 /data/a32/lib/arm-linux-gnueabihf）
mkdir -p /data/a32/{lib,src,tools,glvnd}
cp ld-linux-armhf.so.3 a32kms.so libnxpm.so.0.3.2 /data/a32/lib/
cp mkroot.sh bindusr.sh launch.sh asound.conf /data/a32/
cp 50_mesa.json /data/a32/glvnd/
cp a32kms.c /data/a32/src/

# 2. 建兼容根
sh /data/a32/mkroot.sh
# 输出 "root ready" 即成功

# 3. 验证 32 位环境
chroot /data/a32root /data/a32/tools/eglinfo
# 应看到 EGL_MESA_platform_gbm / panfrost，而不是 llvmpipe/swrast

# 4. 启动目标程序
sh /data/a32/launch.sh
```

`launch.sh` 里的最后一行是启动战神的：
```
cd /data/roms/ports; exec sh /data/roms/ports/gow-collection-vita/start-inner.sh
```
换别的 32 位程序就改这行。环境变量已经设好：
`SDL_VIDEODRIVER=kmsdrm` / `SDL_KMSDRM_REQUIRE_DRM_MASTER=0` / `SDL_AUDIODRIVER=alsa` /
`__EGL_VENDOR_LIBRARY_FILENAMES=/data/a32/glvnd/50_mesa.json` / `ALSA_CONFIG_PATH=/data/a32/asound.conf`。

## 五、32 位运行库从哪来

从 Ubuntu 24.04 armhf rootfs 取（这套库就是这么来的）：

```bash
# 在掌机的 chroot 里（/data/build/mnt 是 Ubuntu arm64 chroot）
mkdir -p /data/ubuntu-armhf
curl -L -o armhf.tar.gz <ubuntu-base-24.04-armhf.tar.gz>
tar xf armhf.tar.gz -C /data/ubuntu-armhf
apt-get install -y --arch=armhf \
  libegl1 libgles2 libgl1 libglvnd0 libsdl2-2.0-0 \
  libasound2 libstdc++6 libdrm2 mesa-libgallium
cp -aL /data/ubuntu-armhf/usr/lib/arm-linux-gnueabihf /data/a32/lib/
cp -aL /data/ubuntu-armhf/lib/ld-linux-armhf.so.3 /data/a32/lib/
```

关键是要装到 **Mesa 25.x**（包里是 `libgallium-25.2.8-0ubuntu0.24.04.4.so`）才有 Panfrost 支持。
`libEGL_mesa.so.0` 和 `dri/panfrost_dri.so` 必须在位。

## 六、移植包本身还要打补丁

兼容根只解决"能跑起来"。God of War Collection 还有自己的两道校验，必须另外打
（补丁在 `gow-patch-reusable.zip` 的 `patch-port.py`）：

1. 内嵌 GPU 白名单只认 Mali-G31/Mali-450 的受信哈希 → 换成 32 位 Mesa `libGLESv2.so.2` 的真实 SHA-256
2. 把 `gow_half_provider::matches` / `g31_family` 改成 `mov r0,#1; bx lr` 直接放行
3. 重算 ELF 哈希同步到 `nxrun.plan` 的 `application-sha256`（漏了会 status=80 黑屏 20 秒）

## 七、踩坑记录

- **`a32kms.so` 是元凶**：早期用它选屏，实测左右摇杆数据串扰到 `ABS_RX/RY`，
  游戏里表现为"双重摇杆"。根因是这颗机器只有一颗摇杆，而 a32kms 改了 KMS 枚举顺序后
  SDL 把同一颗杆的轴映射成了两路。**最终方案不用 a32kms，直接在 `launch.sh` 里把底屏设 disconnected。**
  这个 `.so` 只作为历史保留，别 LD_PRELOAD 它。
- **chroot 里 `/usr/lib` 不能整体 bind** —— 见 3.1。
- **exFAT 不支持 symlink/chmod** —— 所有文件放 `/data`（exFAT），但兼容根内部用 bind mount 绕开。
- **DRM 主控权**：SSH 里测不了，UI 会被 init 的 `respawn` 立刻拉起来抢着 master。
  实际要从菜单启动端口，或先停 `/etc/inittab` 的 respawn。
- **存储**：战神本体 3.2G + 准备阶段要 12G 空闲（`prepare-space=12000000000`），
  4G eMMC 的机器（如 YooBox Y1）放不下，这是硬伤。

## 八、在 Y1 上能不能用

Cortex-A53 支持 AArch32，所以**理论上**这套兼容根的思路通用。但要先确认三件事：

1. Y1 的系统是 Linux 还是安卓？安卓的话整套 chroot 路线作废
2. 内核有没有编进 32 位兼容（`CONFIG_ARM64_COMPAT`）？试跑一个 armhf 二进制就知道
3. 有没有 ≥16G 的存储放本体和准备空间？

三点全过，把 `patch-port.py` 的路径常量和 ELF 偏移按 Y1 上的包改好，其余照搬即可。
