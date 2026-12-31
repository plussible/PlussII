#pragma once
#include "MSharp/Parallel.h"
#include <algorithm>
#include <cstdint>

namespace pluss::codem::native::cpu {
// Tiles never cross an outer slice. Within a tile the independent columns
// are contiguous, while the original reduction order is preserved per column.
inline constexpr std::int64_t axis_lanes=64;
template<class Fn>
void axis_blocks(std::int64_t outer,std::int64_t width,std::int64_t inner,Fn fn) {
  if (!outer || !inner) return;
  const auto tiles=1+(inner-1)/axis_lanes;
  const auto lanes=std::min(inner,axis_lanes);
  const auto grain=std::max<std::int64_t>(1,32768/lanes/std::max<std::int64_t>(width,1));
  auto body=[&](std::int64_t begin,std::int64_t end) {
    for (auto t=begin;t<end;++t) {
      const auto row=t/tiles, col=(t%tiles)*axis_lanes;
      fn(row*width*inner+col,row*inner+col,std::min(axis_lanes,inner-col));
    }
  };
  if (outer*tiles<=grain) body(0,outer*tiles);
  else pluss::msharp::parallel_for(0,outer*tiles,grain,body);
}
}
