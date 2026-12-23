<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 742e0f94e27a -->

# Shelf::as_duration

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
const pluss::Duration& Shelf::as_duration()
```

## What It Does

Exposes the underlying `pluss::Duration` payload directly, by reference. Requires the shelf to hold durations; every other kind raises `pluss::Error`. Same reference contract as [`as_series()`](as_series.md).

## Parameters

`None`

## Returns

`const pluss::Duration&`
    A reference to the duration payload, valid as long as the `Shelf` itself stays alive.

## Errors

Raises `pluss::Error` when the shelf does not hold durations.

## Practical Examples

### Example 1

Convert the current object into the `duration` representation before continuing with another type-specific workflow.

<!-- example: table/reference/shelf/as_duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  try {
    auto out = shelf.as_duration();
    std::cout << out << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf: payload is not Duration
```
<!-- /example -->

### Example 2

A shelf built from durations exposes its `pluss::Duration`.

<!-- example: table/reference/shelf/as_duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = Shelf(pluss::make_duration({"PT1H", "P2D", "PT30M"}));
  const auto& durations = shelf.as_duration();
  std::cout << durations << "\n";
  return 0;
}
```

Output

```text
Duration(shape=[3], dim=1, numel=3)
[ 0 days 01:00:00.000000000, 2 days 00:00:00.000000000, 0 days 00:30:00.000000000 ]
```
<!-- /example -->

### Example 3

An error: a numeric shelf is not a duration shelf.

<!-- example: table/reference/shelf/as_duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  try {
    auto out = shelf.as_duration();
    std::cout << out << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf: payload is not Duration
```
<!-- /example -->

## See Also



<div class="pluss-inline-prev-next">
  <a class="prev-link" href="arrange.html">
    <span class="label">Previous</span>
    <span class="title">arrange</span>
  </a>
  <a class="next-link" href="as_note.html">
    <span class="label">Next</span>
    <span class="title">as_note</span>
  </a>
</div>

