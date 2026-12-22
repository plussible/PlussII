<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: adfc335854d0 -->

# Axel::to_string

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
std::string pluss::scribble::Axel::to_string() const
```

## What It Does

Gives the axel as text: a header with the depth, shape and tracks and a preview of each registry. It is what `operator<<` prints.

## Parameters

None.

## Returns

A `std::string`.

## Errors

None: an axel declared without a value gives the text of an undefined axel.

## Practical Examples

### Example 1

The text of a two-date axel.

<!-- example: scribble/reference/axel/to_string_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Axel",
  "defined": true,
  "depth": 2,
  "labels": false,
  "registries": [
    {
      "index": 0,
      "nfields": 2,
      "fields": [
        "score",
        "visits"
      ],
      "slot_sizes": {
        "score": 3,
        "visits": 3
      }
    },
    {
      "index": 1,
      "nfields": 2,
      "fields": [
        "score",
        "visits"
      ],
      "slot_sizes": {
        "score": 3,
        "visits": 3
      }
    }
  ]
}
```
<!-- /example -->

### Example 2

The text agrees with `operator<<`.

<!-- example: scribble/reference/axel/to_string_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <sstream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::ostringstream text;
  text << data;
  std::cout << std::boolalpha << (text.str() == data.to_string()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A labelled axel.

<!-- example: scribble/reference/axel/to_string_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
      Registry({{"score", Slot(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Slot(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Slot(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Axel",
  "defined": true,
  "depth": 3,
  "labels": true,
  "label_summary": {
    "size": 3,
    "types": {
      "Note": 3
    }
  },
  "registries": [
    {
      "index": 0,
      "nfields": 2,
      "fields": [
        "score",
        "visits"
      ],
      "slot_sizes": {
        "score": 3,
        "visits": 3
      }
    },
    {
      "index": 1,
      "nfields": 2,
      "fields": [
        "score",
        "visits"
      ],
      "slot_sizes": {
        "score": 3,
        "visits": 3
      }
    },
    {
      "index": 2,
      "nfields": 2,
      "fields": [
        "score",
        "visits"
      ],
      "slot_sizes": {
        "score": 3,
        "visits": 3
      }
    }
  ]
}
```
<!-- /example -->

### Example 4

An axel with no registries.

<!-- example: scribble/reference/axel/to_string_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  std::cout << data.to_string() << "\n";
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

### Example 5

An axel declared without a value gives the text of an undefined axel.

<!-- example: scribble/reference/axel/to_string_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
{ "_type": "Axel", "defined": false }
```
<!-- /example -->

## See Also

- [`show`](show.md): write to a stream or open the viewer

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_json.html">
    <span class="label">Previous</span>
    <span class="title">to_json</span>
  </a>
  <a class="next-link" href="tracks.html">
    <span class="label">Next</span>
    <span class="title">tracks</span>
  </a>
</div>
