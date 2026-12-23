<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 79c9e6454c18 -->

# Catalog::unsqueeze

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
Archive pluss::kindle::Catalog::unsqueeze() const
Archive pluss::kindle::Catalog::unsqueeze(const pluss::kindle::Stream& depth_labels) const
```

## What It Does

Wraps a catalog in an `Archive` of depth one. An archive is a stack of catalogs; this is how a catalog enters one.

## Parameters

| Parameter | Meaning |
|---|---|
| `depth_labels` | One label for the depth; without it the depth is numbered. |

## Returns

An `Archive` holding this catalog.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A catalog becomes a one-depth archive.

<!-- example: kindle/reference/catalog/unsqueeze_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"text", Stream(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Stream(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  const auto archive = data.unsqueeze();
  std::cout << archive.depth() << " " << archive.nkeys() << "\n";
  return 0;
}
```

Output

```text
1 3
```
<!-- /example -->

### Example 2

With a label for that depth.

<!-- example: kindle/reference/catalog/unsqueeze_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"text", Stream(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Stream(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  const auto archive = data.unsqueeze(Stream(pluss::make_note({"first"})));
  std::cout << archive.depth() << "\n" << archive.label().values() << "\n";
  return 0;
}
```

Output

```text
1
0  first
ptype: Note
```
<!-- /example -->

### Example 3

The catalog comes back with `squeeze`.

<!-- example: kindle/reference/catalog/unsqueeze_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"text", Stream(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Stream(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  const auto back = data.unsqueeze().squeeze();
  std::cout << back.nkeys() << " " << back.nentries() << "\n";
  return 0;
}
```

Output

```text
3 3
```
<!-- /example -->

### Example 4

An error: the depth label must be one value.

<!-- example: kindle/reference/catalog/unsqueeze_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"text", Stream(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Stream(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  try {
    const auto archive = data.unsqueeze(Stream(pluss::make_note({"a", "b"})));
    std::cout << archive.depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unsqueeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unsqueeze: Catalog::unsqueeze: depth labels must have size 1
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/unsqueeze_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    const auto archive = none.unsqueeze();
    std::cout << archive.depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unsqueeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unsqueeze: Catalog::unsqueeze: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stack`](stack.md): put keys end to end

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unique.html">
    <span class="label">Previous</span>
    <span class="title">unique</span>
  </a>
  <a class="next-link" href="unstack.html">
    <span class="label">Next</span>
    <span class="title">unstack</span>
  </a>
</div>
