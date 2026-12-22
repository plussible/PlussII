<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: adfc335854d0 -->

# Registry::to_string

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::string pluss::scribble::Registry::to_string() const
```

## What It Does

Gives the text that printing the registry shows.

## Parameters

None.

## Returns

The text as a string.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The registry as text.

<!-- example: scribble/reference/registry/to_string_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Registry",
  "defined": true,
  "nfields": 2,
  "fields": {
    "score": {
      "size": 4,
      "types": {
        "Series": 4
      }
    },
    "visits": {
      "size": 4,
      "types": {
        "Series": 4
      }
    }
  }
}
```
<!-- /example -->

### Example 2

With a title.

<!-- example: scribble/reference/registry/to_string_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.title("Sales").to_string() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Registry",
  "defined": true,
  "nfields": 2,
  "fields": {
    "score": {
      "size": 4,
      "types": {
        "Series": 4
      }
    },
    "visits": {
      "size": 4,
      "types": {
        "Series": 4
      }
    }
  }
}
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/to_string_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "to_string: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
{ "_type": "Registry", "defined": false }
```
<!-- /example -->

## See Also

- [`show`](show.md): print it
- [`info_string`](info_string.md): a summary

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_json.html">
    <span class="label">Previous</span>
    <span class="title">to_json</span>
  </a>
  <a class="next-link" href="top.html">
    <span class="label">Next</span>
    <span class="title">top</span>
  </a>
</div>
