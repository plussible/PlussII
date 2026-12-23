<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a351618232bc -->

# Shelf::cumsum

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::cumsum(bool skip_nulls = true) const
```

## What It Does

Returns the running (cumulative) sum down the shelf — a thin wrapper for
`scan(ScanStatistic::Sum, skip_nulls)`. See [`Shelf::scan`](scan.md) for the
full mechanics shared by all four running-statistic methods, including exactly
how missing entries are handled under `skip_nulls`, and why the throw message
for a non-numeric shelf reads `"Shelf::scan"` rather than `"Shelf::cumsum"`.

- See [`Shelf::scan`](scan.md) for the full shared mechanics, including the
  identity-substitution behavior underneath `skip_nulls` and the
  `"Shelf::scan"`-branded throw message.
- Restricted to numeric `Series` payloads.

## Parameters

**skip_nulls** (`bool`, default `true`)

`true`: a missing input position stays missing in the output, but later
positions' running sums are unaffected. `false`: a missing input position
makes every subsequent output position missing too. See
[`Shelf::scan`](scan.md) for the full explanation.

## Returns

`Shelf`
    A shelf the same length as the source, holding the running sum at each
    position.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Running sum, no missing entries.

<!-- example: table/reference/shelf/cumsum_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out = values.cumsum();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  30
2  60
3  100
ptype: Series
```
<!-- /example -->

### Example 2

`skip_nulls = true` (the default) — the missing position stays missing, but the sum continues correctly underneath it.

<!-- example: table/reference/shelf/cumsum_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out2 = readings.cumsum();
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  NULL
2  40
3  80
ptype: Series
```
<!-- /example -->

### Example 3

`skip_nulls = false` — the missing position poisons every position after it.

<!-- example: table/reference/shelf/cumsum_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out3 = readings.cumsum(false);
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  NULL
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/cumsum_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.cumsum();
    std::cout << "cumsum: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::cumsum: expected a real numeric Series Shelf
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/cumsum_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    auto out = bad.cumsum();
  } catch (const pluss::Error& e) {
    std::cout << "cumsum: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cumsum: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::sum`](sum.md): the single final total, rather than a running value
  at every position.
- [`Shelf::scan`](scan.md): the general method this wraps.
- [`Shelf::cumprod`](cumprod.md), [`Shelf::cummin`](cummin.md),
  [`Shelf::cummax`](cummax.md): the other three running statistics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cumprod.html">
    <span class="label">Previous</span>
    <span class="title">cumprod</span>
  </a>
  <a class="next-link" href="defined.html">
    <span class="label">Next</span>
    <span class="title">defined</span>
  </a>
</div>

