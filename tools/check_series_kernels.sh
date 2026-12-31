#!/usr/bin/env bash
# Reuse the package build. Any nonzero test status stops archive qualification.
set -euo pipefail
build="$1"
logs="$2"
shift 2
mkdir -p "$logs"
export PLUSS_NUM_THREADS=2
failed=0
run_check() {
  local target="$1" route="$2"
  shift 2
  if ! PLUSS_CPU_DISPATCH="$route" tool/pluss run --target "plussqit_$target" --release --build-dir "$build" "$@" \
    2>&1 | tee "$logs/$target-$route.log"; then
    echo "Failed $target under $route" >&2
    failed=1
  fi
}
for mode in auto baseline; do
  for target in cpu_dispatch_tests dtype_accuracy math_accuracy reduction_accuracy activation_accuracy; do
    run_check "$target" "$mode" "$@"
  done
done
for target in msharp_tests codem_vector_math_tests codem_autodiff_tests codem_series_torch_parity_tests; do
  run_check "$target" auto "$@"
done
exit "$failed"
