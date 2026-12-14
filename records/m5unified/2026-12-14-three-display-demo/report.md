# 三种显示形态的启动与画面核对

## 目标与发现

验证同一套绘图程序能否根据目标板选择点阵、竖屏和圆屏布局。首轮三次串口启动检查通过，但相机观察发现竖屏倒置、点阵朝向不合适，颜色也需调整。原因在于设备安装方向与默认显示旋转不同，单看启动标记会漏掉视觉问题。第二轮按安装方向更改旋转、调整配色，并分别用相机和串口确认。首轮固件的哈希和结果保留在 [summary.json](evidence/summary.json) 的 revision 1，最终为 revision 2。

## 重建

使用 Arduino CLI 1.6.0、m5stack:esp32 3.3.10-a、M5Unified 0.2.22、M5GFX 0.2.30。在本目录执行下面的 Bash 命令。M5UNIFIED 和 M5GFX 各指向对应版本的库目录，OUT 设为新的构建输出目录。StickS3、StopWatch 实测使用的源码早于最后增加的点阵旋转行，构建时仅对这两款板去掉该行。三个实际输入源码的 SHA256 均见证据中的 `sketch_sha256`。

```bash
set -eu
for b in corematrix sticks3 stopwatch; do
  p=opi
  dest="$OUT/$b"
  mkdir -p "$dest/OpenDay"
  if [ "$b" = corematrix ]; then
    p=enabled
    cp code/OpenDay/OpenDay.ino "$dest/OpenDay/"
  else
    sed '/if(W==16)M5.Display.setRotation(0);/d' code/OpenDay/OpenDay.ino > "$dest/OpenDay/OpenDay.ino"
  fi
  arduino-cli compile -j 6 --library "$M5UNIFIED" --library "$M5GFX" \
    --fqbn "m5stack:esp32:m5stack_${b}:CDCOnBoot=default,PSRAM=$p" \
    --build-path "$dest/build" "$dest/OpenDay"
  python3 - "$dest" <<'END'
from pathlib import Path
import sys, hashlib
d = Path(sys.argv[1])
image = (d / "build/OpenDay.ino.merged.bin").read_bytes()
app = (d / "build/OpenDay.ino.bin").read_bytes()
end = 0x10000 + len(app)
assert image[0x10000:end] == app and set(image[end:]) == {255}
data = image[:end]
(d / "merged.bin").write_bytes(data)
print(hashlib.sha256(data).hexdigest())
END
done
```

只移除本次分区布局中应用之后的完整填充区。构建时间、路径和工具链可能改变镜像哈希。用上述命令另建目录复编，三份源码 SHA256 与记录相符，镜像大小相同，二进制哈希不同。复编文件仅用于验证构建流程，未烧录或运行，记录在 `rebuild_compile_only`。以下为实际执行的输入。

| 目标板 | 字节 | 合并镜像 SHA256 | 写入耗时 ms |
| --- | ---: | --- | ---: |
| CoreMatrix | 506272 | `d5216aa53e8f5eeb273f69714c15e3d56fd71386df56366365f11feedc81229d` | 9751 |
| StickS3 | 615104 | `457e3aa17f1fcb9952ab8bd04c33efdfec65276e1e90327d4ec2257621cd3cbe` | 11448 |
| StopWatch | 615152 | `5dc73ada1b7bb2b895adf1701a26122c6511268beeadcd879226a999115b0919` | 11343 |

## hardware validation

在与 FQBN 一致的测试板上，从地址 0 写入对应合并镜像并重启。操作会覆盖原有程序。控制器接到的波特率请求为 1500000，三次最终写入结果均返回 115200，以设备报告为准。以 115200 读取串口，20 秒内匹配相应型号的 `OPEN_DAY_READY model=`，比较后续帧号，再进行两次拍照。三次均成功，未见配置错误标记。早期约 2.5 秒一次，随后约 30 秒一次。写入记录中的哈希核对传输文件，未进行整片 Flash 回读。

## virtual-device validation

分别上传以上合并镜像，指定表中对应的 `device_id`、`kind=merged`，创建 600 秒有效期的原生 esp32sim 会话。模拟器 SHA256 为 `e042ad4eda10a0ade042a3c0992fd8022839547e750f9965f38896c4dcc3b449`，使用各板默认显示控制器和 8 MiB PSRAM，外部网络关闭。读取串口并间隔约两秒取两帧，然后获取证据包，以 `purge=0` 结束会话。输入 SHA256、归一化 Flash SHA256、控制器、串口标记、帧哈希及证据包摘要均在 [证据](evidence/summary.json) 的 virtual 数组中。

## 风险与回退

演示仅覆盖板型检查、显示初始化、绘图和串口进度。StopWatch 应用报告 468×468，模拟输出为 466×466，未核对像素级等价性。屏幕朝向取决于安装方式。更换用途时应重新写入各自板型已确认的目标固件。本次未更改上游库。
