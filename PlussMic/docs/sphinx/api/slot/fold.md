<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7764ab90bff8 -->

# Slot::fold

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::fold(const std::function<pluss::scribble::Slot(const pluss::scribble::Slot&)>& fn, pluss::table::ResultShape shape = pluss::table::ResultShape::Reduce) const
```

## What It Does

Passes the whole slot to your function and checks the shape of what comes back. Use it to write a named reduction, or a step in a chain that must keep its length.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function that receives the `Slot` and returns a `Slot`. |
| `shape` | The shape the result must have: `Reduce` (default) one value, `Preserve` the input length, `Expand` or `Infer` any length. From `pluss::table::ResultShape`. |

## Returns

The `Slot` your function returned.

## Errors

Raises `pluss::Error` when the function is empty or the result does not have the requested shape.

## Practical Examples

### Example 1

A function that reduces the data to one value, which the default shape requires.

<!-- example: scribble/reference/slot/fold_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto last = data.fold([](const Slot& x) { return x.tail(1); });
  std::cout << last << "\n";
  return 0;
}
```

Output

```text
0  5
ptype: Series
```
<!-- /example -->

### Example 2

`Preserve` requires a result of the same length; `Expand` and `Infer` accept any length.

<!-- example: scribble/reference/slot/fold_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto reversed = data.fold([](const Slot& x) { return x.sort(false); }, pluss::table::ResultShape::Preserve);
  std::cout << "Preserve\n" << reversed << "\n";
  const auto two = data.fold([](const Slot& x) { return x.head(2); }, pluss::table::ResultShape::Expand);
  std::cout << "Expand\n" << two << "\n";
  const auto three = data.fold([](const Slot& x) { return x.head(3); }, pluss::table::ResultShape::Infer);
  std::cout << "Infer\n" << three << "\n";
  return 0;
}
```

Output

```text
Preserve
0  5
1  4
2  3
3  1
4  1
ptype: Series

Expand
0  3
1  1
ptype: Series

Infer
0  3
1  1
2  4
ptype: Series
```
<!-- /example -->

### Example 3

`Reduce` may also be written out.

<!-- example: scribble/reference/slot/fold_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto first = data.fold([](const Slot& x) { return x.head(1); }, pluss::table::ResultShape::Reduce);
  std::cout << first << "\n";
  return 0;
}
```

Output

```text
0  3
ptype: Series
```
<!-- /example -->

### Example 4

An error: the default shape is `Reduce`, so the result must hold one value.

<!-- example: scribble/reference/slot/fold_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    const auto two = data.fold([](const Slot& x) { return x.head(2); });
    std::cout << two << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fold: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fold: Slot::fold: Reduce requires one value
```
<!-- /example -->

## See Also

- [`flow`](flow.md): pass through a function without a shape check
- [`transform`](transform.md): the same call under another name
- [`map`](map.md): a function of each value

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
