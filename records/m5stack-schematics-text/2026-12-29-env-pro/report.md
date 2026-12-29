# Unit ENV-Pro 的 SDO 网络和总线地址

## 图纸复核

U169 的 BME688 U1 第 5 脚 SDO 右侧折线上接到第 6 脚 VDDIO 的实心结点。该网络为 +3.3V。图纸下方给出 SDO 为 1 对应 0x77，SDO 为 0 才是 0x76。对照产品、Arduino、ESPHome 三语资料和 M5Unit-ENV 的默认值及示例。核对源文档和输入字段后更新产品事实文件中的旧指纹，未修改全库清单。

## 可复测结果

将两版文档分别装入同一证据提取器，按[脚号和同段条件](evidence/replay.json)比对。第一版只改地址，pin_1 形式没有解析到管脚，十二项只有四项通过。将 reference 和 pin1 等参数放在同一行，并加入 J1 后共十六项通过。再与此前八个候选整合复测，结果一致。两次运行 python -m unittest discover -s tests 各 22 项通过。第二次生成未变化。[版本与指纹](evidence/version.json)保留其他待复核项计数。

未在实物执行 I²C 扫描或测量 SDO 电压。未更新在线索引。可撤回本次单一产品修订。
