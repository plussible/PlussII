<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 273d577926cc -->

# Catalog::show

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
void pluss::kindle::Catalog::show(std::ostream& os) const
void pluss::kindle::Catalog::show() const
```

## What It Does

Shows the catalog. With a stream it writes the text to that stream. With no stream it opens the viewer, one card per key, or an inline grid in a notebook, and writes the text to standard output only when no window is available.

## Parameters

| Parameter | Meaning |
|---|---|
| `os` | The stream to write the text to; without it the viewer is used. |

## Returns

Nothing.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Print to standard output.

<!-- example: kindle/reference/catalog/show_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.show(std::cout);
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

With no stream the catalog goes to the viewer, not to standard output, so this run prints nothing here.

<!-- example: kindle/reference/catalog/show_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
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

Print into text.

<!-- example: kindle/reference/catalog/show_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::ostringstream out;
  data.show(out);
  std::cout << out.str().size() << "\n";
  return 0;
}
```

Output

```text
893
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/show_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    data.show();
  } catch (const pluss::Error& e) {
    std::cout << "show: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
show: Catalog::show: catalog undefined
```
<!-- /example -->

## See Also

- [`display`](display.md): print text
- [`to_string`](to_string.md): the same as text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shift.html">
    <span class="label">Previous</span>
    <span class="title">shift</span>
  </a>
  <a class="next-link" href="shownull.html">
    <span class="label">Next</span>
    <span class="title">shownull</span>
  </a>
</div>
