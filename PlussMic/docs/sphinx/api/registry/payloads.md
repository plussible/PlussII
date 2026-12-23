<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 662340847551 -->

# Registry::payloads

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::kindle::PayloadValues pluss::scribble::Registry::payloads() const
pluss::kindle::PayloadValues pluss::scribble::Registry::payloads(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the data behind the tracks, grouped by kind: the series, the notes, the timelines and the durations, each in track order.

## Parameters

None.

## Returns

A tuple of lists: series, notes, timelines, durations.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The underlying series and notes of the tracks, grouped by kind.

<!-- example: scribble/reference/registry/payloads_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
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

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/payloads_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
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
payloads: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ptypes`](ptypes.md): the kind of each track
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
