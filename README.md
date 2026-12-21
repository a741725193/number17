# numpad17 · ZMK 固件

`ZMK-number17` 分支适用于 **nRF52832 QFAA（512 KB Flash / 64 KB RAM）** 的 number17 数字键盘，采用 [DYA 版 ZMK](https://github.com/cormoran/zmk/tree/e5c9b6915b56801193e359dd9bad4a167ce0d1b8)。支持蓝牙改键、3 个蓝牙通道、6 层键位、EC11 旋钮和 128×32 竖装 OLED。

[下载构建产物](https://github.com/a741725193/number17/actions/workflows/build.yml?query=branch%3AZMK-number17) · [DYA Studio](https://studio.dya.cormoran.works/) · [默认键位](config/number17.keymap) · [原版 RMK 固件](https://github.com/a741725193/number17/tree/main)

此分支为试用版。CI 编译和自动检查不能代替实板测试。仓库中的 Rust 源码、Vial 说明及旧版手册保留作移植参考，ZMK 构建不使用它们。

## 首次刷写

1. 打开上方构建页面，选择分支为 `ZMK-number17` 的最近一次成功构建。登录 GitHub 后，下载 **Artifacts** 下的 `number17-zmk`，解压得到 `number17-zmk.hex`。
2. 确认芯片为 nRF52832 QFAA，先备份原固件和键位。使用 J-Link 通过 SWD 烧录 HEX，地址由文件指定。板上没有 USB 数据接口，也不使用 UF2 引导程序。
3. 从 RMK 首次迁移时，建议在完成备份后清除旧设置区（`0x70000–0x7EFFF`）。这会清除旧配对和改键记录。请保留最后一页 `0x7F000–0x7FFFF`。后续更新同一 ZMK 分支时，只擦写 HEX 涉及的应用页即可保留设置。
4. 重新上电，在主机蓝牙设置中移除旧的 `numpad17` 配对，再重新配对。左上角是 Fn 键。按住 Fn，再按 1、2、3 选择通道 0、1、2。

## 用 DYA Studio 改键

1. 先让操作系统通过蓝牙连接键盘。用支持 Web Bluetooth 的 Chrome 或 Edge 打开 [DYA Studio](https://studio.dya.cormoran.works/)。
2. **先按住左上角 Fn，再同时按顶排的 / 和 -**。在 Fn 层（L1）中，两键按下时间相差不超过 100 ms。顶部出现 `DYA` 表示已解锁。普通层不再为这两个键等待组合判定。
3. 选 Bluetooth，选择 `numpad17`。在 Keymap 页编辑键位和层，点击保存，重新连接检查。断开或长时间未操作后可能需要再次解锁。
4. 17 个键和旋钮按压共 18 个位置可编辑。预留的 L2–L5 默认为透明。旋转音量的方向和功能在 `sensor-bindings` 中设置。本分支未加入 DYA 运行时宏、组合键或旋转编辑扩展。

### 连接与延迟诊断

- 配对后等待 10 秒，再按住 Fn 查看连接参数。层号暂时换成实际 BLE 连接间隔（毫秒），电量暂时换成 `P` 和允许跳过的连接事件数。松开 Fn 恢复。比如 `7.50`、`P0` 表示 7.5 毫秒间隔、外设延迟参数为 0。这是蓝牙协商值，不是按键端到端延迟。
- 固件请求 7.5 ms、外设延迟 0。主机可以采用其他值。此配置侧重响应速度，空闲连接的功耗可能升高。对比测试时保持相同主机、防抖值和按键，先关闭 Studio 并在正常连接下测试数字键，再测空闲后的第一键。
- Studio 解锁时，键盘在广播中同时列出 Studio 和电池服务。浏览器应与已配对的主机在同一设备上。若没有出现键盘，检查系统连接、当前通道和浏览器蓝牙权限。刷写后如有旧的 GATT 服务缓存，可移除主机配对并用 Fn + Enter 清除对应的键盘通道，重新配对。此操作会删除当前通道的配对。
- 顶部依次可能显示 `DYA`（等待订阅）、`SUB`（已订阅）、`RPC`（收到请求数据）、`OK`（请求后收到蓝牙回包确认）、`ERR`（广播或传输报错）。快速变化的中间状态可能跳过。`OK` 仅代表有蓝牙确认，最终以网页能读取、修改、保存并回读键位为准。

如果想把三个调节功能移到其他位置，在行为列表中查找 `Debounce 1-25 ms`、`Sleep 1-9 h`、`OLED 1-90 min`。建议保留一个进入 Fn 层的按键。

## 默认按键

| 位置 | 普通按键 | 按住 Fn |
|---|---|---|
| /、*、- | 小键盘除、乘、减 | 上一曲、下一曲、播放或暂停 |
| 7、8、9、+ | 小键盘数字及加号 | NumLock、Tab、Delete、退格 |
| 4、5、6 | 小键盘数字 | 计算器、我的电脑、调防抖 |
| 1、2、3 | 小键盘数字 | 蓝牙通道 0、1、2 |
| Enter | 小键盘回车 | 清除当前通道的蓝牙配对 |
| 0、. | 小键盘零和小数点 | 调熄屏时间、调睡眠时间 |
| 旋钮 | 顺时针加音量，逆时针减音量，按下静音 | 同普通层 |

### 调节参数

| 组合 | 默认值 | 每按一次 |
|---|---|---|
| **Fn + 6** | 8 ms | 加 1 ms，25 ms 后回到 1 ms，按下和释放同时生效 |
| **Fn + .** | 1 小时 | 加 1 小时，9 小时后回到 1 小时 |
| **Fn + 0** | 10 分钟 | 1、10、20、30、40、50、60、70、80、90 分钟循环 |

OLED 反显新值约 1.5 秒。参数立即生效，最后一次调整约 1 秒后写入 Flash，建议等 2 秒再断电。熄屏和睡眠分别计时，先到睡眠时间时屏幕也会关闭。

### 屏幕和省电

- 顶部 `CONN` 表示已连接，`ADV` 表示广播，`OFF` 表示暂停广播，解锁期间优先显示 Studio 连接状态。当前通道反显，已配对通道有下划线。
- 下方依次显示层号、电量、睡眠时间、熄屏时间、防抖值。主机反馈 NumLock 开启时 `NLOCK` 反显。
- 仅熄屏时，按键或转动旋钮唤醒显示。未连接且空闲约 10 分钟后暂停广播，再次输入会请求恢复广播。
- 相较于 main 的软睡眠，这里使用 ZMK 原生 System OFF 深睡。矩阵按键唤醒后系统重新启动并回连，第一键可能仅用于唤醒。旋钮按压属于矩阵按键，单独旋转不作为深睡唤醒源。

## 硬件与开发

引脚与布局见 [number17.dts](boards/others/number17/number17.dts)。5×4 COL2ROW 矩阵中 (2,3) 是旋钮按压，(4,1) 是 2U 零，(4,0) 和 (4,3) 无开关。P0.09 和 P0.10 配置为 GPIO，P0.10 低电平接通屏幕电源。OLED 使用 P0.13 / P0.12，探测 0x3C 和 0x3D。电池采样为 P0.02，分压 806 kΩ + 2 MΩ。LED1 开机闪烁约 5 秒，LED2 和 RGB 数据保持低电平。

在具备 Zephyr SDK、west 和主机 C 编译器的 Linux 空目录下执行以下命令，也可以直接使用 [GitHub Actions](.github/workflows/build.yml)。

```sh
git clone --branch ZMK-number17 https://github.com/a741725193/number17.git number17
cp -r number17/config config
west init -l config
west update --fetch-opt=--filter=tree:0
west zephyr-export
sh number17/tests/run.sh
sh number17/build.sh
python3 number17/tests/verify.py number17-zmk.hex build/zephyr/.config
```

请通过 `build.sh` 构建。脚本对固定版本的 ZMK 临时应用 [广播控制补丁](patches/advertising.patch)，退出时反向应用，保留依赖源码的原始状态。运行时防抖通过链接器包装 ZMK 的 `zmk_debounce_update`，继续使用原积分算法。升级 ZMK 时需重新核对补丁、函数签名和测试。

### 实板验收

- 确认 18 个位置、旋钮方向和每格音量步进，测试主机 NumLock 反馈和电量。
- 依次切换三个通道，用 DYA 修改一个备用层键位，保存、断电并回读。
- 调整三项参数，确认屏幕反显、循环回绕、重启后保留数值。
- 设置 1 分钟熄屏，检查熄屏后首键。断开蓝牙并等待 10 分钟，检查广播暂停和按键恢复。等待设定的睡眠时间后，检查矩阵唤醒和回连。

## License

MIT OR Apache-2.0
