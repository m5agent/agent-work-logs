# Issue #152 thread

- URL: https://github.com/m5stack/StackChan/issues/152
- Author: dalaofei1154 (Flynn)
- State: OPEN
- Created: 2027-01-01T13:02:36Z
- Closed: None
- Labels: none
- Comments: 0

## Body

We built a custom face for AI.Agent on a StackChan K151. To use it, we had to edit [the display setup](https://github.com/m5stack/StackChan/blob/5832c4816a51861735958ec8332057be32db6083/firmware/main/hal/board/stackchan_display.cc#L250-L274) next to the tap-to-chat handler. [GOB52](https://github.com/GOB52/StackChan/blob/9eaad5e4e31012f24c92c9ee12f4a8e0fcf9163d/firmware/main/hal/board/stackchan_display.cc#L346-L369) and [PokeChan](https://github.com/2GeMen/PokeChan/blob/f9335b3eaaa8086161ed2ac2aad4e50dbaeb67d1/firmware/main/hal/board/stackchan_display.cc#L272-L280) also customize that step. We found a related approach in [#87](https://github.com/m5stack/StackChan/pull/87).

Would you be open to a small PR that lets a custom firmware build supply an initialized Avatar and its tap panel? AI.Agent would keep its existing tap handler and modifiers. Stock builds would keep DefaultAvatar, which would also be the fallback for a missing or incomplete result.

The scope is initial creation only. Asset loading, skin selection and any editor would stay outside the patch. We have a local prototype. Is there an existing or planned extension point you would prefer us to use?

## Comments

(none)
