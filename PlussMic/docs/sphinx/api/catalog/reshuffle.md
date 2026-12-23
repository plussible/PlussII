<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 12ed857248d9 -->

# Catalog::reshuffle

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::reshuffle(pluss::kindle::Axis axis = pluss::kindle::Axis::Entry, std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Puts the rows, or the keys, in random order. Use it to randomise either side of the catalog with one call.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Entry` (default) shuffles the rows; `Key` shuffles the order of the keys. |
| `random_state` | A seed; the same seed gives the same order. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

By default the rows are shuffled, as `shuffle` does.

<!-- example: kindle/reference/catalog/reshuffle_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.reshuffle(pluss::kindle::Axis::Entry, 7) << "\n";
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
score                    | Series       | Series[float64]  | 5       | [4, 1, 5, ..., 1]                                
visits                   | Series       | Series[float64]  | 5       | [30, 40, 50, ..., 20]                            
========================================================================================================================
```
<!-- /example -->

### Example 2

With `Key` the keys are put in random order and the rows stay as they are.

<!-- example: kindle/reference/catalog/reshuffle_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto result = data.reshuffle(pluss::kindle::Axis::Key, 3);
  for (const auto& key : result.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
score visits city 
```
<!-- /example -->

### Example 3

Without arguments the rows are shuffled with a seed of the library's choosing.

<!-- example: kindle/reference/catalog/reshuffle_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.reshuffle().nentries() << "\n";
  return 0;
}
```

Output

```text
5
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/reshuffle_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.reshuffle() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reshuffle: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reshuffle: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`shuffle`](shuffle.md): the rows only
- [`reorder`](reorder.md): choose the order of the keys

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="replace.html">
    <span class="label">Previous</span>
    <span class="title">replace</span>
  </a>
  <a class="next-link" href="rfloordiv.html">
    <span class="label">Next</span>
    <span class="title">rfloordiv</span>
  </a>
</div>
