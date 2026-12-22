<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d1f2a92a460e -->

# Axel::save

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
void pluss::scribble::Axel::save(std::string_view filepath) const
```

## What It Does

Writes the axel to a file in a versioned form that keeps the values and the ragged shape exactly. [`load`](load.md) reads it back.

## Parameters

| Parameter | Meaning |
|---|---|
| `filepath` | The file to write; an existing file is replaced. |

## Returns

Nothing.

## Errors

Raises `pluss::Error` when the file cannot be written, and when the axel was declared without a value.

## Practical Examples

### Example 1

Save and load it back.

<!-- example: scribble/reference/axel/save_1.cpp -->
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
  std::cout << std::boolalpha << (Axel::load("axel.snapshot").depth() == data.depth()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A labelled axel keeps its labels.

<!-- example: scribble/reference/axel/save_2.cpp -->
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

A ragged axel keeps its shape.

<!-- example: scribble/reference/axel/save_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0}))}}),
  });
  data.save("axel.snapshot");
  const auto [depth, states, fields] = Axel::load("axel.snapshot").shape();
  std::cout << depth << " " << states << " " << fields << "\n";
  return 0;
}
```

Output

```text
2 3 2
```
<!-- /example -->

### Example 4

An error: a folder that does not exist.

<!-- example: scribble/reference/axel/save_4.cpp -->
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
  try {
    data.save("no/such/folder/axel.snapshot");
  } catch (const pluss::Error& e) {
    std::cout << "save: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save: Axel::save: failed to open file 'no/such/folder/axel.snapshot'
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/save_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    data.save("axel.snapshot");
  } catch (const pluss::Error& e) {
    std::cout << "save: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save: Axel::save: axel undefined
```
<!-- /example -->

## See Also

- [`load`](load.md): read it back
- [`to_json`](to_json.md): JSON text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rename.html">
    <span class="label">Previous</span>
    <span class="title">rename</span>
  </a>
  <a class="next-link" href="shape.html">
    <span class="label">Next</span>
    <span class="title">shape</span>
  </a>
</div>
