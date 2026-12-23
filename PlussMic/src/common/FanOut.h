#pragma once

// Whether independent pieces of work (the fields of a registry, the keys of a catalog) are worth running side by side
// with pluss::tils::parfor. One rule for every PlussMic caller, from measurements (10 threads, best of seven; a
// reduction, a binary operation and a plain loop over the pieces compared). Callers must also make sure no two
// pieces share state that threads would race on (Registry: a Slot's caches).

#include <algorithm>
#include <cstdint>

#include <pluss/tils/kit/parallel.h>

namespace pluss::mic {

// A Series operation spreads its own work over the cores from about this many elements (the threshold CodeM's kernels
// use, 2^20); below it, pieces are worth running side by side.
inline constexpr std::int64_t kSeriesParallelCells = std::int64_t{1} << 20;
// Handing a piece to another thread costs about what reducing this many cells costs (measured: 400 pieces of 1,000 to
// 4,000 cells ran slower side by side, of 16,000 or more faster), so a piece must average more than this to pay.
inline constexpr std::int64_t kFanOutMinPieceCells = std::int64_t{1} << 13;
// Waking the pool has a fixed cost that about this many cells in all repay (2 to 4 pieces of 100,000 ran slower side by
// side, 8 or more faster).
inline constexpr std::int64_t kFanOutMinCells = std::int64_t{1} << 19;

// `count` independent pieces holding `total` cells, the biggest `biggest`: run them side by side?
inline bool fan_out_worth(std::int64_t count, std::int64_t total, std::int64_t biggest) {
  if (count < 2 || total < kFanOutMinCells || total / count < kFanOutMinPieceCells) return false;
  // Pieces too small for a Series operation to spread by itself gain from running side by side; so do any pieces when
  // there are enough to keep every core busy (each then runs on its own thread).
  return biggest < kSeriesParallelCells || count >= pluss::tils::threads();
}

// A reduction over `rows` rows into `groups` result cells can be cut into row pieces, each filling its own partial result,
// merged at the end. Pieces pay when the rows repay waking the pool (kFanOutMinCells) and when the partial results are small
// next to the rows they cover (each piece holds `groups` cells; a piece must cover this many rows per cell, or the merge
// costs what the split saves). Returns the number of pieces: 1 means run the plain loop.
inline constexpr std::int64_t kPartialRowsPerCell = 8;
inline std::int64_t row_pieces(std::int64_t rows, std::int64_t groups) {
  const auto threads = pluss::tils::threads();
  if (threads < 2 || rows < kFanOutMinCells) return 1;
  const auto by_cells = rows / std::max<std::int64_t>(1, groups * kPartialRowsPerCell);
  return std::max<std::int64_t>(1, std::min(threads, by_cells));
}

// Runs body(begin, end) over `pieces` runs of rows that together cover [0, rows), side by side when pieces > 1.
template <class Body>
inline void for_row_pieces(std::int64_t rows, std::int64_t pieces, Body&& body) {
  const auto per = (rows + pieces - 1) / std::max<std::int64_t>(1, pieces);
  if (pieces <= 1) {
    body(std::int64_t{0}, rows);
    return;
  }
  pluss::tils::parfor(pieces, [&](std::int64_t piece) { body(piece * per, std::min(rows, (piece + 1) * per)); });
}

// Runs body(i) for i in [0, count): side by side when fan_out_worth says so for pieces of `total` cells (the biggest `biggest`), else one
// after another. The pieces must not share state that threads would race on.
template <class Body>
inline void for_each_piece(std::int64_t count, std::int64_t total, std::int64_t biggest, Body&& body) {
  if (fan_out_worth(count, total, biggest)) {
    pluss::tils::parfor(count, body);
    return;
  }
  for (std::int64_t i = 0; i < count; ++i) body(i);
}

// Rows whose work costs about a microsecond or more each (a pattern match, a text transform): this many rows repay waking the pool
// (about a millisecond of work), so a run of rows is cut into pieces of at least this size.
inline constexpr std::int64_t kCostlyRowsPerPiece = std::int64_t{1} << 10;
inline std::int64_t costly_row_pieces(std::int64_t rows) {
  const auto threads = pluss::tils::threads();
  return std::max<std::int64_t>(1, std::min(threads, rows / kCostlyRowsPerPiece));
}

}  // namespace pluss::mic
