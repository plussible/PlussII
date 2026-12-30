#include "MSharp/CpuBudget.h"
#include <cstdlib>
#include <thread>
#if defined(__linux__)
#include <sched.h>
#include <fstream>
#include <string>
#elif defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#include <bit>
#endif

namespace pluss::msharp {
namespace {
#if defined(__linux__)
unsigned linux_quota() {
  unsigned limit = 0;
  auto consider = [&](long long quota, long long period) {
    unsigned n = detail::quota_limit(quota,period);
    if (n && (!limit || n < limit)) limit = n;
  };
  // A child may say "max" while its parent constrains the whole job.
  std::ifstream groups("/proc/self/cgroup");
  std::string line, path;
  while (std::getline(groups,line)) {
    if (line.rfind("0::/",0)==0 && line.find("..")==std::string::npos) path = line.substr(3);
  }
  long long quota, period;
  for (;;) {
    std::ifstream file("/sys/fs/cgroup"+path+"/cpu.max");
    if (file >> quota >> period) consider(quota,period);
    if (path.empty()) break;
    path.resize(path.rfind('/'));
  }
  if (std::ifstream("/sys/fs/cgroup/cpu/cpu.cfs_quota_us") >> quota &&
      std::ifstream("/sys/fs/cgroup/cpu/cpu.cfs_period_us") >> period) consider(quota,period);
  return limit;
}
#endif
CpuBudget detect() noexcept {
  CpuBudget b;
  b.hardware = std::max(1u,std::thread::hardware_concurrency());
  if (const char* value = std::getenv("PLUSS_NUM_THREADS")) b.requested = detail::positive_limit(value);
#if defined(__linux__)
  cpu_set_t cpus;
  if (sched_getaffinity(0,sizeof(cpus),&cpus)==0) b.affinity = CPU_COUNT(&cpus);
  try { b.quota = linux_quota(); } catch (...) {} // procfs may be unavailable
#elif defined(_WIN32)
  DWORD_PTR process = 0, system = 0;
  if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system)) b.affinity = std::popcount(process);
#endif
  return b;
}
}
const CpuBudget& cpu_budget() noexcept {
  static const CpuBudget budget = detect();
  return budget;
}
}
