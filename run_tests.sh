#!/bin/bash

# Multiverse-dev Unit Tests Runner
set -e
cd "$(dirname "$0")"

# Colors
G='\033[0;32m' R='\033[0;31m' Y='\033[1;33m' B='\033[0;34m' NC='\033[0m'
ok() { echo -e "${G}✓ $1${NC}"; }
err() { echo -e "${R}✗ $1${NC}"; }
log() { echo -e "${B}$1${NC}"; }

# Show help
if [[ "$1" == "--help" || "$1" == "-h" ]]; then
    echo "Usage: $0 [test_suite] [test_name]"
    echo "Examples:"
    echo "  $0                        # Run all tests"
    echo "  $0 Math                   # Run all tests in Math suite"
    echo "  $0 Math IntegerLogarithm  # Run specific test"
    [ -d "tests" ] && echo "Available: $(find tests -name "*.cpp" | sed 's|tests/||;s|\.cpp||' | tr '\n' ' ')"
    exit 0
fi

# Check arguments
if [ $# -eq 0 ]; then
    log "Building and running all tests"
    TEST_FILTER=""
elif [ $# -eq 1 ]; then
    log "Building and running test suite: $1"
    TEST_FILTER="--gtest_filter=$1.*"
elif [ $# -eq 2 ]; then
    log "Building and running test: $1.$2"
    TEST_FILTER="--gtest_filter=$1.$2"
else
    echo "Error: Too many arguments"
    echo "Usage: $0 [test_suite] [test_name]"
    echo "Use --help for more info"
    exit 1
fi

# Build project
[ ! -d "build" ] && mkdir -p build
cd build
if cmake -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DMADRONA_ENABLE_TESTS=ON .. &>/dev/null && make -j$(nproc) &>/dev/null; then
    cd ..
    # Run GoogleTest
    if [ -f "build/tests/multiverse_tests" ]; then
        log "Running GoogleTest..."
        cd build
        if ./tests/multiverse_tests $TEST_FILTER; then
            ok "Test passed!"
        else
            err "Test failed"
            exit 1
        fi
        cd ..
    else
        err "Test executable not found"
        exit 1
    fi
else
    cd ..
    err "Build failed"
    exit 1
fi