#!/usr/bin/env bash
# 发布：完整内容 -> 内部 GitLab；公开子集 -> 公开 GitHub。
#
# 公开仓库保留正常提交历史（不使用强制推送），因为对外记录会被 Issue/PR 引用固定 commit
# permalink，历史被重写会让这些引用失效。历史上唯一一次重写用于清除误发的内网内容，此后
# 内网内容在结构上被排除（只复制下面的 PUBLIC_PATHS），不会再进入公开历史。
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

PUBLIC_PATHS=(.gitattributes .gitignore AGENTS.md README.md docs templates records)
PUBLIC_URL="https://github.com/m5agent/agent-work-logs.git"
PUBLIC_CLONE="${AGENT_WORK_LOGS_PUBLIC_CLONE:-$HOME/.local/share/agent-work-logs-public}"
MESSAGE="${1:-publish: sync work log records}"

if ! git diff --quiet || ! git diff --cached --quiet; then
  echo "error: working tree is dirty; commit or stash first" >&2
  git status --short >&2
  exit 1
fi

echo "==> pushing full history to internal GitLab"
git push origin main

echo "==> updating the public checkout"
if [ ! -d "$PUBLIC_CLONE/.git" ]; then
  mkdir -p "$(dirname "$PUBLIC_CLONE")"
  git clone --quiet "$PUBLIC_URL" "$PUBLIC_CLONE"
else
  git -C "$PUBLIC_CLONE" fetch --quiet origin
  git -C "$PUBLIC_CLONE" checkout --quiet -B main origin/main
  git -C "$PUBLIC_CLONE" reset --quiet --hard origin/main
fi

# 只同步公开子集；--delete 让公开仓库精确等于当前子集，同时保留 .git
for path in "${PUBLIC_PATHS[@]}"; do
  [ -e "$ROOT/$path" ] || continue
  mkdir -p "$PUBLIC_CLONE/$(dirname "$path")"
  rsync -a --delete --exclude '.git' "$ROOT/$path" "$PUBLIC_CLONE/$(dirname "$path")/"
done

# 公开仓库不应出现内网目录
if [ -d "$PUBLIC_CLONE/internal" ]; then
  echo "error: internal content leaked into the public checkout" >&2
  exit 1
fi

cd "$PUBLIC_CLONE"
git add -A
if git diff --cached --quiet; then
  echo "==> public repository already up to date"
  exit 0
fi

git -c user.name="$(git -C "$ROOT" config user.name)" \
    -c user.email="$(git -C "$ROOT" config user.email)" \
    commit --quiet -m "$MESSAGE"
git push --quiet origin main
echo "==> public snapshot pushed ($(git rev-parse --short HEAD))"
