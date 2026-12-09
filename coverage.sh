#!/usr/bin/env bash
# Отчёт о покрытии кода тестами (gcov + lcov). Нужны GCC/Clang, lcov, Qt6.
# Запуск: ./coverage.sh   ->   build-cov/coverage/index.html
set -euo pipefail

BUILD=build-cov
cmake -S . -B "$BUILD" -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON
cmake --build "$BUILD" -j
lcov --directory "$BUILD" --zerocounters
ctest --test-dir "$BUILD" --output-on-failure

lcov --capture --directory "$BUILD" --output-file "$BUILD/all.info" \
     --ignore-errors mismatch,inconsistent,unused
# Оставляем только логику: без Qt, тестов, автогенерации и GUI-клиента
lcov --remove "$BUILD/all.info" '/usr/*' '*/tests/*' '*_autogen/*' '*/client/*' '*/server/main.cpp' \
     --output-file "$BUILD/filtered.info" --ignore-errors unused
lcov --summary "$BUILD/filtered.info"
genhtml "$BUILD/filtered.info" --output-directory "$BUILD/coverage"
echo "Отчёт: $BUILD/coverage/index.html"
