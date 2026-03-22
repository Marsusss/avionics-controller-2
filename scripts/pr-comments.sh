#!/bin/bash
# Read PR comments from GitHub API
# Usage:
#   pr-comments.sh <PR_NUMBER>              — list new inline + conversation comments
#   pr-comments.sh <PR_NUMBER> files        — list changed files
#   pr-comments.sh <PR_NUMBER> <COMMENT_ID> — read one comment in full
#   pr-comments.sh <PR_NUMBER> ack <ID>...  — mark comment IDs as handled
#   pr-comments.sh <PR_NUMBER> all          — show ALL comments (including handled)
#
# Auth: uses `gh api` if available, else GITHUB_TOKEN, else unauthenticated curl.
# Handled comments: tracked in .pr-comments-handled (one ID per line).

set -euo pipefail

REPO="MarcusAPPension/test-repo"
PR="${1:?Usage: pr-comments.sh <PR_NUMBER> [files|all|ack|<COMMENT_ID>]}"
CMD="${2:-new}"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
HANDLED_FILE="$REPO_ROOT/.pr-comments-handled"

# Create handled file if missing
touch "$HANDLED_FILE"

fetch() {
    local url="$1"
    local response

    # Try gh api first (authenticated, 5000 req/hr)
    if command -v gh &>/dev/null; then
        local api_path="${url#https://api.github.com/}"
        response=$(gh api "$api_path" 2>/dev/null) && { echo "$response"; return 0; }
    fi

    # Try curl with GITHUB_TOKEN (authenticated, 5000 req/hr)
    if [[ -n "${GITHUB_TOKEN:-}" ]]; then
        response=$(curl -sf -H "Authorization: token $GITHUB_TOKEN" "$url") && { echo "$response"; return 0; }
    fi

    # Fallback: unauthenticated curl (60 req/hr)
    response=$(curl -sf "$url") || {
        echo "Error: API request failed. Likely rate-limited (60 req/hr unauthenticated)." >&2
        echo "Fix: install gh CLI (apt install gh && gh auth login) or set GITHUB_TOKEN env var." >&2
        exit 1
    }
    echo "$response"
}

API="https://api.github.com/repos/$REPO"

case "$CMD" in
    ack)
        # Mark comment IDs as handled
        shift 2  # skip PR and "ack"
        for id in "$@"; do
            grep -qxF "$id" "$HANDLED_FILE" || echo "$id" >> "$HANDLED_FILE"
        done
        echo "Marked $# comment(s) as handled."
        ;;
    new|all)
        SHOW_ALL=false
        [[ "$CMD" == "all" ]] && SHOW_ALL=true

        # Load handled IDs into a set
        HANDLED_IDS=""
        if [[ -s "$HANDLED_FILE" ]]; then
            HANDLED_IDS=$(cat "$HANDLED_FILE")
        fi

        echo "=== Inline file comments ==="
        fetch "$API/pulls/$PR/comments" | python3 -c "
import sys, json
handled = set(sys.argv[1].split()) if sys.argv[1] else set()
show_all = sys.argv[2] == 'true'
data = json.load(sys.stdin)
if not isinstance(data, list):
    print(data.get('message', 'Unexpected response'), file=sys.stderr); sys.exit(1)
shown = 0
for c in data:
    cid = str(c['id'])
    if not show_all and cid in handled:
        continue
    line = c.get('line') or c.get('original_line') or '?'
    tag = ' [HANDLED]' if cid in handled else ''
    print(f'#{cid}  {c[\"user\"][\"login\"]}  {c[\"path\"]}:{line}{tag}')
    for l in c['body'].splitlines():
        print(f'  {l}')
    print()
    shown += 1
if shown == 0:
    print('  (none)')
" "$HANDLED_IDS" "$SHOW_ALL"

        echo "=== Conversation comments ==="
        fetch "$API/issues/$PR/comments" | python3 -c "
import sys, json
handled = set(sys.argv[1].split()) if sys.argv[1] else set()
show_all = sys.argv[2] == 'true'
data = json.load(sys.stdin)
if not isinstance(data, list):
    print(data.get('message', 'Unexpected response'), file=sys.stderr); sys.exit(1)
shown = 0
for c in data:
    cid = str(c['id'])
    if not show_all and cid in handled:
        continue
    tag = ' [HANDLED]' if cid in handled else ''
    print(f'#{cid}  {c[\"user\"][\"login\"]}{tag}')
    for l in c['body'].splitlines():
        print(f'  {l}')
    print()
    shown += 1
if shown == 0:
    print('  (none)')
" "$HANDLED_IDS" "$SHOW_ALL"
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
