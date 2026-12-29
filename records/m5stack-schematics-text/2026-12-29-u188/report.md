# RollerCAN 控制器与收发器

图纸 930210237083c8f1754136113800c39b332c601db47644194b4ae6b8c4d5817c 中，U6 的 FDCAN_TX、FDCAN_RX 和 CAN_STB 通往 U8 SIT1044QTK/3。原组件条目误写为 RS-485。将原文和修订分别载入 SQLite，逐条核对 [32 段中的三个标记组](evidence/can.json)。重复生成无漂移，Roller485 和 RollerCAN-Lite 的摘要未变。独立及 14 个分支本地试合并后各通过 22 项测试。未验证实际总线和终端电阻。
