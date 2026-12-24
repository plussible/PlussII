#pragma once

// The one header that turns on PlussII's extra source syntax. A file that includes <pluss/tils/niche.h>
// directly, whether a .cpp file in a project or a notebook cell, is translated by `pluss` before it is
// compiled, and may then write
//
//   let a, b = pluss::make_series({2.0}), pluss::make_note("hi");   // several values at once, `_` drops one
//   let total, average = summary(values);                           // a let function returns several values
//   out.format("{total:>8.1f} {count > 2 ? \"many\" : \"few\"}")    // names and expressions inside the braces
//
// Including <pluss/tils.h> does not turn any of this on, and a file that includes neither is never translated.
// Whatever syntax PlussII adds later joins this header, so one include says "I want the extra syntax".

#include "pluss/tils/kit/output.h"
#include "pluss/tils/let.h"
