#!/bin/bash
set -e

# Check all C/C++ files for formatting violations
FILES=$(find main/ mocks/ test/ -path '*/build' -prune -o -type f \( -name '*.cpp' -o -name '*.h' \) -print | sort)

FAILED=0
for f in $FILES; do
    if ! clang-format --dry-run --Werror "$f" 2>/dev/null; then
        echo "  needs formatting: $f"
        FAILED=1
    fi
done

if [ "$FAILED" = "1" ]; then
    echo ""
    echo "Formatting check failed. Run: clang-format -i <file> to fix, or install the pre-commit hook:"
    echo "  git config core.hooksPath .githooks"
    exit 1
fi

echo "All files formatted correctly."
