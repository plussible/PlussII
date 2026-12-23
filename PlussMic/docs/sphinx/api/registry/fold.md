<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 540656621163 -->

# Registry::fold

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::fold(const std::function<pluss::scribble::Slot(const pluss::scribble::Registry&)>& fn, pluss::table::ResultShape shape = pluss::table::ResultShape::Reduce) const
```

## What It Does

Gives your function the whole registry and checks the shape of the slot it returns.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function of the whole registry. |
| `shape` | `Reduce` (default, one value), `Preserve` (one per state), `Expand`, or `Infer`. |

## Returns

A `Slot`.

## Errors

Raises `pluss::Error` when the function is empty, or when the result does not have the shape asked for.

## Practical Examples

### Example 1

One value for each state.

<!-- example: scribble/reference/registry/fold_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto total = [](const Registry& all) { return all.tracks("score").add(all.tracks("visits")); };
  std::cout << data.fold(total, pluss::table::ResultShape::Preserve) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  34
3  41
4  55
ptype: Series
```
<!-- /example -->

### Example 2

One value for the whole registry.

<!-- example: scribble/reference/registry/fold_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.fold([](const Registry& all) { return Slot(pluss::make_series({all.tracks("score").sum().to_dbl()})); }) << "\n";
  return 0;
}
```

Output

```text
0  14
ptype: Series
```
<!-- /example -->

### Example 3

Let the result decide.

<!-- example: scribble/reference/registry/fold_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto total = [](const Registry& all) { return all.tracks("score").add(all.tracks("visits")); };
  std::cout << data.fold(total, pluss::table::ResultShape::Infer) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  34
3  41
4  55
ptype: Series
```
<!-- /example -->

### Example 4

An error: the shape asked for must be the shape returned.

<!-- example: scribble/reference/registry/fold_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto total = [](const Registry& all) { return all.tracks("score").add(all.tracks("visits")); };
  try {
    std::cout << data.fold(total, pluss::table::ResultShape::Reduce) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fold: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fold: Registry::fold: Reduce requires one value
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/fold_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.fold([](const Registry& all) { return all.tracks("score"); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fold: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fold: Registry::fold: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`flow`](flow.md): a registry result without the check
- [`transform`](transform.md): apply a function to every track

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="flow.html">
    <span class="label">Previous</span>
    <span class="title">flow</span>
  </a>
  <a class="next-link" href="freq.html">
    <span class="label">Next</span>
    <span class="title">freq</span>
  </a>
</div>
