<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4850fd440071 -->

# Axel::load

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
static pluss::scribble::Axel pluss::scribble::Axel::load(std::string_view filepath)
```

## What It Does

Reads an axel written by [`save`](save.md). The values, the labels and the ragged shape come back exactly.

## Parameters

| Parameter | Meaning |
|---|---|
| `filepath` | The file to read. |

## Returns

An `Axel`.

## Errors

Raises `pluss::Error` when the file is missing or is not a saved axel.

## Practical Examples

### Example 1

Read back what was saved.

<!-- example: scribble/reference/axel/load_1.cpp -->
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
  data.save("axel.snapshot");
  std::cout << Axel::load("axel.snapshot") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Axel
------------------------------------------------------------------------------------------------------------------------
fact             | value
------------------------------------------------------------------------------------------------------------------------
depth            | 2 registries
fields           | 2 each
states per field | 3 each
field names      | the same in every registry
ptypes           | Series × 4
depth labels     | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Labels come back.

<!-- example: scribble/reference/axel/load_2.cpp -->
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
  data.save("axel.snapshot");
  std::cout << Axel::load("axel.snapshot").labels().value() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
2  wed
ptype: Note
```
<!-- /example -->

### Example 3

An error: a file that is not there.

<!-- example: scribble/reference/axel/load_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  try {
    std::cout << Axel::load("missing.snapshot") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load: Axel::load: failed to open file 'missing.snapshot'
```
<!-- /example -->

### Example 4

An error: a file that is not a saved axel.

<!-- example: scribble/reference/axel/load_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

using pluss::scribble::Axel;

int main() {
  std::ofstream("other.txt") << "hello";
  try {
    std::cout << Axel::load("other.txt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load: Axel::load: truncated snapshot
```
<!-- /example -->

## See Also

- [`save`](save.md): write it

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="labels.html">
    <span class="label">Previous</span>
    <span class="title">labels</span>
  </a>
  <a class="next-link" href="loc.html">
    <span class="label">Next</span>
    <span class="title">loc</span>
  </a>
</div>
