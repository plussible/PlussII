<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a6190da54eb0 -->

# Axel::tabelize

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::scribble::Axel::tabelize() const
pluss::table::Atlas pluss::scribble::Axel::tabelize(const pluss::kindle::TabelizePolicy& policy) const
```

## What It Does

Converts the axel to an `Atlas`: a stack of data frames of the same shape. The default policy is `Align::Strict`, so the conversion succeeds only when every registry is rectangular and the registries agree; padding is opt-in. With `Align::Outer` the tracks of a registry and the registries themselves are padded to the longest, with `Align::Inner` they are cut to the shortest, and the fill is the one the policy names; alignment and filling are explicit choices made through a `TabelizePolicy`, never a side effect.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | A `TabelizePolicy`; its fields are listed below. |

### TabelizePolicy fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `align` | `Align` | `Strict (for this method)` | `Strict` refuses registries whose tracks differ in length; `Inner` keeps the shortest length; `Outer` pads to the longest; `Left` and `Right` align to the first or last track. Change it for ragged data. |
| `align_by` | `AlignBy` | `Label` | `Label` matches states by their labels where there are labels; `Pos` matches by place. |
| `fill` | `FillPolicy` | `Null` | What pads an absent state: `Null`, `Scalar` (with `fill_scalar` or `fills`), `ForwardFill`, `BackwardFill`, `Interpolate`. |
| `fill_scalar` | `std::optional<FillValue>` | `none` | The value that pads every track under `FillPolicy::Scalar`. |
| `fills` | `std::unordered_map<std::string, FillValue>` | `empty` | A padding value per track; takes precedence over `fill_scalar` for that track. |
| `dtype` | `DTypePolicy` | `BestEffort` | How the type of a padded track is chosen. |
| `collision` | `CollisionPolicy` | `Error` | What happens when two states carry the same label. |
| `anchor` | `std::optional<std::string>` | `none` | The track whose labels the others align to. |
| `include_label_feature` | `bool` | `false` | True adds the state label as a feature (column) named by `label_feature`. |
| `label_feature` | `std::string` | `"label"` | The name of that added feature. |

## Returns

A `pluss::table::Atlas` with one frame for each registry; the depth labels become the Atlas depth labels.

## Errors

Raises `pluss::Error` when the policy is `Strict` and a registry is ragged or the registries differ, and when the axel was declared without a value.

## Practical Examples

### Example 1

A rectangular stack converts as it is.

<!-- example: scribble/reference/axel/tabelize_1.cpp -->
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
  std::cout << data.tabelize() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Tracks of different lengths inside each registry, padded with `Align::Outer` so every frame is as long as the longest.

<!-- example: scribble/reference/axel/tabelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0}))}}),
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 3

`Align::Inner` keeps only the states every track has.

<!-- example: scribble/reference/axel/tabelize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0}))}}),
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Inner;
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 2 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 4

`FillPolicy::Scalar` pads with a chosen value instead of a missing cell.

<!-- example: scribble/reference/axel/tabelize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0}))}}),
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  policy.fill = pluss::kindle::FillPolicy::Scalar;
  policy.fill_scalar = pluss::mic::FillValue(0.0);
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 5

`FillPolicy::ForwardFill` pads with the last present value.

<!-- example: scribble/reference/axel/tabelize_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0}))}}),
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  policy.fill = pluss::kindle::FillPolicy::ForwardFill;
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 6

Depth labels are carried to the Atlas.

<!-- example: scribble/reference/axel/tabelize_6.cpp -->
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
  std::cout << data.tabelize() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 3 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 6
depth labels  | Note: mon to wed
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: the default policy refuses tracks of different lengths.

<!-- example: scribble/reference/axel/tabelize_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0}))}}),
  });
  try {
    std::cout << data.tabelize() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tabelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tabelize: Axel::tabelize: the tracks differ in length or labels, and padding is opt-in. Pad with nulls by tabelize({.align = Align::Outer}), with a value by adding .fill = FillPolicy::Scalar and .fill_scalar, or pass a RaggedPolicy with absent = Null or Fill
```
<!-- /example -->

### Example 8

Registries of different lengths: `Align::Outer` pads every registry to the longest.

<!-- example: scribble/reference/axel/tabelize_8.cpp -->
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
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 9

Registries of different lengths: `Align::Inner` cuts every registry to the shortest.

<!-- example: scribble/reference/axel/tabelize_9.cpp -->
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
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Inner;
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 2 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 10

Padding across registries with a chosen value.

<!-- example: scribble/reference/axel/tabelize_10.cpp -->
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
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  policy.fill = pluss::kindle::FillPolicy::Scalar;
  policy.fill_scalar = pluss::mic::FillValue(0.0);
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 11

An error: registries of different lengths are not padded unless the policy says so.

<!-- example: scribble/reference/axel/tabelize_11.cpp -->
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
  try {
    std::cout << data.tabelize() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tabelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tabelize: Axel::tabelize: the registries have different state counts (2 to 3); padding is opt-in. Pass a TabelizePolicy with align Outer to pad every registry to the longest (and a fill), or Inner to cut every registry to the shortest.
```
<!-- /example -->

### Example 12

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/tabelize_12.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tabelize() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tabelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tabelize: Axel::tabelize: axel undefined
```
<!-- /example -->

## See Also

- [`registry`](registry.md): one registry of the stack

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sum_depth.html">
    <span class="label">Previous</span>
    <span class="title">sum_depth</span>
  </a>
  <a class="next-link" href="tail.html">
    <span class="label">Next</span>
    <span class="title">tail</span>
  </a>
</div>
