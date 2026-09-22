import React from "react";
import {
  AbsoluteFill,
  Audio,
  Img,
  Sequence,
  interpolate,
  spring,
  staticFile,
  useCurrentFrame,
  useVideoConfig,
} from "remotion";
import { C, CN, MONO } from "./theme";
import { CAPTIONS, SCENE } from "./timing";

const clamp = { extrapolateLeft: "clamp", extrapolateRight: "clamp" } as const;

const useIn = (delay = 0, damping = 20) => {
  const frame = useCurrentFrame();
  const { fps } = useVideoConfig();
  return spring({
    frame: frame - delay,
    fps,
    config: { damping, mass: 0.85, stiffness: 110 },
  });
};

const Rise: React.FC<{
  delay?: number;
  y?: number;
  style?: React.CSSProperties;
  children: React.ReactNode;
}> = ({ delay = 0, y = 46, style, children }) => {
  const p = useIn(delay);
  return (
    <div
      style={{
        transform: `translateY(${(1 - p) * y}px)`,
        opacity: p,
        ...style,
      }}
    >
      {children}
    </div>
  );
};

const Bg: React.FC = () => {
  const frame = useCurrentFrame();
  const d = Math.sin(frame / 110) * 80;
  return (
    <AbsoluteFill style={{ backgroundColor: C.bg }}>
      <AbsoluteFill
        style={{
          background: `radial-gradient(1300px 900px at ${48 + d / 22}% 6%, rgba(255,106,43,0.16) 0%, rgba(8,10,14,0) 62%), radial-gradient(1000px 800px at 92% 96%, rgba(66,199,255,0.11) 0%, rgba(8,10,14,0) 62%)`,
        }}
      />
      <AbsoluteFill
        style={{
          backgroundImage: `linear-gradient(${C.line} 1px, transparent 1px), linear-gradient(90deg, ${C.line} 1px, transparent 1px)`,
          backgroundSize: "90px 90px",
          opacity: 0.3,
        }}
      />
      <AbsoluteFill
        style={{
          background:
            "linear-gradient(180deg, rgba(8,10,14,0) 48%, rgba(8,10,14,0.92) 100%)",
        }}
      />
    </AbsoluteFill>
  );
};

const Header: React.FC<{ label: string; accent?: string }> = ({
  label,
  accent = C.orange,
}) => (
  <div
    style={{
      position: "absolute",
      top: 92,
      left: 84,
      right: 84,
      display: "flex",
      alignItems: "center",
      gap: 18,
    }}
  >
    <div
      style={{ width: 16, height: 16, borderRadius: 5, background: accent }}
    />
    <span
      style={{
        fontFamily: MONO,
        fontSize: 30,
        letterSpacing: 6,
        color: C.dim,
      }}
    >
      M5AGENT
    </span>
    <div style={{ flex: 1, height: 1, background: C.line }} />
    <span style={{ fontFamily: CN, fontSize: 30, color: C.dim }}>{label}</span>
  </div>
);

const Panel: React.FC<{
  style?: React.CSSProperties;
  children: React.ReactNode;
}> = ({ style, children }) => (
  <div
    style={{
      background: "rgba(19,26,36,0.86)",
      border: `1px solid ${C.line}`,
      borderRadius: 28,
      boxShadow: "0 30px 80px rgba(0,0,0,0.5)",
      ...style,
    }}
  >
    {children}
  </div>
);

const Check: React.FC<{ size?: number }> = ({ size = 40 }) => (
  <svg width={size} height={size} viewBox="0 0 24 24" fill="none">
    <path
      d="M20 6L9 17l-5-5"
      stroke={C.bg}
      strokeWidth="3.4"
      strokeLinecap="round"
      strokeLinejoin="round"
    />
  </svg>
);

const Tick: React.FC<{ label: string; delay?: number }> = ({
  label,
  delay = 0,
}) => {
  const p = useIn(delay, 14);
  return (
    <div style={{ display: "flex", alignItems: "center", gap: 22, opacity: p }}>
      <div
        style={{
          width: 54,
          height: 54,
          borderRadius: 27,
          background: C.green,
          display: "flex",
          alignItems: "center",
          justifyContent: "center",
          transform: `scale(${0.6 + p * 0.4})`,
          flex: "0 0 auto",
        }}
      >
        <Check size={34} />
      </div>
      <span style={{ fontFamily: CN, fontSize: 46, color: C.text }}>
        {label}
      </span>
    </div>
  );
};

/* ---------------------------------- scenes --------------------------------- */

const ScenePre: React.FC = () => {
  const p = useIn(2, 16);
  const s = interpolate(p, [0, 1], [0.92, 1], clamp);
  return (
    <AbsoluteFill
      style={{ alignItems: "center", justifyContent: "center" }}
    >
      <div style={{ transform: `scale(${s})`, opacity: p, textAlign: "center" }}>
        <div
          style={{
            width: 120,
            height: 120,
            borderRadius: 32,
            margin: "0 auto 40px",
            background: `linear-gradient(140deg, ${C.orange}, #FF9A4D)`,
            boxShadow: "0 24px 60px rgba(255,106,43,0.4)",
          }}
        />
        <div
          style={{
            fontFamily: MONO,
            fontSize: 64,
            letterSpacing: 16,
            color: C.text,
          }}
        >
          M5AGENT
        </div>
      </div>
    </AbsoluteFill>
  );
};

const SceneHook: React.FC = () => (
  <AbsoluteFill style={{ padding: "0 100px", justifyContent: "center" }}>
    <Header label="自主开发测试" />
    <div style={{ marginTop: -120 }}>
      <Rise delay={0} y={70}>
        <div
          style={{
            fontFamily: CN,
            fontSize: 132,
            fontWeight: 700,
            color: C.text,
            lineHeight: 1.18,
            letterSpacing: -2,
          }}
        >
          一句话需求
        </div>
      </Rise>
      <Rise delay={16} y={70}>
        <div
          style={{
            fontFamily: CN,
            fontSize: 132,
            fontWeight: 700,
            lineHeight: 1.18,
            letterSpacing: -2,
            background: `linear-gradient(96deg, ${C.orange}, #FFC08A)`,
            WebkitBackgroundClip: "text",
            WebkitTextFillColor: "transparent",
          }}
        >
          全程无人值守
        </div>
      </Rise>
      <Rise delay={34} y={30}>
        <div
          style={{
            marginTop: 54,
            fontFamily: MONO,
            fontSize: 34,
            letterSpacing: 3,
            color: C.dim,
          }}
        >
          build → flash → verify → restore → archive
        </div>
      </Rise>
    </div>
  </AbsoluteFill>
);

const SceneAsk: React.FC = () => {
  const reply = useIn(112, 16);
  const split = useIn(196, 16);
  return (
    <AbsoluteFill style={{ padding: "0 100px", justifyContent: "center" }}>
      <Header label="任务来源" accent={C.cyan} />
      <div style={{ marginTop: 40 }}>
        <Rise delay={0} y={40}>
          <Panel style={{ padding: "44px 48px", display: "flex", gap: 28 }}>
            <div
              style={{
                width: 84,
                height: 84,
                borderRadius: 22,
                background: "#243040",
                display: "flex",
                alignItems: "center",
                justifyContent: "center",
                fontFamily: CN,
                fontSize: 40,
                color: C.dim,
                flex: "0 0 auto",
              }}
            >
              同
            </div>
            <div style={{ flex: 1 }}>
              <div
                style={{
                  fontFamily: CN,
                  fontSize: 32,
                  color: C.faint,
                  marginBottom: 16,
                }}
              >
                同事
              </div>
              <div
                style={{
                  fontFamily: CN,
                  fontSize: 43,
                  lineHeight: 1.5,
                  color: C.text,
                }}
              >
                你测试一下 StickS3 上运行最新稳定版本的 IDF 和 M5GFX
                有没有兼容问题
              </div>
            </div>
          </Panel>
        </Rise>

        <div
          style={{
            display: "flex",
            justifyContent: "flex-end",
            marginTop: 34,
            opacity: reply,
            transform: `translateY(${(1 - reply) * 30}px)`,
          }}
        >
          <Panel
            style={{
              padding: "38px 46px",
              borderColor: "rgba(255,106,43,0.5)",
              background: "rgba(48,28,18,0.9)",
              display: "flex",
              alignItems: "center",
              gap: 24,
              maxWidth: 780,
            }}
          >
            <div
              style={{ width: 18, height: 18, borderRadius: 9, background: C.orange }}
            />
            <span style={{ fontFamily: CN, fontSize: 42, color: C.text }}>
              收到，正在处理…
            </span>
          </Panel>
        </div>

        <div
          style={{
            marginTop: 70,
            opacity: split,
            transform: `translateY(${(1 - split) * 26}px)`,
            display: "flex",
            alignItems: "center",
            gap: 20,
            flexWrap: "wrap",
          }}
        >
          {["拆解任务", "构建", "烧录", "实机验证", "还原", "归档"].map(
            (t, i) => (
              <div
                key={t}
                style={{
                  fontFamily: CN,
                  fontSize: 34,
                  color: i === 0 ? C.orange : C.dim,
                  border: `1px solid ${i === 0 ? "rgba(255,106,43,0.5)" : C.line}`,
                  borderRadius: 999,
                  padding: "16px 32px",
                  background: i === 0 ? "rgba(255,106,43,0.12)" : "transparent",
                }}
              >
                {t}
              </div>
            ),
          )}
        </div>
      </div>
    </AbsoluteFill>
  );
};

const MatrixRow: React.FC<{
  idx: number;
  name: string;
  idf: string;
  note?: string;
  ok: boolean;
}> = ({ idx, name, idf, note, ok }) => {
  const p = useIn(18 + idx * 20, 18);
  const a = useIn(34 + idx * 20, 14);
  return (
    <div
      style={{
        display: "flex",
        alignItems: "center",
        gap: 24,
        padding: "30px 36px",
        borderRadius: 22,
        background: "rgba(13,19,27,0.9)",
        border: `1px solid ${C.line}`,
        opacity: p,
        transform: `translateX(${(1 - p) * 60}px)`,
      }}
    >
      <div
        style={{
          fontFamily: CN,
          fontSize: 40,
          color: C.text,
          width: 520,
          lineHeight: 1.3,
        }}
      >
        {name}
        <span
          style={{
            display: "block",
            fontSize: 30,
            color: C.faint,
            fontFamily: MONO,
            marginTop: 6,
          }}
        >
          {idf}
        </span>
      </div>
      {note ? (
        <div
          style={{
            fontFamily: CN,
            fontSize: 26,
            color: C.amber,
            border: `1px solid rgba(255,197,61,0.4)`,
            borderRadius: 999,
            padding: "8px 20px",
          }}
        >
          {note}
        </div>
      ) : null}
      <div style={{ flex: 1 }} />
      <div
        style={{
          display: "flex",
          alignItems: "center",
          gap: 16,
          opacity: a,
          transform: `scale(${0.85 + a * 0.15})`,
        }}
      >
        <div
          style={{
            width: 46,
            height: 46,
            borderRadius: 23,
            background: ok ? C.green : C.red,
            display: "flex",
            alignItems: "center",
            justifyContent: "center",
          }}
        >
          <Check size={28} />
        </div>
        <span
          style={{
            fontFamily: MONO,
            fontSize: 34,
            color: ok ? C.green : C.red,
            letterSpacing: 1,
          }}
        >
          {ok ? "succeeded" : "failed"}
        </span>
      </div>
    </div>
  );
};

const SceneMatrix: React.FC = () => (
  <AbsoluteFill style={{ padding: "0 84px", justifyContent: "center" }}>
    <Header label="构建层" />
    <div style={{ marginTop: 20 }}>
      <Rise delay={0} y={34}>
        <div
          style={{
            fontFamily: CN,
            fontSize: 76,
            fontWeight: 700,
            color: C.text,
          }}
        >
          4 组构建矩阵，全部通过
        </div>
      </Rise>
      <Rise delay={10} y={24}>
        <div
          style={{
            fontFamily: MONO,
            fontSize: 30,
            color: C.dim,
            marginTop: 18,
            marginBottom: 42,
          }}
        >
          espressif/idf · linux/arm64 native · target esp32s3
        </div>
      </Rise>
      <div style={{ display: "flex", flexDirection: "column", gap: 22 }}>
        <MatrixRow
          idx={0}
          name="M5GFX 0.2.30"
          idf="+ IDF v6.0.2"
          note="最新稳定"
          ok
        />
        <MatrixRow idx={1} name="M5GFX 0.2.30" idf="+ IDF v5.5.5" ok />
        <MatrixRow idx={2} name="M5GFX 0.2.30" idf="+ IDF v5.4.4" ok />
        <MatrixRow
          idx={3}
          name="M5GFX 0.2.28"
          idf="+ IDF v6.0.2"
          note="固件在用"
          ok
        />
      </div>
    </div>
  </AbsoluteFill>
);

const SceneFlash: React.FC = () => {
  const f = useCurrentFrame();
  const p = useIn(6, 18);
  const zoom = interpolate(f, [6, 167], [1.14, 2.1], clamp);
  const ring = interpolate(f, [26, 52, 120, 150], [0, 1, 1, 0.75], clamp);
  return (
    <AbsoluteFill style={{ padding: "0 84px", justifyContent: "center" }}>
      <Header label="实机层" />
      <div style={{ marginTop: 20 }}>
        <Rise delay={0} y={34}>
          <div
            style={{
              fontFamily: CN,
              fontSize: 76,
              fontWeight: 700,
              color: C.text,
            }}
          >
            烧进真正的 StickS3
          </div>
        </Rise>
        <div
          style={{
            marginTop: 46,
            opacity: p,
            transform: `translateY(${(1 - p) * 40}px)`,
            borderRadius: 30,
            overflow: "hidden",
            border: `1px solid ${C.line}`,
            position: "relative",
            height: 900,
            background: "#05070A",
          }}
        >
          <div
            style={{
              position: "absolute",
              inset: 0,
              transform: `scale(${zoom})`,
              transformOrigin: "49% 53.5%",
            }}
          >
            <Img
              src={staticFile("assets/rig-lcd-lit.jpg")}
              style={{
                width: "100%",
                height: "100%",
                objectFit: "cover",
                filter: "brightness(1.4) contrast(1.08) saturate(1.05)",
              }}
            />
            <div
              style={{
                position: "absolute",
                left: "43.6%",
                top: "46.6%",
                width: "10.6%",
                height: "14.2%",
                border: `3px solid rgba(255,106,43,${ring})`,
                borderRadius: 12,
                boxShadow: `0 0 34px rgba(255,106,43,${ring * 0.85})`,
              }}
            />
          </div>
          <div
            style={{
              position: "absolute",
              inset: 0,
              background:
                "linear-gradient(180deg, rgba(5,7,10,0.55) 0%, rgba(5,7,10,0) 35%, rgba(5,7,10,0.85) 100%)",
            }}
          />
          <div
            style={{
              position: "absolute",
              left: 0,
              right: 0,
              height: 3,
              background: `linear-gradient(90deg, transparent, ${C.orange}, transparent)`,
              top: `${((f * 1.5) % 120) - 10}%`,
              opacity: 0.75,
            }}
          />
          <div
            style={{
              position: "absolute",
              left: 44,
              bottom: 40,
              fontFamily: CN,
              fontSize: 32,
              color: C.text,
              background: "rgba(0,0,0,0.5)",
              padding: "14px 26px",
              borderRadius: 999,
              border: `1px solid ${C.line}`,
            }}
          >
            治具相机实拍 · 屏幕已点亮并被驱动
          </div>
        </div>
        <Rise delay={48} y={24}>
          <div
            style={{
              marginTop: 44,
              display: "flex",
              gap: 22,
              flexWrap: "wrap",
            }}
          >
            {["自动占用测试机位", "烧录 → 上电 → 串口监控", "跑完释放 Lease"].map(
              (t) => (
                <div
                  key={t}
                  style={{
                    fontFamily: CN,
                    fontSize: 32,
                    color: C.dim,
                    border: `1px solid ${C.line}`,
                    borderRadius: 999,
                    padding: "16px 30px",
                  }}
                >
                  {t}
                </div>
              ),
            )}
          </div>
        </Rise>
      </div>
    </AbsoluteFill>
  );
};

const TERM_LINES = [
  "I (346) M5GFX: [Autodetect] board_M5StickS3",
  "I (678) m5gfx-check: M5GFX_INIT_OK=1 W=135 H=240",
  "I (698) m5gfx-check: M5GFX_DRAW_DONE",
  "...",
  "I (121698) m5gfx-check: M5GFX_TICK=121",
];

const SceneProof: React.FC = () => {
  const f = useCurrentFrame();
  const chars = Math.max(0, Math.floor((f - 26) * 1.7));
  let used = 0;
  return (
    <AbsoluteFill style={{ padding: "0 84px", justifyContent: "center" }}>
      <Header label="实机证据" accent={C.green} />
      <div style={{ marginTop: 20 }}>
        <Rise delay={0} y={34}>
          <div
            style={{
              fontFamily: CN,
              fontSize: 76,
              fontWeight: 700,
              color: C.text,
            }}
          >
            串口里，它认出了自己
          </div>
        </Rise>
        <Rise delay={12} y={30}>
          <div
            style={{
              marginTop: 46,
              borderRadius: 26,
              border: `1px solid ${C.line}`,
              background: "rgba(6,10,15,0.94)",
              overflow: "hidden",
            }}
          >
            <div
              style={{
                display: "flex",
                alignItems: "center",
                gap: 14,
                padding: "22px 30px",
                borderBottom: `1px solid ${C.line}`,
              }}
            >
              <div
                style={{
                  width: 16,
                  height: 16,
                  borderRadius: 8,
                  background: C.red,
                }}
              />
              <div
                style={{
                  width: 16,
                  height: 16,
                  borderRadius: 8,
                  background: C.amber,
                }}
              />
              <div
                style={{
                  width: 16,
                  height: 16,
                  borderRadius: 8,
                  background: C.green,
                }}
              />
              <span
                style={{
                  fontFamily: MONO,
                  fontSize: 26,
                  color: C.faint,
                  marginLeft: 12,
                }}
              >
                serial monitor — esp32s3
              </span>
            </div>
            <div style={{ padding: "34px 34px", minHeight: 380 }}>
              {TERM_LINES.map((l, i) => {
                const start = used;
                used += l.length + 6;
                const shown = Math.max(0, Math.min(l.length, chars - start));
                if (shown <= 0) {
                  return null;
                }
                const color =
                  l.includes("Autodetect") || l.includes("INIT_OK")
                    ? C.green
                    : l === "..."
                      ? C.faint
                      : C.cyan;
                return (
                  <div
                    key={i}
                    style={{
                      fontFamily: MONO,
                      fontSize: 30,
                      lineHeight: 1.85,
                      color,
                      whiteSpace: "nowrap",
                    }}
                  >
                    {l.slice(0, shown)}
                  </div>
                );
              })}
            </div>
          </div>
        </Rise>
        <div
          style={{
            marginTop: 42,
            display: "flex",
            gap: 22,
            flexWrap: "wrap",
          }}
        >
          <Tick label="板型自动识别命中 StickS3" delay={96} />
          <Tick label="面板几何 135×240" delay={118} />
        </div>
      </div>
    </AbsoluteFill>
  );
};

const SceneDiagnose: React.FC = () => {
  const f = useCurrentFrame();
  const alarm = useIn(8, 16);
  const caught = useIn(66, 16);
  const done = useIn(118, 16);
  const pulse = 0.7 + Math.sin(f / 6) * 0.3;
  return (
    <AbsoluteFill style={{ padding: "0 84px", justifyContent: "center" }}>
      <Header label="自检与定位" accent={C.amber} />
      <div style={{ marginTop: 20 }}>
        <Rise delay={0} y={34}>
          <div
            style={{
              fontFamily: CN,
              fontSize: 76,
              fontWeight: 700,
              color: C.text,
            }}
          >
            它没有放过那条告警
          </div>
        </Rise>

        <Panel
          style={{
            marginTop: 44,
            padding: "34px 40px",
            borderColor: `rgba(255,90,95,${0.35 + pulse * 0.4})`,
            background: "rgba(46,16,18,0.85)",
            opacity: alarm,
            transform: `translateY(${(1 - alarm) * 30}px)`,
          }}
        >
          <div
            style={{
              fontFamily: MONO,
              fontSize: 34,
              color: C.red,
              lineHeight: 1.6,
            }}
          >
            E task_wdt: Task watchdog got triggered
          </div>
        </Panel>

        <div
          style={{
            marginTop: 36,
            opacity: caught,
            transform: `translateY(${(1 - caught) * 26}px)`,
            display: "flex",
            gap: 28,
            alignItems: "flex-start",
          }}
        >
          <span
            style={{
              fontFamily: CN,
              fontSize: 36,
              color: C.amber,
              whiteSpace: "nowrap",
            }}
          >
            定位
          </span>
          <span
            style={{
              fontFamily: CN,
              fontSize: 40,
              color: C.text,
              lineHeight: 1.5,
            }}
          >
            上游示例 <span style={{ fontFamily: MONO, color: C.amber }}>setup()</span> 长时间阻塞
            CPU1（361 次 pushRotateZoom）
            <br />
            <span style={{ color: C.dim, fontSize: 34 }}>
              属示例自身行为，不是库 / IDF 的兼容问题
            </span>
          </span>
        </div>

        <div
          style={{
            marginTop: 48,
            opacity: done,
            transform: `translateY(${(1 - done) * 26}px)`,
          }}
        >
          <Panel
            style={{
              padding: "36px 40px",
              borderColor: "rgba(40,212,138,0.45)",
              background: "rgba(9,32,24,0.85)",
              display: "flex",
              alignItems: "center",
              gap: 26,
            }}
          >
            <div
              style={{
                width: 54,
                height: 54,
                borderRadius: 27,
                background: C.green,
                display: "flex",
                alignItems: "center",
                justifyContent: "center",
                flex: "0 0 auto",
              }}
            >
              <Check size={34} />
            </div>
            <div>
              <div
                style={{ fontFamily: CN, fontSize: 40, color: C.text }}
              >
                最小程序隔离复核
              </div>
              <div
                style={{
                  fontFamily: MONO,
                  fontSize: 30,
                  color: C.green,
                  marginTop: 8,
                }}
              >
                0 watchdog · 0 panic · 122s 稳态
              </div>
            </div>
          </Panel>
        </div>
      </div>
    </AbsoluteFill>
  );
};

const SceneRestore: React.FC = () => (
  <AbsoluteFill style={{ padding: "0 84px", justifyContent: "center" }}>
    <Header label="收尾" accent={C.cyan} />
    <div style={{ marginTop: 20 }}>
      <Rise delay={0} y={34}>
        <div
          style={{
            fontFamily: CN,
            fontSize: 76,
            fontWeight: 700,
            color: C.text,
          }}
        >
          把设备还原到测试前
        </div>
      </Rise>
      <div
        style={{
          marginTop: 62,
          display: "flex",
          flexDirection: "column",
          gap: 34,
        }}
      >
        <Tick label="测试前固件原样刷回" delay={16} />
        <Tick label="镜像 sha256 逐字节一致" delay={38} />
        <Tick label="NVS 保留 · Wi-Fi 配置无需重配" delay={60} />
        <Tick label="机位回到 idle / 可分配 · Lease 已释放" delay={82} />
      </div>
      <Rise delay={104} y={26}>
        <div
          style={{
            marginTop: 66,
            fontFamily: MONO,
            fontSize: 30,
            color: C.faint,
            borderTop: `1px solid ${C.line}`,
            paddingTop: 30,
          }}
        >
          restore verified → work log archived
        </div>
      </Rise>
    </div>
  </AbsoluteFill>
);

const ScenePunch: React.FC = () => (
  <AbsoluteFill style={{ alignItems: "center", justifyContent: "center" }}>
    <div style={{ textAlign: "center", padding: "0 100px" }}>
      <Rise delay={0} y={60}>
        <div
          style={{
            fontFamily: CN,
            fontSize: 118,
            fontWeight: 700,
            color: C.text,
            lineHeight: 1.22,
          }}
        >
          从需求到验证
        </div>
      </Rise>
      <Rise delay={18} y={60}>
        <div
          style={{
            fontFamily: CN,
            fontSize: 118,
            fontWeight: 700,
            lineHeight: 1.22,
            background: `linear-gradient(96deg, ${C.orange}, #FFC08A)`,
            WebkitBackgroundClip: "text",
            WebkitTextFillColor: "transparent",
          }}
        >
          没有人插手
        </div>
      </Rise>
    </div>
  </AbsoluteFill>
);

const SceneOutro: React.FC = () => {
  const p = useIn(4, 18);
  return (
    <AbsoluteFill style={{ alignItems: "center", justifyContent: "center" }}>
      <div style={{ textAlign: "center", opacity: p }}>
        <div
          style={{
            width: 104,
            height: 104,
            borderRadius: 28,
            margin: "0 auto 44px",
            background: `linear-gradient(140deg, ${C.orange}, #FF9A4D)`,
            boxShadow: "0 24px 60px rgba(255,106,43,0.35)",
          }}
        />
        <div
          style={{
            fontFamily: MONO,
            fontSize: 62,
            letterSpacing: 14,
            color: C.text,
          }}
        >
          M5AGENT
        </div>
        <div
          style={{
            fontFamily: CN,
            fontSize: 62,
            fontWeight: 700,
            color: C.text,
            marginTop: 30,
          }}
        >
          自主开发测试
        </div>
        <div
          style={{
            fontFamily: CN,
            fontSize: 34,
            color: C.dim,
            marginTop: 34,
          }}
        >
          一句话需求 · 构建 · 实机验证 · 还原归档
        </div>
      </div>
    </AbsoluteFill>
  );
};

const Caption: React.FC = () => {
  const f = useCurrentFrame();
  const cur = CAPTIONS.find((c) => f >= c.from && f < c.to);
  if (!cur) {
    return null;
  }
  const local = f - cur.from;
  const p = interpolate(local, [0, 8], [0, 1], clamp);
  return (
    <div
      style={{
        position: "absolute",
        left: 84,
        right: 84,
        bottom: 96,
        display: "flex",
        justifyContent: "center",
        opacity: p,
      }}
    >
      <div
        style={{
          fontFamily: CN,
          fontSize: 40,
          lineHeight: 1.45,
          color: "#E8EDF4",
          textAlign: "center",
          background: "rgba(6,9,13,0.72)",
          border: `1px solid ${C.line}`,
          borderRadius: 22,
          padding: "24px 38px",
          maxWidth: 940,
        }}
      >
        {cur.text}
      </div>
    </div>
  );
};

const Scene: React.FC<{
  range: { from: number; to: number };
  children: React.ReactNode;
}> = ({ range, children }) => (
  <Sequence from={range.from} durationInFrames={range.to - range.from}>
    {children}
  </Sequence>
);

export const M5AgentAutoTest: React.FC = () => {
  return (
    <AbsoluteFill style={{ backgroundColor: C.bg }}>
      <Bg />
      <Scene range={SCENE.pre}>
        <ScenePre />
      </Scene>
      <Scene range={SCENE.hook}>
        <SceneHook />
      </Scene>
      <Scene range={SCENE.ask}>
        <SceneAsk />
      </Scene>
      <Scene range={SCENE.matrix}>
        <SceneMatrix />
      </Scene>
      <Scene range={SCENE.flash}>
        <SceneFlash />
      </Scene>
      <Scene range={SCENE.proof}>
        <SceneProof />
      </Scene>
      <Scene range={SCENE.diagnose}>
        <SceneDiagnose />
      </Scene>
      <Scene range={SCENE.restore}>
        <SceneRestore />
      </Scene>
      <Scene range={SCENE.punch}>
        <ScenePunch />
      </Scene>
      <Scene range={SCENE.outro}>
        <SceneOutro />
      </Scene>
      <Caption />
      <Audio src={staticFile("assets/soundtrack.wav")} />
    </AbsoluteFill>
  );
};
