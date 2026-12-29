# 原理图清单与发布结果一致性

## 范围

以[清单与分支摘要](evidence/heads.json)中 21 个公开提交为范围，逐项检查每个提交已进入本地试合版本。首次汇总在清单和旧表格遇到冲突。保留各修订的产品条目并重算汇总，使用仓库生成脚本重建 CSV 和 XLSX。两种导出逐单元格对照 551 行，包含表头。工作树未提交到上游。

## 复测办法

在组合版本的项目根目录使用 Python 3 运行[核验程序](evidence/verify.py)，将 heads.json 放在程序旁。清单及导出物先核对文件摘要，复建工作簿产生的时间字段可能影响二进制摘要。逐条使用 output_filename 定位文件。按产品名直接拼接路径会漏掉含斜线的 Unit Mini TVOC/eCO2。对 550 个活动条目逐个比对事实文件的产品标识、状态、报告和两份正文的 SHA-256。产品标识和文件名无重号。另有两个历史事实文件在活动清单之外，分别对应旧版 Bottom2 和 StickC-Plus SE 预告页，未清除或计入。

以 python3 -B -m unittest discover -s tests 重跑。初次 Linux 环境缺 requests，两个模块未加载。加载 requests 2.34.2、urllib3 2.8.0、idna 3.20、certifi 2026.10.19、charset-normalizer 3.5.2 后 22 项通过。

这里只验证文件一致性。原理图解释、电气性能、物理装配和在线索引效果均不能据此判定。
