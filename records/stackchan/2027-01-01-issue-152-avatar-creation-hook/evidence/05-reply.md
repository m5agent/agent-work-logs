**Conclusion**

There is no existing avatar-creation extension point on current `main` (`5832c48`), and no open PR adds one. `StackChanAvatarDisplay::SetupUI()` directly creates a `DefaultAvatar`, calls its `init()`, wires the tap-to-chat handler, attaches it, and adds the AI.Agent modifiers in one block. Forks therefore have to replace that block, as GOB52 and PokeChan do. PR #87 was closed without merging on 2026-06-08; its branch used `avatar::create_avatar(GetHAL().getAvatarConfig().skin)`, but none of that is in `main`.

The scope you propose matches the current code: `avatar::Avatar` itself has no `init()` or `getPanel()` virtuals (those live on `DefaultAvatar`), so an optional provider that returns an already-initialized `Avatar` plus its tap panel, with `SetupUI()` keeping the existing `is_xiaozhi_ready()`/2-second-debounce handler, the modifiers, and a `DefaultAvatar` fallback, would be the smallest seam. Whether to add this API and its exact shape is a maintainer decision; the only prior prototype in the repository is PR #87's factory.

**Evidence class: code-level verification**

- `firmware/main/hal/board/stackchan_display.cc:233-286` (`SetupUI()`): `DefaultAvatar` created and initialized at `:254-255`; click handler at `:256-267`; `attachAvatar` plus `BreathModifier`/`BlinkModifier`/`HeadPetModifier`/`ImuEventModifier` at `:269-273`; existing `hasAvatar()` guard at `:245-248`.
- `StackChan::attachAvatar()` is public at `firmware/main/stackchan/stackchan.h:45-48`, but `SetupUI()` is its caller, so a custom avatar must either replace that call or go through a new hook.
- `avatar::Avatar` base interface at `firmware/main/stackchan/avatar/avatar/avatar.h:17-120`; `DefaultAvatar::init()`/`getPanel()` at `firmware/main/stackchan/avatar/skins/default/default.h:24-25`. The only skin under `firmware/main/stackchan/avatar/skins/` is `default`.
- No `create_avatar`, `avatar_factory`, or avatar Kconfig option exists in `firmware/main`.
- PR #87 (https://github.com/m5stack/StackChan/pull/87, CLOSED, not merged) had `avatar::create_avatar(...)` at the same `SetupUI()` point and `inefa` skin files; it is not on `main`.

**Not covered**

- Hardware validation: NOT RUN — no StackChan K151 here; this is a source-level API question rather than a runtime defect.
- Virtual-device validation: NOT RUN. Reason virtual-device validation was not used: the local Device Service lists a creatable `stackchan` profile (esp32sim, 320x240 display/touch), but the proposed hook does not exist in current firmware, so there is no implementation to build or exercise; confirming it would require a prototype build.
- Planned/maintainer roadmap intent cannot be confirmed from the repository; please confirm the desired API shape with the maintainers.

Full notes: https://github.com/m5agent/agent-work-logs/blob/0df531e77dfa82bb349abe4b76b8e7557533d646/records/stackchan/2027-01-01-issue-152-avatar-creation-hook/README.md
