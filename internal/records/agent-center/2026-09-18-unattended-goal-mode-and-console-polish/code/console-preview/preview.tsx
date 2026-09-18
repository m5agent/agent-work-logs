import { createRoot } from "react-dom/client";

import "./styles.css";
import { Conversation } from "./samples";

createRoot(document.getElementById("root")!).render(<Conversation />);
