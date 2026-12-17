<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f1d063783034 -->

# Stream::to_json

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::string pluss::kindle::Stream::to_json() const
```

## What It Does

Gives a JSON form of the stream.

## Parameters

None.

## Returns

A `std::string`.

## Errors

A value declared without data is described as undefined.

## Practical Examples

### Example 1

Numbers.

<!-- example: kindle/reference/stream/to_json_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Stream",
  "defined": true,
  "kind": "Series",
  "dtype": "Series[float64]",
  "size": 5,
  "values": [
    3,
    1,
    4,
    1,
    5
  ]
}
```
<!-- /example -->

### Example 2

Text and missing values.

<!-- example: kindle/reference/stream/to_json_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.to_json() << "\n";
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << gaps.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Stream",
  "defined": true,
  "kind": "Note",
  "dtype": "Note",
  "size": 3,
  "values": [
    "fig",
    "apple",
    "fig"
  ]
}
{
  "_type": "Stream",
  "defined": true,
  "kind": "Series",
  "dtype": "Series[float64]",
  "size": 3,
  "values": [
    3,
    1,
    4
  ],
  "validity": [
    true,
    false,
    true
  ]
}
```
<!-- /example -->

### Example 3

A value declared without data says so instead of raising.

<!-- example: kindle/reference/stream/to_json_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{ "_type": "Stream", "defined": false }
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
  <a class="next-link" href="to_shelf.html">
    <span class="label">Next</span>
    <span class="title">to_shelf</span>
  </a>
</div>
