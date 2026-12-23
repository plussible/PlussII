<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 05e3529342c9 -->

# Shelf::sum

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::sum() const
```

## What It Does

Returns the sum of every observed (non-missing) value in a numeric `Series`
shelf, as a scalar `ShelfValue`. Missing entries are excluded before the sum
is computed, not treated as zero. Restricted to `Series` payloads; every other
kind throws, since "sum" has no defined meaning for `Note`/`Timeline`/`TimeIndex`
data. A shelf whose every entry is missing (or that is empty) also throws —
there is no meaningful sum of zero observations to return.

```{note} printing a ShelfValue directly
`ShelfValue` wraps a one-element payload (a `Series` here). Streaming it
directly — `std::cout << result` — does **not** print a clean bare number: it
prints the full diagnostic form of the underlying `pluss::Series`, including its
shape, dtype, platform, and contiguity metadata ahead of the data. Example 2
below shows the raw form for reference, once, so you know what to expect if
you ever do stream a `ShelfValue` directly.

To pull out a plain host-language scalar instead, reach for `.to_dbl()`,
`.to_int()`, or `.to_str()` — but each of those commits you to a specific
native C++ type, so you need to already know (or assume) what the underlying
scalar is before calling one. `.host()` sidesteps that: it returns a
`ShelfValue::HostAny`, a small tagged union that already knows its own kind
(`Bool`/`Int`/`UInt`/`Double`/`String`/`Time`), and streaming *it* —
`std::cout << result.host()` — prints a clean scalar with no cast or
type-picking required up front. Reach for `.host()` when you just want to
print or forward the value without committing to a type; reach for
`.to_dbl()`/`.to_int()`/`.to_str()` when you specifically need the value as
that native C++ type (e.g. to do further arithmetic on it). Every example on
this page (and across the rest of the reduction methods) uses one of those
four — see Example 3 below for `.host()` specifically.

A related trap: some statistical methods (for example the `StatisticOptions`
overloads of [`var()`](var.md)/[`std()`](std.md)/[`se()`](se.md), and
[`skew()`](skew.md)/[`kurtosis()`](kurtosis.md)/[`corr_with()`](corr_with.md))
return a `ShelfValue` marked *invalid* instead of throwing when there isn't
enough data — but `.to_dbl()`/`.to_int()`/`.to_str()` still hand back whatever
number the underlying arithmetic produced, with no indication it's actually
meaningless. `Series`/`Note`/`Timeline`/`TimeIndex` printing has no concept of
nullness at all — only the wrapping `Shelf`'s own validity mask does. Check
`result.shelf().notnull().as_series().host<bool>()[0]` before trusting a
result from one of those
methods.
```

- Missing entries are excluded before summing — never treated as `0`.
- An empty shelf, or one where every entry is missing, throws `"Shelf::sum on
  an empty (all-null) selection"`.
- Restricted to `Series` payloads; anything else throws `"Shelf::sum is only
  valid for Series payload"`.
- See the callout above for how `ShelfValue` prints — use `.to_dbl()` (or
  `.host()` if you don't want to commit to a native type) for a clean
  numeric result.

## Parameters

`None`

## Returns

`ShelfValue`
    A scalar wrapping the sum, in the source `Series`'s own numeric dtype (or
    its promoted equivalent, following the same numeric promotion rules as the
    underlying `Series::sum()`).

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Sum a numeric shelf, extracting a clean scalar with `.to_dbl()`.

<!-- example: table/reference/shelf/sum_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = scores.sum();
  std::cout << out.to_dbl();
  return 0;
}
```

Output

```text
60
```
<!-- /example -->

### Example 2

Streaming the `ShelfValue` directly prints its full diagnostic representation instead of a bare number.

<!-- example: table/reference/shelf/sum_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = scores.sum();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[60]
```
<!-- /example -->

### Example 3

`.host()` prints a clean scalar too, without needing to know the underlying native type in advance.

<!-- example: table/reference/shelf/sum_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = scores.sum();
  std::cout << out.host();
  return 0;
}
```

Output

```text
60
```
<!-- /example -->

### Example 4

Missing entries are excluded before summing, not treated as zero.

<!-- example: table/reference/shelf/sum_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out2 = with_gap.sum();
  std::cout << out2.to_dbl();
  return 0;
}
```

Output

```text
40
```
<!-- /example -->

### Example 5

A shelf with no observed values throws — there is nothing to sum.

<!-- example: table/reference/shelf/sum_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({10.0, 20.0}),
      pluss::make_series(std::vector<bool>{false, false})
  );
  try {
    auto bad = all_missing.sum();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::sum on an empty (all-null) selection
```
<!-- /example -->

### Example 6

Any non-`Series` payload throws.

<!-- example: table/reference/shelf/sum_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = words.sum();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::sum is only valid for Series payload
```
<!-- /example -->

### Example 7

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/sum_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.sum();
    std::cout << "sum: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::sum is only valid for Series payload
```
<!-- /example -->

### Example 8

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/sum_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.sum();
  } catch (const pluss::Error& e) {
    std::cout << "sum: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sum: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::prod`](prod.md): the multiplicative counterpart.
- [`Shelf::mean`](mean.md): the sum divided by the observed count.
- [`Shelf::cumsum`](cumsum.md): the running sum at every position, instead of
  one final total.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sub.html">
    <span class="label">Previous</span>
    <span class="title">sub</span>
  </a>
  <a class="next-link" href="tail.html">
    <span class="label">Next</span>
    <span class="title">tail</span>
  </a>
</div>

