#!/bin/bash
set -e

# Generate compile_commands.json from test build
cd test
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DENABLE_SANITIZERS=OFF > /dev/null 2>&1
cd ..

# Find main source files (not mocks or tests — those intentionally use C conventions)
FILES=$(find main/components/ -name '*.cpp' | sort)

if [ -z "$FILES" ]; then
    echo "No source files to check."
    exit 0
fi

# Run clang-tidy, filtering to only warnings on our own code
FAILED=0
for f in $FILES; do
    OUTPUT=$(clang-tidy -p test/build "$f" 2>&1 | grep "warning:" | grep -v "Suppressed" | grep -v "/mocks/" || true)
    if [ -n "$OUTPUT" ]; then
        echo "--- $f ---"
        echo "$OUTPUT"
        FAILED=1
    fi
done

if [ "$FAILED" = "1" ]; then
    echo ""
    echo "clang-tidy found issues. Fix them or update .clang-tidy to suppress."
    exit 1
fi

echo "clang-tidy: all clean."
