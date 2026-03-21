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

fetch() {
    local response
    response=$(curl -sf "$1") || { echo "Error: API request failed (rate-limited or not found)" >&2; exit 1; }
    echo "$response"
}

case "$CMD" in
    all)
        echo "=== Inline file comments ==="
        fetch "$API/pulls/$PR/comments" | python3 -c "
import sys, json
data = json.load(sys.stdin)
if not isinstance(data, list):
    print(data.get('message', 'Unexpected response'), file=sys.stderr); sys.exit(1)
for c in data:
    line = c.get('line') or c.get('original_line') or '?'
    print(f'#{c[\"id\"]}  {c[\"user\"][\"login\"]}  {c[\"path\"]}:{line}')
    for l in c['body'].splitlines():
        print(f'  {l}')
    print()
"
        echo "=== Conversation comments ==="
        fetch "$API/issues/$PR/comments" | python3 -c "
import sys, json
data = json.load(sys.stdin)
if not isinstance(data, list):
    print(data.get('message', 'Unexpected response'), file=sys.stderr); sys.exit(1)
for c in data:
    print(f'#{c[\"id\"]}  {c[\"user\"][\"login\"]}')
    for l in c['body'].splitlines():
        print(f'  {l}')
    print()
"
        ;;
    files)
        fetch "$API/pulls/$PR/files" | python3 -c "
import sys, json
data = json.load(sys.stdin)
if not isinstance(data, list):
    print(data.get('message', 'Unexpected response'), file=sys.stderr); sys.exit(1)
for f in data:
    print(f'{f[\"status\"]:10} +{f[\"additions\"]}/-{f[\"deletions\"]}  {f[\"filename\"]}')
"
        ;;
    *)
        # Treat as comment ID
        fetch "$API/pulls/comments/$CMD" | python3 -c "
import sys, json
c = json.load(sys.stdin)
if 'message' in c and 'id' not in c:
    print(c['message'], file=sys.stderr); sys.exit(1)
line = c.get('line') or c.get('original_line') or '?'
print(f'{c[\"user\"][\"login\"]}  {c[\"path\"]}:{line}')
print()
print(c['body'])
"
        ;;
esac
