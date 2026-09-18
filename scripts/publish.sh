#!/usr/bin/env bash
# 发布：完整内容 -> 内部 GitLab；公开子集 -> 公开 GitHub。
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

PUBLIC_PATHS=(.gitattributes .gitignore AGENTS.md README.md docs templates records)
MESSAGE="${1:-publish: sync work log records}"

if ! git diff --quiet || ! git diff --cached --quiet; then
  echo "error: working tree is dirty; commit or stash first" >&2
  git status --short >&2
  exit 1
fi

echo "==> pushing full history to internal GitLab"
git push origin main

echo "==> building public snapshot"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
for p in "${PUBLIC_PATHS[@]}"; do
  [ -e "$p" ] || continue
  cp -R "$p" "$TMP/"
done

cd "$TMP"
git init -q -b main
git config user.name "$(git -C "$ROOT" config user.name)"
git config user.email "$(git -C "$ROOT" config user.email)"
git add -A

if git diff --cached --quiet; then
  echo "error: public snapshot is empty" >&2
  exit 1
fi

# 公开仓库不应出现内网目录
if [ -d internal ]; then
  echo "error: internal content leaked into the public snapshot" >&2
  exit 1
fi

git commit -q -m "$MESSAGE"
git remote add public https://github.com/m5agent/agent-work-logs.git
git push --force public main

echo "==> public snapshot pushed (single commit, no internal history)"
