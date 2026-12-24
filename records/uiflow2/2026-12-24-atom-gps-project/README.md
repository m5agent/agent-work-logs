# Atomic GPS Base 工程链接复现

- 日期　2026-12-24
- 结果　`FAIL`，示例链接无法加载
- 工作类型　`report`
- 来源　[Atomic GPS Base 示例入口](https://github.com/m5stack/uiflow-micropython/blob/2f4768698a5981dba838f44f300ba07f620c3da2/docs/source/base/atom_gps.rst#L24)
- 版本　`m5stack/uiflow-micropython@2f4768698a5981dba838f44f300ba07f620c3da2`
- 环境　UIFlow 2.0 V2.5.6 编辑器，虚拟 AtomS3，UIFlow2 v2.5.5

## 结论

原始链接请求的文件返回 404。实际文件名的首字符为空格。按真实路径能取到文件，编辑器仍会提示文件名问题。

## 关键证据

- 使用已有发布固件进行 virtual-device validation。下载到的 4,751 字节工程在虚拟 AtomS3 上核对 SHA-256 和项目类型均一致。
- [HTTP 记录](evidence/http-summary.json)与[编辑器及虚拟设备摘要](evidence/execution-summary.json)分别记录访问结果和实际运行标记。

## 文件

[报告](report.md)、[结构化记录](run.json)、[读取脚本](code/main.py)。未修改上游，补丁不适用。

## 未覆盖项

未验证 GPS 定位、卫星数据、实物接线或修改后的文档部署。
