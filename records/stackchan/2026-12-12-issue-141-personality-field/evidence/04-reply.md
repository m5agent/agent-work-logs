**Conclusion**

"Personality" — it is the same field I called "Character Description" earlier. It is the free-text agent `character` field, so the "never ask whether I'm still there" instruction goes there. "Memory" is the separate short-term-memory switch plus memory content, not the policy field.

**Evidence class: code-level verification** (`m5stack/StackChan` @ `8d3675f`, app 1.2.8+32). No hardware or virtual-device run — see the end.

**Why my earlier wording does not match your screen**

The screen was restructured in the 1.2.8 release. Settings → "AI Agent Config" now opens a page whose section title is "Personality" (`app/lib/view/home/settings.dart:428-437`, `app/lib/view/popup/xiaozhi_welcome_page.dart:833-846`). The old "Character Configuration → Character Description" block is still in the source at `app/lib/view/popup/edit_agent.dart:359-367`, but that page is no longer reachable — nothing instantiates `AgentConfiguration`, the only place `EditAgent` is created. Nothing was removed from the app; I quoted the old label.

**Which field each section writes**

- Personality → one text box bound to `character`, placeholder "Set agent character" (`xiaozhi_welcome_page.dart:838-844`), submitted as `character` (`:406`; mapping in `app/lib/model/XiaoZhi/agent_create.dart:67`).
- Memory → Status (OFF / Short-term) plus "Set memory content", submitted as `memory_type` and `memory` (`xiaozhi_welcome_page.dart:879-925`, `:407-408`).

**What to do**

Put the instruction in Personality, for example: `I may pause while thinking. Never ask whether I am still there; wait for me to continue.` Save, then retest. As before, this can steer the agent's wording but cannot change the server's end-of-turn timing, so it may reduce the check-ins without guaranteeing they stop. The new field no longer shows the 2000-character hint and has no client-side length check, so keep it short.

**Not covered**

- Hardware: NOT RUN — no StackChan, so I have not verified that the instruction actually suppresses the check-in.
- Virtual device: NOT RUN — the local `stackchan` profile (esp32sim, 320×240) boots firmware only; it cannot render the Android settings screen, and the check-in is generated off-device, so neither the setting nor the behaviour can be exercised there.
- Whether the platform injects `character` and `memory` verbatim, and whether memory text is ignored when Status is OFF: not in any public repository, not claimed.
- The serial-log check from my earlier reply still separates a cut-short turn from an idle policy; if you can share it after the change, it will show whether wording or endpointing is left.

Full notes: https://github.com/m5agent/agent-work-logs/blob/85b476ecd53b0d5f6a37e5886e965593b7d44f33/records/stackchan/2026-12-12-issue-141-personality-field/README.md
