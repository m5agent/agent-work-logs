# 本地模拟器运行时同步报告

## 背景

用户在原有本地模拟器中需要选择并实际运行 Cardputer K132、PaperS3、PaperDIY 和 CoreMatrix。此前已恢复页面上的四款机型入口，但服务的设备规格和运行时配置仍需要分别确认。本次验收包括上传兼容固件、启动客体、读取实际画面及同会话输入反馈。

## 根因与改动范围

本地服务旧配置只提供原生工作台，未挂载浏览器 WASM；运行中的服务在启动时加载原生设备规格，旧 Xtensa QEMU 也未编译三款新增板型。代码提交 `1506de25bedd4c0ac77ad195ed159cea409e0287` 增加可选浏览器导出目录和 manifest SHA-256 参数，启动时校验声明的资产，再以同源方式提供页面和 API。将已发布版本的 Xtensa、C61、LittleFS 运行时按原发布规则导出，未在站点内打包固件。现有服务切换到已验证的原生 Xtensa 运行时并补齐三款参考固件缓存。

## 独立 Device Service 验证

使用提交 `04935b2f9ec5d4402742ea64ea8a98a47385a2ac`、Python 3.12、原生 Xtensa QEMU 和 ESP32-S3 ROM，在独立服务上串行创建三个会话。QEMU SHA-256 为 `d8f6b447ecd93eab02237d00296704f747da2d8908eb39b6e1c9e76159c755a5`。测试选择 `runtime=qemu` 和 `host-image`，每个客体使用独立虚拟 Flash。

通过 Device Service API 上传原始固件、导入合并镜像并创建会话。PaperDIY 单独上传 NVS fixture，作为会话级覆盖写入。应用启动后采集串口和输入前帧，发送按键或触摸，再采集对应输入后的帧。PaperS3 和 PaperDIY 还读取 ET047TC1 的扫描帧数和锁存行数。会话结束前请求并校验含串口、帧、QOM 和运行时清单的 ZIP，之后用 `purge=0&retain_flash=0` 停止会话。

| 机型和固件 | 画面与输入 | 同会话串口或控制器 |
| --- | --- | --- |
| Cardputer K132 Factory V0.9 | 240×135。A 键从启动提示切换到启动器，改变 27,808 个像素。 | `installed apps num: 9` |
| PaperS3 Factory V0.5 | 540×960。在 (113, 347) 长按 0.5 秒，蜂鸣器图标区域改变 607 个像素。 | `board_M5PaperS3`，ET047TC1 记录 379 次扫描、204,797 行。 |
| PaperDIY V1.0 源码构建及 NVS fixture | 540×960。A、B 分别按住并松开，各自区域改变 533 个像素并恢复，另一个按键区域未改变。 | `PaperDIY: Firmware version: V1.0`、`board_M5PaperDIY`、`Display ready: 540x960`，ET047TC1 记录 94 次扫描、51,573 行。 |

首个 Cardputer 用例创建了会话，但验证脚本引用的历史截图路径有误，导致用例提前结束。保留该次失败证据的 ZIP 哈希。更正截图路径后重新导入并执行，实际前后帧均与既有同固件截图的哈希一致。

全部会话在获取 ZIP 后进入 `stopped`，释放虚拟 Flash，保留历史。已检查独立服务退出且无残留的自有 QEMU 进程。固件、规范化镜像、帧和证据 ZIP 哈希见[脱敏摘要](evidence/native-device-service-summary.json)。

在同版隔离服务中使用全新状态目录和空白 Flash 缓存，用现有服务的默认烧录路径复验三款。三款均经 esp-emu/esptool 验证 Flash 并启动原生 QEMU，均取得实际帧，保存证据 ZIP 并停止会话、释放 Flash。Cardputer 和 PaperDIY 的输入后画面也匹配。PaperS3 首次触摸截图拍到电子纸刷新中的整块反转，该次只计烧录和启动通过。严格复验仍未取得预期的稳定触摸后图标，因此该路径只确认烧录、启动及初始画面。浏览器和先前原生直写镜像的触摸验证独立通过。见[默认烧录补验证据](evidence/native-cold-flash-summary.json)。

## 浏览器 WASM 验证

在隔离同源服务串行执行四次 Chrome 测试，每次从实际文件选择器加载对应合并 BIN。Cardputer 的 240×135 显示响应按键；PaperS3 的 540×960 画面响应 GT911 触摸，客体报告坐标 (270,399)；PaperDIY 的 540×960 画面响应按键；CoreMatrix 的 16×16 单色画面在输入后读到 12 个点亮像素。画面与 3D 模型纹理匹配。四次均正常退出，实际引擎及 pthread Worker 清理，未使用浏览器关闭代替正常退出。执行绑定见[浏览器验证摘要](evidence/browser-wasm-summary.json)。

## 现有本地服务上线与回读

先在隔离服务检查浏览器与原生 API 并存、既有板型无损，再对现有服务排空租约并以同一状态目录切换。Worker 代际从 13 到 14，保留全部 6 条会话历史；可创建的原生设备从 30 增加到 33，三款新增原生机型都可见参考固件。现有入口、会话控制台与观察页正常。同一正式本机入口逐款确认模型加载、浏览器运行可选且开始按钮可用；未在用户服务上新建测试会话。[上线回读](evidence/live-rollout-summary.json)含全量 Python 平台测试和验证器结果。

## 验收状态

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 独立原生验证复用既有 QEMU 构建，按哈希标识。 |
| flash | PASS | 三款机型通过镜像导入和独立虚拟 Flash 完成启动。 |
| transport | PASS | 同会话获取串口和帧，并发送实际按键或触摸。 |
| device_response | PASS | 三款机型各自读到客体串口标记和有效画面。 |
| data_behavior | PASS | 运行中输入改变对应帧区域，PaperDIY 松开后恢复。 |
| visual_or_physical | PASS | 三款机型的虚拟帧通过。物理行为为 `NOT RUN`。 |
| delivery | PASS | 浏览器四款固件执行通过；同版本正式本机页面和原生 API 回读通过。 |

## 验证边界

上述原生结果限于该 QEMU、ROM、固件和输入。PaperDIY 的启动依赖指定会话 NVS fixture。物理硬件、纸屏灰阶和光学效果、真机电气行为、全量外设矩阵为 `NOT RUN`。

证据为脱敏派生摘要。原始服务地址、机器路径、内部标识及完整日志未纳入记录。保留原始固件、帧、证据 ZIP 的字节摘要，以及 ZIP 的文件大小和采集时间。

## 风险与回滚

独立验证服务和三个客体已退出，验证过程使用可释放的会话 Flash。切换前核对监听进程、启动参数、租约与状态目录，旧运行时保留。回读未达到验收条件时可停止新进程并用原启动参数和环境重新启动旧模式；本次未触发回滚。开机自启未改动。
