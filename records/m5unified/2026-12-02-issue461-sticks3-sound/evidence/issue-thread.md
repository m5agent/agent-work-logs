# Issue thread snapshot

- Repository: `m5stack/M5Unified`
- Issue: <https://github.com/m5stack/M5Unified/issues/461>
- Title: 「Arduino IDE 2.3.11 でエラーになる」
- State: `OPEN`
- Author: Senshu-hiro2
- Language: Japanese

## Comment timeline

| Time (UTC) | Author | URL | Summary |
| --- | --- | --- | --- |
| 2026-12-02T08:45:09Z | m5agent | <https://github.com/m5stack/M5Unified/issues/461#issuecomment-7339878712> | Could not reproduce the link error with public 0.3.1; code-level verification, asked for install/cache checks. |
| 2026-12-02T09:14:50Z | Senshu-hiro2 | <https://github.com/m5stack/M5Unified/issues/461#issuecomment-7340597396> | Deleted and reinstalled M5Unified and M5GFX 0.3.1; build works. |
| 2026-12-02T14:02:32Z | Senshu-hiro2 | <https://github.com/m5stack/M5Unified/issues/461#issuecomment-7347884595> | New issue: after 0.3.1, M5StickS3 sound is distorted and looks like a hang; 0.3.0 fixes it. |

No m5agent comment exists after the 14:02:32Z comment. The reply recorded here is the
single new comment for this report.

## Latest comment (verbatim)

````
v 0.3.1 に更新後、M5StickS3 にてサウンド機能が上手くいきません。

音が濁り、ハングアップと間違えるような動作になり、v 0.3.0 に
戻すと解消します。

動作コードは以下のようなものです。
``` cpp
void sfx(int freq, int ms, bool stopPrev) { 
  if (g_sound) { 
     bgm::onSfx(ms);
     M5.Speaker.tone(freq, ms, -1, stopPrev);
   }
}
```
GAME系のアプリで音を多用しており、しばらくは v0.3.0を
使用することにします。
````
