# 赛博鱼缸（Pocket Tank 中文版）开发者手册

> 赛博鱼缸简体中文版与多生态扩展项目（v0.4.4）  
> 仓库地址：[https://github.com/goddesskiller/pocket-tank-zh](https://github.com/goddesskiller/pocket-tank-zh)  
> 在线网页刷机站：[https://goddesskiller.github.io/pocket-tank-zh/](https://goddesskiller.github.io/pocket-tank-zh/)  
> 在线中文用户手册：[https://goddesskiller.github.io/pocket-tank-zh/manual/](https://goddesskiller.github.io/pocket-tank-zh/manual/)

---

## 1. 项目概览与分支架构

本项目采用**单仓库、双版本 + A/B 共存**的发布架构，所有分支共享同一份底层存档格式（`save_t`）与 7.56 MB 端侧量化大模型（`model_q4.bin`）：

| 分支名称 | 定位 | 核心特性 | 本地工作目录 |
|---|---|---|---|
| `zh-vanilla` | **纯净原版汉化版**（默认） | 100% 原版养鱼与 AI 行为 + 全量中文点阵字库 + 中文 2 字昵称滚轮 + 家长防沉迷 + 机身 `切换A/B` | `pocket-tank/` |
| `exp/multi-tank` | **多缸生态实验版** | 在原版基础上扩展：6 大缸型全联动、3 款双层多孔活石、16 种海鱼/原生鱼、10 种可生长/剪枝珊瑚（2D 拖拽+物理贴石）、6 种特色小生物、水质监测维护、24h 自然光影、每日悬赏+设备升级+卖鱼市场、全场景精准音效 | `pocket-tank-marine/` |
| `main` | GitHub Pages 托管分支 | 与 `zh-vanilla` 保持一致，承载 `.github/workflows/installer.yml`、`installer/` 与在线手册部署 | `pocket-tank/` |

---

## 2. 硬件平台与 16 MB 闪存分区设计

### 2.1 支持的 4 款微雪 ESP32-S3 AMOLED 开发板

| 开发板型号 | 编译宏 | 分辨率 | 电池默认容量 | 音频硬件 |
|---|---|---|---|---|
| **2.16" 方屏版（主力推荐）** | `-DTANK_SQUARE` | `480×480` | 1000 mAh | I2S → ES8311 → NS4150B → 12mm 喇叭 |
| 1.8" 标准版 | *(默认无宏)* | `368×448` | 200 mAh | 同上 |
| 1.75" 圆屏挂件版 | `-DTANK_ROUND` | `466×466` | 500 mAh | 同上 |
| 2.06" 手表版 | `-DTANK_WATCH` | `410×502` | 400 mAh | 同上 |

> 所有开发板均基于 **ESP32-S3R8（双核 240 MHz + 8 MB Octal PSRAM + 16 MB Flash）**。

### 2.2 分区表与 A/B 双版本共存原理（`firmware/partitions.csv`）

```csv
# Name,     Type, SubType, Offset,   Size
nvs,        data, nvs,     0x9000,   0x6000    # 24 KB：核心存档、防沉迷、物种、珊瑚/水质（绝对禁止移动！）
phy_init,   data, phy,     0xf000,   0x1000
ota_0,      app,  ota_0,   0x10000,  0x280000  # 2.5 MB：槽位 A（A/B 共存时存放 zh-vanilla）
model,      data, 0x40,    0x290000, 0x800000  # 8.0 MB：两套系统共用的 1430 万参数端侧大模型
otadata,    data, ota,     0xA90000, 0x2000    # 8 KB：启动槽位指针（决定下次开机从 ota_0 还是 ota_1 启动）
ota_1,      app,  ota_1,   0xAA0000, 0x280000  # 2.5 MB：槽位 B（A/B 共存时存放 exp/multi-tank）
storage,    data, spiffs,  0xD20000, 0x2E0000  # 2.875 MB：多鱼缸置物架、访客图鉴、礼物记录
```

- **A/B 机身一键切换机制**：
  - 在 `common/advanced.c` / `common/render.c` 的「高级设置」底部新增 `切换A/B`（`ADV_ACT_SWITCH_AB`）；
  - `firmware/main/main.c` 收到该动作后，调用 `esp_ota_get_next_update_partition(NULL)` 获取另一槽位，先用 `esp_ota_get_partition_description(other, &desc)` 校验存在合法固件，再保存存档、调用 `esp_ota_set_boot_partition(other)` 并 `esp_restart()`，3 秒完成双系统无损互切。
- **闪存体积优化约束（关键！）**：
  - 单个 App 分区严格限制在 **2.5 MB（`0x280000`）** 内。
  - `firmware/sdkconfig.defaults` 必须保持 `CONFIG_COMPILER_OPTIMIZATION_SIZE=y`（`-Os`）、`CONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_SILENT=y` 与 `CONFIG_LOG_DEFAULT_LEVEL_WARN=y`，可比 `-O2` 节省约 **350～450 KB**。
  - **注意**：`tools/pt_boards.py` 打包时会校验固件二进制内是否存在 `PT-I2C-PATCHED-5.4.1` 标记，因此 `firmware/main/i2c_guard.c` 中必须用 `ESP_LOGW`（不可用 `ESP_LOGI`）输出该标记，防止被 `LOG_LEVEL_WARN` 优化剔除。

---

## 3. 代码目录与核心模块地图

```text
pocket-tank-marine/
├── common/                 # 平台无关共享层（ESP32-S3 固件与 PC 模拟器 100% 共用）
│   ├── tank.h / tank.c     # 鱼缸物理、小鱼 AI、16 种鱼预设(tank_apply_species)、海葵共生、洞穴躲藏
│   ├── reef.h / reef.c     # 多缸型(6种)、活石(3款)、珊瑚(10种生长/剪枝/吸附)、小生物(6种)、水质、24h光影、悬赏/设备/分级鱼价
│   ├── render.h / render.c # RGB565 矢量渲染引擎、商店/造景6页弹窗、鱼种特征绘制、24h光柱、全中文 UI
│   ├── setup.c             # 开缸引导、2页16种名贵鱼选择器、中文2字预设昵称滚轮
│   ├── progression.h / .c  # 沙币经济、成长阶段、繁育遗传、卖鱼估价溢价、save_t 持久化
│   ├── guard.h / guard.c   # 家长防沉迷（10分钟休眠、4位PIN、冷却、22:00-07:00夜间护眼）
│   ├── advanced.h / .c     # 隐藏高级设置（触控校准、电池容量、防沉迷入口、切换A/B）
│   ├── audio.h / audio.c   # 4 通道 16 kHz IMA-ADPCM/PCM 混音器（支持 pitch_q8 变调）
│   ├── tank_events.h       # 零耦合音效事件总线（tank_emit -> 平台音频端口）
│   └── cn_font.c           # 自动生成的 12×12 像素简体中文字库（勿手改，用工具生成）
├── firmware/               # ESP-IDF v5.4.1 硬件固件工程
│   ├── partitions.csv      # 16 MB 分区表
│   ├── sdkconfig.defaults  # 通用构建配置（含 -Os 体积优化）
│   ├── sdkconfig.{round,watch,square} # 各板型专属配置
│   └── main/main.c         # 硬件主循环、触控/按键/睡眠、商店事件路由、A/B 切换与实时时钟同步
├── sim/                    # Windows/Linux/macOS SDL3 PC 模拟器 + 自动化测试套件
│   ├── Makefile            # make -j4 SQUARE=1 生成 fishsim-square.exe
│   └── main.c              # 桌面交互、快捷键、--selftest-* 自动化测试与截图导出
├── installer/              # ESP Web Tools 浏览器一键刷机站 + 中文用户手册
│   ├── index.html          # 双版本 + A/B 双版本共存刷机页
│   └── manual/index.html   # 在线中文用户手册
└── tools/
    ├── gen_cn_font.py      # 扫描源码中文字符并自动生成 common/cn_font.c
    ├── make_installer.py   # 组装单版本与 --slot-b-build A/B 共存刷机清单
    └── pt_boards.py        # 校验镜像板型与 I2C 补丁标记
```

---

## 4. 简体中文字库生成流水线

由于 ESP32-S3 闪存紧张，本项目不打包完整 GB2312（>250 KB），而是采用**按需提取点阵字库**方案：

1. **修改任何中文文案后，务必运行**：
   ```bash
   python tools/gen_cn_font.py
   ```
2. **工作原理**：脚本自动扫描 `common/*.c` 与 `common/*.h` 中的所有 UTF-8 中文字符，使用系统黑体/点阵渲染为 `12×12` 1-bit 位图，按 Unicode 码点升序生成 `common/cn_font.c`（当前约 1,008 字，仅占约 **59 KB Flash**）。
3. **渲染调用**：`render.c` 的 `draw_text()` 自动识别 UTF-8 多字节汉字并二分查找 `CN_GLYPHS[]`，与原版 5×7 ASCII 像素字体无缝混排。

---

## 5. 存档兼容铁律与 NVS 扩展规范

### 5.1 绝不破坏 `save_t`
原版 `save_t` 带有编译期布局锁（`SAVE LAYOUT LOCK`），并由 `--selftest-saves` 验证历史 20 份存档（407 次加载）。**所有新增功能严禁修改 `save_t` 结构体**，一律通过 `persist_port_blob_load / save` 存入独立 NVS 命名键：

| NVS Blob Key | 所在文件 | 当前版本 | 存储内容 | 体积 |
|---|---|---|---|---|
| `"guard"` | `common/guard.c` | v1 | 防沉迷开关、4 位 PIN 哈希、累计亮屏秒数、夜间护眼 | ~48 B |
| `"fsp"` | `common/progression.c` | v1 | 每条鱼的 `uid → species` 映射表（支持 16 种名贵鱼跨重启保留） | 520 B |
| `"reef"` | `common/reef.c` | **v7** | 缸型、活石、造浪、蓝灯、10 珊瑚位置/配色/成长%、6 小生物、水温/比重/pH/NO3/硝化菌、ATO/蛋分、增色粮、每日悬赏与砗磲珍珠 | ~130 B |

### 5.2 Blob 向后兼容演进规则
每次给 `reef_blob_t` 增加新字段时：
1. **只能追加在结构体末尾**，绝不改动已有字段的类型或顺序；
2. 递增 `REEF_BLOB_VER`；
3. 在 `reef_load()` 中按 `if (b.ver >= N && got >= offset)` 分段读取，保证老版本存档无缝平滑升级。

---

## 6. 常见扩展开发指南（含避坑清单）

### 6.1 如何新增一种鱼
1. `common/tank.h`：在 `FISH_SP_*` 枚举末尾（`FISH_SP_N` 之前）添加新枚举；
2. `common/tank.c`：在 `SPECIES_NAMES[]` 添加中文名，并在 `tank_apply_species()` 中配置颜色、鱼鳍与体型（**注意**：`tank_set_body()` 接收的是**像素长度** `BODY_LEN[shape] * ratio`，不是 `1.0f`！）；
3. `common/reef.c`：在 `reef_allows_species()` 中设定适配缸型，并在 `reef_species_price()` 中设定分级价格；
4. `common/render.c`：在 `draw_fish_core()` 中绘制专属鱼鳍与斑纹（**严重避坑**：`draw_fish_core()` 内部 `TX`/`TY` 宏依赖外层 `float sp = sinf(p)`，**绝对禁止把局部变量命名为 `sp`**，请使用 `msp`！）；
5. 运行 `python tools/gen_cn_font.py` 更新字库。

### 6.2 如何新增一种珊瑚或小生物
- **珊瑚**：在 `reef.h` 扩展 `REEF_KIND_N`，在 `reef.c` 补充 `REEF_INFO[]`，在 `render.c` 的 `draw_reef_coral()` 添加矢量绘制。所有珊瑚坐标统一由 `reef_snap_y()` 强制吸附到 `reef_rock_ledge_y()`（活石平台）或 `TANK_BOT - 12`（沙底），**绝不允许浮空**。
- **小生物**：在 `reef.h` 扩展 `MCRIT_*`，在 `reef.c` 补充 `MCRIT_INFO[]`、缸型过滤规则 `reef_allows_critter()` 与净水加成，在 `render.c` 的 `draw_mcrit_one()` / `draw_mcrit_all()` 添加动画绘制。

### 6.3 音效开发（`common/audio.c` + `common/tank_events.h`）
- 本项目使用 16 kHz 单声道混音器，内置 20 段 ADPCM 音效（`SND_TAP`..`SND_PLOP`），支持通过 `pitch_q8` 实时变调（`256` = 原速，`>256` 变高更清脆，`<256` 变低更浑厚）。
- **推荐做法**：逻辑层（`reef.c` / `guard.c` / `render.c`）调用 `tank_emit(TEV_*, -1)`；商店购买/奖励等带自定义音调的场景在 `firmware/main/main.c`（`audio_port_play`）与 `sim/main.c`（`snd`）中对应处理。

### 6.4 性能红线（ESP32-S3 480×480 AMOLED 60fps）
- **严禁全屏逐像素 alpha 混合循环**，所有光影、水雾、珊瑚与鱼均须采用局部矢量多边形/椭圆（`fill_poly_a` / `fill_ellipse`）；
- **严禁渲染循环内动态 `malloc`**；
- 所有 `snprintf` 缓冲区必须留足余量，确保 4 款主板全部通过 `-Werror=format-truncation`。

---

## 7. 本地编译、自动化测试与云端发布

### 7.1 Windows 本地编译 PC 模拟器（MSYS2 UCRT64）
```bash
# 1. 更新中文字库（修改中文文案后必跑）
python tools/gen_cn_font.py

# 2. 编译 2.16" 方屏模拟器（在 MSYS2 UCRT64 终端执行）
cd sim && make -j4 SQUARE=1

# 3. 4 板 -Werror=format-truncation 严格预检（防止云端 ESP-IDF CI 报错）
for FLAG in "" "-DTANK_ROUND" "-DTANK_WATCH" "-DTANK_SQUARE"; do
  for SRC in common/reef.c common/tank.c common/setup.c common/render.c common/progression.c common/advanced.c; do
    gcc -c -O2 -Wall -Wextra -Werror=format-truncation -Icommon $FLAG "$SRC" -o /tmp/chk.o
  done
done
```

### 7.2 必跑的 5 项自动化自测
```bash
cd sim
./fishsim-square.exe --selftest-marine ../preview_shots  # 16鱼+10珊瑚+6小生物+水质+悬赏+装备+卖鱼+持久化+导出预览图
./fishsim-square.exe --selftest-cn                       # 中文字库完整性、UTF-8宽度、昵称滚轮与存档重载
./fishsim-square.exe --selftest-guard                    # 防沉迷10m休眠、4位PIN、防绕过冷却、夜间护眼
./fishsim-square.exe --selftest-saves                    # 20份历史存档407次加载兼容回归测试
./fishsim-square.exe --selftest-genes                    # 20,000次遗传变异统计校验
```

### 7.3 GitHub Actions 自动编译与部署（`.github/workflows/installer.yml`）
推送 `zh-vanilla`、`main` 或 `exp/multi-tank` 任一分支时，CI 自动执行：
1. 并行编译 **8 份 ESP-IDF v5.4.1 签名固件**（`zh-vanilla` × 4 板 + `exp/multi-tank` × 4 板）；
2. 运行 `tools/make_installer.py` 自动组装 **3 套在线刷机清单**（共 12 份 manifest）：
   - 根目录 `installer/dist/` → `zh-vanilla`（纯净原版汉化版）
   - `installer/dist/exp/` → `exp/multi-tank`（多缸生态实验版）
   - `installer/dist/dual/` → **⚡ A/B 双版本共存**（通过 `--slot-b-build` 将 `zh-vanilla` 写入 `0x10000`、`exp/multi-tank` 写入 `0xAA0000`）
3. 拷贝 `installer/manual/` 并自动发布到 GitHub Pages。

### 7.4 烧录固件到开发板

#### 方式 A · 浏览器在线一键烧录（推荐，无需本地装 ESP-IDF）
1. 用**支持数据传输的 USB-C 线**将微雪 ESP32-S3 开发板连接到电脑（如串口未识别，按住 `BOOT` 键再插线进入下载模式）；
2. 用电脑版 **Chrome / Edge** 打开在线刷机站：[https://goddesskiller.github.io/pocket-tank-zh/](https://goddesskiller.github.io/pocket-tank-zh/)；
3. **第一步**：选择你的开发板型号（主力推荐 **2.16 寸方屏版**）；
4. **第二步**：选择要烧录的版本：
   - **纯净原版汉化（zh-vanilla）**：单独刷入 `ota_0`；
   - **多缸生态实验版（exp/multi-tank）**：单独刷入 `ota_0`；
   - **⚡ A/B 双版本共存（机身一键切换）**：同时把 `zh-vanilla` 写入 `ota_0 (0x10000)`、把 `exp/multi-tank` 写入 `ota_1 (0xAA0000)`，刷完后可在开发板「设置 → 长按 BOOT 5 秒 + 轻触 → 高级设置 → 切换A/B」3 秒无损互切；
5. 点击红色 **「一键安装」** 按钮，在弹窗中选择 `USB JTAG/serial debug unit`，等待 1～2 分钟自动完成烧录（默认保留 NVS 鱼缸存档；如需彻底清空可点下方「清空芯片并全新安装」并勾选 *Erase device*）。

#### 方式 B · 本地 ESP-IDF v5.4.1 命令行编译与烧录（供二开调试）
```bash
# 以 2.16 寸方屏版为例（其他板型替换为 round / watch，1.8 寸不加额外配置）
cd firmware
idf.py -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.square" set-target esp32s3
idf.py -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.square" build

# 烧录固件并打开串口监视器（将 COMx 替换为实际端口）
idf.py -p COMx flash monitor
```
> **注意**：首次在全新空白板子上用命令行烧录时，还需将 7.56 MB 端侧大模型 `model_q4.bin` 烧录到 `model` 分区偏移 `0x290000`：
> ```bash
> esptool.py --chip esp32s3 -p COMx -b 921600 write_flash 0x290000 firmware/model_q4.bin
> ```
