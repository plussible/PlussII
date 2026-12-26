#pragma once

#include <pluss/pluss.h>

#include "05_catalog_ragged_options/chain/chains.h"

namespace daybook {

// A Registry with one state per trading day and mixed fields:
//   date (text), spot (number), n_calls / n_puts (counts), mean_iv (number; missing when the day has no quotes),
//   regime (text, missing on days with no quotes).
pluss::scribble::Registry from_days(const std::vector<chains::Day>& days, std::size_t first, std::size_t count);

// One day's quotes as a RAGGED Registry: call_iv has one state per call quote, put_iv one per put quote (different counts),
// and tag is a text field of its own length.
pluss::scribble::Registry day_quotes(const chains::Day& day);

}  // namespace daybook
