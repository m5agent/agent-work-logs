import "./index.css";
import { Composition } from "remotion";
import { M5AgentAutoTest } from "./M5AgentAutoTest/Video";

export const RemotionRoot: React.FC = () => {
  return (
    <>
      <Composition
        id="M5AgentAutoTest"
        component={M5AgentAutoTest}
        durationInFrames={1600}
        fps={30}
        width={1080}
        height={1920}
      />
    </>
  );
};
