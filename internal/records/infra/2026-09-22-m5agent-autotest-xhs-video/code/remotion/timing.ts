// Scene boundaries in frames, derived from the narration audio timeline (30 fps, 1600 frames).
export const SCENE = {
  pre:      { from: 0,    to: 36   },
  hook:     { from: 36,   to: 131  },
  ask:      { from: 131,  to: 422  },
  matrix:   { from: 422,  to: 660  },
  flash:    { from: 660,  to: 827  },
  proof:    { from: 827,  to: 1032 },
  diagnose: { from: 1032, to: 1222 },
  restore:  { from: 1222, to: 1407 },
  punch:    { from: 1407, to: 1502 },
  outro:    { from: 1502, to: 1600 },
};

// Full narration sentences, shown as burned-in captions.
export const CAPTIONS: { from: number; to: number; text: string }[] = [
  { from: 36,   to: 131,  text: "一句话需求，全程无人值守。" },
  { from: 131,  to: 422,  text: "我说：测一下 StickS3 上，最新稳定版 IDF 和 M5GFX 有没有兼容问题。" },
  { from: 422,  to: 660,  text: "它自己拆解任务，先用官方 IDF 镜像跑了四组构建矩阵，全部通过。" },
  { from: 660,  to: 827,  text: "然后自己排队占用测试机位，把固件烧进实体 StickS3。" },
  { from: 827,  to: 1032, text: "串口里，它自己认出板型是 M5StickS3，屏幕和绘制全部正常。" },
  { from: 1032, to: 1222, text: "中途冒出一条看门狗告警，它没有放过，自己定位、自己隔离。" },
  { from: 1222, to: 1407, text: "最后把设备刷回原样，逐字节校验一致，连 Wi-Fi 配置都还在。" },
  { from: 1407, to: 1502, text: "从需求到验证，没有人插手。" },
];
