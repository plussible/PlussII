<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 273d577926cc -->

# Axel::show

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
void pluss::scribble::Axel::show(std::ostream& os) const
void pluss::scribble::Axel::show() const
```

## What It Does

Shows the axel. With an output stream it writes the text to that stream. With none it opens the viewer, one registry at a time as a ragged grid, or an inline grid in a notebook, and writes the text to standard output only when no window is available.

## Parameters

| Parameter | Meaning |
|---|---|
| `os` | The output stream to write the text to; without it the viewer is used. |

## Returns

Nothing (`void`).

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Write the text to standard output.

<!-- example: scribble/reference/axel/show_1.cpp -->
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
  data.show(std::cout);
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

With no stream the viewer opens.

<!-- example: scribble/reference/axel/show_2.cpp -->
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
  data.show();
  return 0;
}
```

Output

```text

```
<!-- /example -->

### Example 3

Write to any output stream, here a string buffer.

<!-- example: scribble/reference/axel/show_3.cpp -->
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
      Registry({{"score", Slot(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Slot(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Slot(pluss::make_note({"mon", "tue", "wed"})));
  std::ostringstream text;
  data.show(text);
  std::cout << text.str().size() << "\n";
  return 0;
}
```

Output

```text
705
```
<!-- /example -->

### Example 4

An axel declared without a value shows as undefined.

<!-- example: scribble/reference/axel/show_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  data.show(std::cout);
  std::cout << "\n";
  return 0;
}
```

Output

```text
scribble::Axel <undefined>
```
<!-- /example -->

## See Also

- [`to_string`](to_string.md): the text as a string

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shape.html">
    <span class="label">Previous</span>
    <span class="title">shape</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
