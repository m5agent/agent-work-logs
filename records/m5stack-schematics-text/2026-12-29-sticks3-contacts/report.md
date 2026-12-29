# StickS3 接口编号及显示方向

## 连线

K150 V0.6 第 2、4 页。CN2 的 2 脚经折线接 5V_VBUS，3 脚接 BOOT_OUT。右列图形符号从 16 排到 9。不要直接套用产品表的行号。J3 按脚号对应 GND、GROVE_5V、GROVE_G9、GROVE_G10。TVS1 对应 G10，TVS2 对应 G9。删除原描述中无图纸依据的 TVS3。首次校验遇到源指纹不匹配。核对四张源图片和换行差异后同步事实文件指纹，未改源清单。两次生成后第二次无变化。[发布结果](evidence/render.json)保留其余待核条目。

## 复测

隔离装入前后两版文档，逐条执行 [20 组查询](evidence/search.json)，同时要求 CN2 的 17 脚及 J3 的 5 脚不返回值。逐针结果与整合八份修订的工作树一致。两次运行 python -m unittest discover -s tests 各 22 项通过。

三语 Nuxt 产品页经 Chrome 和 Linux 虚拟机[核对](evidence/pages.json)。[虚拟设备](evidence/display.json)执行 M5.Lcd.setRotation 从 0 到 3，宽高依次为 135×240、240×135、135×240、240×135。逻辑左上、右上、左下绘红绿蓝色块，白色块为 36 至 144 像素。按帧缓冲左上起顺时针看四角，得到 RG_B、BRG_、_BRG、G_BR。首次检查捕获绘制中的一帧，增加白块标识后要求每档至少两个稳定样本。绿块同时要求成功导入 bluetooth 并找到 BLE。

未测实物安装方向、导通、无线、供电或按键电平。未刷新索引。可分别回退描述和页面。
