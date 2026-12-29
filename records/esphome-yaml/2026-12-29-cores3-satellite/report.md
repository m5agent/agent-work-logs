# CoreS3 语音卫星配置升级与启动回放

## 原因和兼容性

在 ESPHome 中先执行 config 加载 CoreS3 的 factory YAML。旧组件源路径在主机和 Linux 虚拟机均被拒绝。只修正路径后，在保留旧音频声明的对照中，Xtensa 编译器仍报告两处丢失 const。直接改参数类型也未通过 ESPHome 校验。改用现行 AXP2101、AW9523B、AW88298 组件和原生播放动作，最低版本改为 2026.12.0。

## 复测

运行 esphome config 以及 esphome compile，目标为 examples/voice-assistant/cores3.factory.yaml。记录[组件版本、镜像与帧摘要](evidence/boot.json)。将 factory 文件用 FF 填充到 16 MiB，在无网络的 m5cores3 虚拟机启动。第 5、17 秒为启动画面，第 37、58 秒为 No Wi-Fi，画面尺寸 320×240。保留原有的配网超时设置，编译时仍有配网及依赖警告。未测现场电源、无线连接、语音及声学效果。依赖分支可能前移，重现请对照记录的版本。

候选版本 d01daf1b75e09253371069b8fb4532c9501d9616。回退时可恢复上述基线。未部署线上服务。
