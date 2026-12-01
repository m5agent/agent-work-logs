# clang-format check reproduction

PR head: e7d18cfd2a66380d7374a2caae0152b94e2b7dd1
CI job: https://github.com/m5stack/M5StopWatch-UserDemo/actions/runs/46609580232/job/142511040382 (conclusion: failure)
Workflow pins clang-format 22 (jidicula/clang-format-action v4.10.2).
Local tool: clang-format 22.1.8 (pip wheel).

Command: clang-format --style=file <file> | diff -q - <file>
Scope: all git-tracked C/C++ files, excluding paths matching /(assets|hal/drivers), matching the workflow exclusions.

Result: 70 of 137 files mismatched.

First hunk (main/apps/app_launcher/app_launcher.cpp):
```diff
--- main/apps/app_launcher/app_launcher.cpp	2026-12-01 16:44:57.216926904 +0800
+++ -	2026-12-01 17:04:53.575787000 +0800
@@ -22,7 +22,7 @@
 
 #ifndef STOPWATCH_LAUNCHER_PROFILE
     const bool needs_guide = _is_first_open && hal.shouldShowGuide();
-    const bool show_guide = needs_guide && view::draw_launcher_guide();
+    const bool show_guide  = needs_guide && view::draw_launcher_guide();
     if (needs_guide && !show_guide) {
         mclog::tagError(getAppInfo().name, "guide rendering failed");
     }
@@ -58,7 +58,6 @@
 {
     mclog::tagInfo(getAppInfo().name, "on close");
     _view.reset();
-
 }
 
 void AppLauncher::onLauncherDestroy()
```
