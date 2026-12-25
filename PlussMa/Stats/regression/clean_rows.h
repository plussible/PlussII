#pragma once

#include "CodeM/core/Errors.h"
#include "pluss/codem/codem.h"
#include "pluss/codem/series_factory.h"

#include <cstdint>
#include <string>

namespace pluss::subsp::stats::regression::detail {

// The rows a fit used, rebuilt from the inputs it was given: a row is used when y, every x, the weight and the offset are finite and the
// weight is above zero. A report that works row by row needs the same rows as the fit.
struct UsedRows {
  pluss::Series y = pluss::series::undefined();       // [n]
  pluss::Series x = pluss::series::undefined();       // [n, p]
  pluss::Series weight = pluss::series::undefined();  // [n]
  pluss::Series offset = pluss::series::undefined();  // [n]
  std::int64_t n = 0;
};

inline UsedRows used_rows(const pluss::Series& y, const pluss::Series& x, const pluss::Series& weights, const pluss::Series& offset,
                          const char* op) {
  const auto cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(x.platform());
  const auto flat = [&](const pluss::Series& v) { return v.to(cfg.platform, cfg.dtype).reshape({v.numel()}).contiguous(); };
  const pluss::Series yv = flat(y);
  const std::int64_t n = yv.numel();
  const pluss::Series xm = x.sizes().size() == 1 ? x.to(cfg.platform, cfg.dtype).reshape({n, 1}).contiguous()
                                                 : x.to(cfg.platform, cfg.dtype).contiguous();
  PLUSS_CHECK(xm.sizes().size() == 2 && xm.sizes()[0] == n, std::string(op) + ": y and x must have the same number of rows");
  const pluss::Series w = weights.defined() ? flat(weights) : pluss::series::ones({n}, cfg);
  const pluss::Series o = offset.defined() ? flat(offset) : pluss::series::zeros({n}, cfg);
  PLUSS_CHECK(w.numel() == n && o.numel() == n, std::string(op) + ": weights and offset must have one value per row");
  const pluss::Series ok = yv.isfinite().logical_and(xm.isfinite().all(1, false)).logical_and(w.isfinite()).logical_and(o.isfinite()).logical_and(w.gt(0.0));
  const std::int64_t used = static_cast<std::int64_t>(ok.to(pluss::ScalarType::Float64).sum().item<double>() + 0.5);
  PLUSS_CHECK(used > 0, std::string(op) + ": no rows are left");
  const pluss::Series idx = ok.nonzero().reshape({used}).to(cfg.platform, pluss::ScalarType::Int64);
  return UsedRows{yv.index_select(0, idx), xm.index_select(0, idx), w.index_select(0, idx), o.index_select(0, idx), used};
}

}  // namespace pluss::subsp::stats::regression::detail
