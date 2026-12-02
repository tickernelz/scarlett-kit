#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if git grep -n -I -E '\b(y[a]ng|tid[a]k|unt[u]k|den[g]an|adal[a]h|sud[a]h|bi[s]a|kar[e]na|jik[a]|ak[a]n|d[a]n|ata[u]|da[r]i|pad[a]|dal[a]m|har[u]s|han[y]a)\b' -- . ':!dstorage/zlib' ':!vendor'; then
  echo "language check: the lines above are Indonesian; this repository is English only" >&2
  exit 1
fi
echo "language check: no Indonesian words"
