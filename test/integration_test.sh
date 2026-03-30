#!/bin/bash
set -e

BINARY="${1:-./build/tree-sitter}"
TEST_DIR="/tmp/tree-sitter-test-$$"

echo "Running integration tests with: $BINARY"
echo ""

cleanup() {
    rm -rf "$TEST_DIR"
}
trap cleanup EXIT

mkdir -p "$TEST_DIR"
cd "$TEST_DIR"

echo "Test 1: Version command"
$BINARY --version
echo "  ✓ Version command works"
echo ""

echo "Test 2: Init command"
$BINARY init my-test-lang
test -f my-test-lang/grammar.js || { echo "✗ grammar.js not created"; exit 1; }
test -f my-test-lang/package.json || { echo "✗ package.json not created"; exit 1; }
test -d my-test-lang/test/corpus || { echo "✗ test/corpus directory not created"; exit 1; }
echo "  ✓ Init command works"
echo ""

echo "Test 3: Help command"
$BINARY --help > /dev/null
echo "  ✓ Help command works"
echo ""

echo "Test 4: Complete command"
$BINARY complete bash > /dev/null
$BINARY complete zsh > /dev/null
$BINARY complete fish > /dev/null
echo "  ✓ Complete command works for all shells"
echo ""

echo "Test 5: Init-config command"
CONFIG_DIR="$TEST_DIR/.tree-sitter-config"
TREE_SITTER_CONFIG="$CONFIG_DIR" $BINARY init-config
test -f "$CONFIG_DIR/config.json" || { echo "✗ config.json not created"; exit 1; }
echo "  ✓ Init-config command works"
echo ""

echo "Test 6: Version bump (in grammar directory)"
cd my-test-lang
echo '{"name":"test","version":"1.0.0"}' > package.json
$BINARY version | grep -q "1.0.0" || { echo "✗ Version not displayed"; exit 1; }
$BINARY version --bump --type patch
$BINARY version | grep -q "1.0.1" || { echo "✗ Version not bumped"; exit 1; }
echo "  ✓ Version command works"
echo ""

echo "Test 7: Dump-languages command"
$BINARY dump-languages > /dev/null
echo "  ✓ Dump-languages command works"
echo ""

echo ""
echo "✓ All integration tests passed!"
