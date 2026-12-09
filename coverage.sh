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
     --ignore-errors mismatch,inconsistent,unused,format,unsupported,empty,negative
# Оставляем только логику: без Qt, тестов, автогенерации и GUI-клиента
lcov --remove "$BUILD/all.info" '/usr/*' '*/tests/*' '*_autogen/*' '*/build-cov/*' '/opt/homebrew/*' '/Library/*' '/Applications/*' '*/client/*' '*/server/main.cpp' \
     --output-file "$BUILD/filtered.info" --ignore-errors mismatch,inconsistent,unused,format,unsupported,empty,negative
lcov --summary "$BUILD/filtered.info" --ignore-errors mismatch,inconsistent,unused,format,unsupported,empty,negative
genhtml "$BUILD/filtered.info" --output-directory "$BUILD/coverage" --ignore-errors mismatch,inconsistent,unused,format,unsupported,empty,negative
echo "Отчёт: $BUILD/coverage/index.html"
