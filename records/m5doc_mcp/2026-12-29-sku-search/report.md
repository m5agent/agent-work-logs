# 产品检索中的完整 SKU 和相同数字后缀

## 重现

使用公开 MCP 端点，依次调用 knowledge_search，filter_type 取 product，其他参数保持默认。读取 structuredContent.text 的前三项产品名。对照 [五次响应的摘要和标头](evidence/queries.json)。

两次 K162 的第一项分别为 Grove Converter，SKU 为 A162。其余两项的顺序有变化。加入 ToughC5 后产品名正确。再加入 PORT.RS485 pinmap 时能返回对应的接口表。单独查询 A162 也能返回正确产品。M12 只是词项出现，不能作为正确型号的判据。

## 限制

版本号指检查时的源代码基线，在线部署版本未知。未见上游排序前的候选，无法判断问题出在召回还是重排。没有改线上检索或索引。
