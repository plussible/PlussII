#!/usr/bin/env bash
# Run from the Pluss source root on an allocated Linux host.
set -euo pipefail
cli=${PLUSS_CLI:-tool/pluss}
build=${PLUSS_BUILD:-build_cpu}
run() { "$cli" run --target "$1" --release --build-dir "$build"; }
grep -E 'Cpus_allowed_list|Mems_allowed_list' /proc/self/status
cat /proc/self/cgroup
if [[ -r /sys/fs/cgroup/cpu.max ]]; then cat /sys/fs/cgroup/cpu.max; fi
for n in 1 2 4 8 0; do
  PLUSS_NUM_THREADS=$n run plussqit_msharp_tests
  PLUSS_NUM_THREADS=$n run series_msharp
done
if command -v taskset >/dev/null; then
  cpu=$(awk '/Cpus_allowed_list/{print $2}' /proc/self/status |cut -d, -f1|cut -d- -f1)
  taskset -c "$cpu" "$cli" run --target plussqit_msharp_tests --release --build-dir "$build" | grep 'budget=1$'
fi
if command -v numactl >/dev/null; then
  numactl --hardware
  # Relative node IDs respect the job allocation. Preserve default memory policy.
  for node in +0 all; do
    echo "CPU node binding $node"
    numactl --cpunodebind="$node" "$cli" run --target series_msharp --release --build-dir "$build"
  done
fi
