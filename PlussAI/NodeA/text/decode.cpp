#include "pluss/ai/audible/text.h"

#include <pluss/detail/result_read.h>

namespace pluss::ai::audible {

std::vector<std::vector<std::int64_t>> ctc_decode(const Series& scores, const Series& lengths, std::int64_t blank) {
  PLUSS_CHECK(scores.defined() && scores.dim() == 3, "audible::ctc_decode: expected [N, frames, classes].");
  const std::int64_t rows = scores.size(0), frames = scores.size(1);
  PLUSS_CHECK(!lengths.defined() || (lengths.dim() == 1 && lengths.size(0) == rows),
              "audible::ctc_decode: one length per row.");
  // the output is text, so the winners are read back once
  const ::pluss::detail::ResultRead reading;
  const auto best = scores.argmax(2).reshape({-1}).to(Platform::CPU).items<std::int64_t>();
  std::vector<std::int64_t> counts(static_cast<std::size_t>(rows), frames);
  if (lengths.defined()) counts = lengths.to(ScalarType::Int64).to(Platform::CPU).items<std::int64_t>();

  std::vector<std::vector<std::int64_t>> out(static_cast<std::size_t>(rows));
  for (std::int64_t row = 0; row < rows; ++row) {
    std::int64_t previous = blank;
    for (std::int64_t t = 0; t < std::min(frames, counts[static_cast<std::size_t>(row)]); ++t) {
      const std::int64_t c = best[static_cast<std::size_t>(row * frames + t)];
      if (c != blank && c != previous) out[static_cast<std::size_t>(row)].push_back(c);
      previous = c;
    }
  }
  return out;
}

}  // namespace pluss::ai::audible
