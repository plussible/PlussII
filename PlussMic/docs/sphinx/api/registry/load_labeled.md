<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 57bfc2145035 -->

# Registry::load_labeled

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::load_labeled(std::string_view filepath, std::string_view label_field, const pluss::loader::ReadCsvOptions& options = {})
```

## What It Does

Reads a CSV file and makes one column the state labels, kept as a track named `_label` while the other columns become tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `filepath` | The file to read. |
| `label_field` | The column to use as labels. |
| `options` | `pluss::loader::ReadCsvOptions` for the read; default none. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The label column is read as a track named `_label`, and its values are the state labels.

<!-- example: scribble/reference/registry/load_labeled_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_csv("registry_demo.csv");
  std::cout << Registry::load_labeled("registry_demo.csv", "city") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 4      | [3, 1, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 2

Read only the first states through the options.

<!-- example: scribble/reference/registry/load_labeled_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_csv("registry_demo.csv");
  pluss::loader::ReadCsvOptions options;
  options.ncases = 2;
  std::cout << Registry::load_labeled("registry_demo.csv", "city", options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 2      | [3, 1]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the label column must exist.

<!-- example: scribble/reference/registry/load_labeled_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_csv("registry_demo.csv");
  try {
    std::cout << Registry::load_labeled("registry_demo.csv", "height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_labeled: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_labeled: Registry::labels().set: unknown track 'height'
```
<!-- /example -->

## See Also

- [`load_csv`](load_csv.md): read without labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_json.html">
    <span class="label">Previous</span>
    <span class="title">load_json</span>
  </a>
  <a class="next-link" href="load_parquet.html">
    <span class="label">Next</span>
    <span class="title">load_parquet</span>
  </a>
</div>
