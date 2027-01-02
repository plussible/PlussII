<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f1d063783034 -->

# Slot::to_json

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
std::string pluss::scribble::Slot::to_json() const
```

## What It Does

Returns a JSON description of the slot's state and the type of each cell.
For example, a cell holding a Float64 Series appears as `"Series[float64]"`
and a null cell appears as `null`. The array includes one entry per cell, so
its length grows with the slot. Use [`to_string()`](to_string.md) for a compact
preview of the actual values.

## Parameters

None.

## Returns

A `std::string`.

## Errors

A value declared without data is described as undefined.

## Practical Examples

### Example 1

Numbers.

<!-- example: scribble/reference/slot/to_json_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Slot",
  "defined": true,
  "size": 5,
  "values": [
    "Series[float64]",
    "Series[float64]",
    "Series[float64]",
    "Series[float64]",
    "Series[float64]"
  ]
}
```
<!-- /example -->

### Example 2

Text and missing values.

<!-- example: scribble/reference/slot/to_json_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.to_json() << "\n";
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << gaps.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Slot",
  "defined": true,
  "size": 3,
  "values": [
    "Note[numel=1]",
    "Note[numel=1]",
    "Note[numel=1]"
  ]
}
{
  "_type": "Slot",
  "defined": true,
  "size": 3,
  "values": [
    "Series[float64]",
    null,
    "Series[float64]"
  ]
}
```
<!-- /example -->

### Example 3

The JSON form of a slot lists the type of each cell; print the slot itself to see the values.

<!-- example: scribble/reference/slot/to_json_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig"});
  std::cout << data.to_json() << "\n";
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Slot",
  "defined": true,
  "size": 2,
  "values": [
    "Series[float64]",
    "Note[numel=1]"
  ]
}
0  1.5
1  fig
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 4

A value declared without data says so instead of raising.

<!-- example: scribble/reference/slot/to_json_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{ "_type": "Slot", "defined": false }
```
<!-- /example -->

## See Also

- [`to_string`](to_string.md): the text form
- [`info`](info.md): a short summary

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tl.html">
    <span class="label">Previous</span>
    <span class="title">tl</span>
  </a>
  <a class="next-link" href="to_string.html">
    <span class="label">Next</span>
    <span class="title">to_string</span>
  </a>
</div>
