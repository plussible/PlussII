<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 19bacb69958c -->

# Axel::concat_depth

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::concat_depth(const pluss::scribble::Axel& other) const
```

## What It Does

Joins two axels end to end: the registries of the second follow those of the first. Labels are joined too; both axels carry labels or neither does. An axel with no registries takes the labels of the other.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The axel whose registries follow. |

## Returns

An `Axel` of the depth of both together.

## Errors

Raises `pluss::Error` when only one of the axels has depth labels (label both, or remove them with `label().reset()`), and when an axel was declared without a value.

## Practical Examples

### Example 1

Two unlabelled axels.

<!-- example: scribble/reference/axel/concat_depth_1.cpp -->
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
  const auto joined = data.concat_depth(data);
  std::cout << joined.depth() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 2

Labels are joined with the registries.

<!-- example: scribble/reference/axel/concat_depth_2.cpp -->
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
  const auto joined = data.concat_depth(data);
  std::cout << joined.labels().value() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
2  wed
3  mon
4  tue
5  wed
ptype: Note
```
<!-- /example -->

### Example 3

An axel with no registries adds nothing.

<!-- example: scribble/reference/axel/concat_depth_3.cpp -->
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
  const auto joined = data.concat_depth(Axel(std::vector<Registry>{}));
  std::cout << joined.depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: only one of the axels is labelled, so the labels cannot be joined.

<!-- example: scribble/reference/axel/concat_depth_4.cpp -->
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
  const auto plain = Axel({Registry({{"score", Slot(pluss::make_series({1.0}))}})});
  try {
    std::cout << data.concat_depth(plain).depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "concat_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
concat_depth: Axel::concat_depth: only one of the axels has depth labels; label both (label().set or label().range()) or remove them from the one that has them (label().reset())
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/concat_depth_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.concat_depth(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "concat_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
concat_depth: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`head`](head.md): the first registries
- [`tail`](tail.md): the last registries
- [`slice`](slice.md): a range of registries

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cast.html">
    <span class="label">Previous</span>
    <span class="title">cast</span>
  </a>
  <a class="next-link" href="count_kinds.html">
    <span class="label">Next</span>
    <span class="title">count_kinds</span>
  </a>
</div>
