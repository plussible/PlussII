<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 507932cd0d86 -->

# Catalog::payloads

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
PayloadValues pluss::kindle::Catalog::payloads() const
```

## What It Does

Gives the data behind the keys, grouped by kind: the series, the notes, the timelines and the durations, each in key order.

## Parameters

None.

## Returns

A tuple of lists: series, notes, timelines, durations.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The underlying series and notes of the keys, grouped by kind.

<!-- example: kindle/reference/catalog/payloads_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  const auto payloads = data.payloads();
  std::cout << std::get<0>(payloads).size() << " series, " << std::get<1>(payloads).size() << " notes\n";
  return 0;
}
```

Output

```text
1 series, 1 notes
```
<!-- /example -->

### Example 2

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/payloads_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    const auto payloads = data.payloads();
    std::cout << std::get<0>(payloads).size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "payloads: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
payloads: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ptypes`](ptypes.md): the kind of each key
- [`scribbelize`](scribbelize.md): keep the data as a Registry

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="observe.html">
    <span class="label">Previous</span>
    <span class="title">observe</span>
  </a>
  <a class="next-link" href="percentiles.html">
    <span class="label">Next</span>
    <span class="title">percentiles</span>
  </a>
</div>
