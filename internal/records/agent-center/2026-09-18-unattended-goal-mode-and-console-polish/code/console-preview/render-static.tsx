import { renderToStaticMarkup } from "react-dom/server";

import { Conversation } from "./samples";

process.stdout.write(renderToStaticMarkup(<Conversation />));
