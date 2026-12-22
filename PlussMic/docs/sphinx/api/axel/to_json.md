<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f1d063783034 -->

# Axel::to_json

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
std::string pluss::scribble::Axel::to_json() const
```

## What It Does

Gives the axel as JSON text: its depth, labels and the tracks of each registry. The text shows the shape; to keep the values exactly use [`save`](save.md).

## Parameters

None.

## Returns

A `std::string` holding the JSON.

## Errors

None: an axel declared without a value gives the JSON of an undefined axel.

## Practical Examples

### Example 1

A small axel.

<!-- example: scribble/reference/axel/to_json_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0}))}}),
  });
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Axel",
  "defined": true,
  "depth": 1,
  "labels": false,
  "registries": [
{
  "_type": "Registry",
  "defined": true,
  "nfields": 1,
  "fields": {
    "score": {
  "_type": "Slot",
  "defined": true,
  "size": 2,
  "values": [
    "Series[float64]",
    "Series[float64]"
  ]
}
  }
}
  ]
}
```
<!-- /example -->

### Example 2

With labels.

<!-- example: scribble/reference/axel/to_json_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0}))}}),
  },
      Slot(pluss::make_note({"mon"})));
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Axel",
  "defined": true,
  "depth": 1,
  "labels": true,
  "registries": [
{
  "_type": "Registry",
  "defined": true,
  "nfields": 1,
  "fields": {
    "score": {
  "_type": "Slot",
  "defined": true,
  "size": 2,
  "values": [
    "Series[float64]",
    "Series[float64]"
  ]
}
  }
}
  ]
}
```
<!-- /example -->

### Example 3

An axel with no registries.

<!-- example: scribble/reference/axel/to_json_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Axel",
  "defined": true,
  "depth": 0,
  "labels": false,
  "registries": [
  ]
}
```
<!-- /example -->

### Example 4

An axel declared without a value gives the JSON of an undefined axel.

<!-- example: scribble/reference/axel/to_json_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{ "_type": "Axel", "defined": false }
```
<!-- /example -->

## See Also

- [`save`](save.md): keep the values
- [`to_string`](to_string.md): a text summary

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
