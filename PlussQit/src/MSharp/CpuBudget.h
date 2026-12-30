#pragma once
#include <algorithm>
#include <charconv>
#include <string_view>

namespace pluss::msharp {
struct CpuBudget {
  unsigned hardware = 1;
  unsigned affinity = 0;
  unsigned quota = 0;
  unsigned requested = 0;
  unsigned workers() const noexcept {
    unsigned n = hardware;
    for (auto limit : {affinity, quota, requested}) if (limit) n = std::min(n,limit);
    return std::max(1u,n);
  }
};
const CpuBudget& cpu_budget() noexcept;

namespace detail {
inline unsigned positive_limit(std::string_view s) noexcept {
  unsigned n = 0;
  if (s.empty()) return 0;
  auto result = std::from_chars(s.data(),s.data()+s.size(),n);
  return result.ec == std::errc{} && result.ptr == s.data()+s.size() ? n : 0;
}
inline unsigned quota_limit(long long quota, long long period) noexcept {
  if (quota <= 0 || period <= 0) return 0;
  // Round fractional allocations down to avoid sustained throttling.
  return static_cast<unsigned>(std::clamp(quota / period,1LL,2147483647LL));
}
}
}
