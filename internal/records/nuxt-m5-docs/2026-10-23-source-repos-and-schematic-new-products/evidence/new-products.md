# 12 个新品与发布校验（脱敏）

| SKU | 产品 | components / facts | 发布 |
| --- | --- | --- | --- |
| U226 | Chain MIC | 15 / 14 | ✅ |
| U227 | Chain Switch | 15 / 28 | ✅ |
| K159 | PaperDIY Assembly Kit | 41 / 42 | ✅ |
| K159-B | PaperDIY Complete Kit | 41 / 42 | ✅ |
| K162 | ToughC5 | 38 / 44 | ✅ |
| S021 | Stamp Timer Power2 | 20 / 32 | ✅ |
| U223 | Unit 8Servos2-Chain | 19 / 14 | ✅ |
| U222 | Unit 8Servos2-I2C | 20 / 14 | ✅ |
| U231 | Unit BMM350 | 19 / 13 | ✅ |
| U230 | Unit DoF10 | 19 / 16 | ✅ |
| U228 | Unit DoF6 | 10 / 10 | ✅ |
| U229 | Unit DoF9 | 10 / 10 | ✅ |

```text
facts 校验: valid=12 / invalid=0
仓库单元测试: 22 tests OK
```

## 知识库结果

```text
火山结构化: 12 个新增 -> 成功 12 / 失败 0
  OSS: temp/kb/20261023-152501/
ESP: 上传 12 / 未变化 3126 / 远端删除 0
  复跑: 上传 0 / 删除 0 / 未变化 3138
  索引: 2883 -> 2895 条；应用映射 628；排除缺映射 235（基线）
  远端 index.json 与本地逐字节一致
```

## 链接验证

```text
11 个新品 en 页面返回 200；Stamp Timer Power2 的 en 页面 404，改用已验证的 zh_CN 页面（200）
```
