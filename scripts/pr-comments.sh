#!/bin/bash
# Read PR comments from GitHub API (no auth required for public repos)
# Usage:
#   pr-comments.sh <PR_NUMBER>              — list all inline + conversation comments
#   pr-comments.sh <PR_NUMBER> files        — list changed files
#   pr-comments.sh <PR_NUMBER> <COMMENT_ID> — read one comment in full

set -euo pipefail

REPO="MarcusAPPension/test-repo"
PR="${1:?Usage: pr-comments.sh <PR_NUMBER> [files|<COMMENT_ID>]}"
CMD="${2:-all}"
API="https://api.github.com/repos/$REPO"

case "$CMD" in
    all)
        echo "=== Inline file comments ==="
        curl -s "$API/pulls/$PR/comments" | python3 -c "
import sys, json
for c in json.load(sys.stdin):
    line = c.get('line') or c.get('original_line') or '?'
    print(f'#{c[\"id\"]}  {c[\"user\"][\"login\"]}  {c[\"path\"]}:{line}')
    for l in c['body'].splitlines():
        print(f'  {l}')
    print()
"
        echo "=== Conversation comments ==="
        curl -s "$API/issues/$PR/comments" | python3 -c "
import sys, json
for c in json.load(sys.stdin):
    print(f'#{c[\"id\"]}  {c[\"user\"][\"login\"]}')
    for l in c['body'].splitlines():
        print(f'  {l}')
    print()
"
        ;;
    files)
        curl -s "$API/pulls/$PR/files" | python3 -c "
import sys, json
for f in json.load(sys.stdin):
    print(f'{f[\"status\"]:10} +{f[\"additions\"]}/-{f[\"deletions\"]}  {f[\"filename\"]}')
"
        ;;
    *)
        # Treat as comment ID
        curl -s "$API/pulls/comments/$CMD" | python3 -c "
import sys, json
c = json.load(sys.stdin)
line = c.get('line') or c.get('original_line') or '?'
print(f'{c[\"user\"][\"login\"]}  {c[\"path\"]}:{line}')
print()
print(c['body'])
"
        ;;
esac
