<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0c9beb86cc9a -->

# Archive::tabelize

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::kindle::Archive::tabelize(const pluss::kindle::TabelizePolicy& policy = pluss::kindle::TabelizePolicy{.align = Align::Strict}) const
```

## What It Does

Converts the archive to an `Atlas`: a stack of data frames of the same shape. The default policy is `Align::Strict`, so the conversion succeeds only when every catalog is rectangular and the catalogs agree; padding is opt-in. With `Align::Outer` the keys of a catalog and the catalogs themselves are padded to the longest, with `Align::Inner` they are cut to the shortest, and the fill is the one the policy names; alignment and filling are explicit choices made through a `TabelizePolicy`, never a side effect.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | A `TabelizePolicy`; its fields are listed below. |

### TabelizePolicy fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `align` | `Align` | `Strict (for this method)` | `Strict` refuses catalogs whose keys differ in length; `Inner` keeps the shortest length; `Outer` pads to the longest; `Left` and `Right` align to the first or last key. Change it for ragged data. |
| `align_by` | `AlignBy` | `Label` | `Label` matches records by their labels where there are labels; `Pos` matches by place. |
| `fill` | `FillPolicy` | `Null` | What pads an absent record: `Null`, `Scalar` (with `fill_scalar` or `fills`), `ForwardFill`, `BackwardFill`, `Interpolate`. |
| `fill_scalar` | `std::optional<FillValue>` | `none` | The value that pads every key under `FillPolicy::Scalar`. |
| `fills` | `std::unordered_map<std::string, FillValue>` | `empty` | A padding value per key; takes precedence over `fill_scalar` for that key. |
| `dtype` | `DTypePolicy` | `BestEffort` | How the type of a padded key is chosen. |
| `collision` | `CollisionPolicy` | `Error` | What happens when two records carry the same label. |
| `anchor` | `std::optional<std::string>` | `none` | The key whose labels the others align to. |
| `include_label_feature` | `bool` | `false` | True adds the record label as a feature (column) named by `label_feature`. |
| `label_feature` | `std::string` | `"label"` | The name of that added feature. |

## Returns

A `pluss::table::Atlas` with one frame for each catalog; the depth labels become the Atlas depth labels.

## Errors

Raises `pluss::Error` when the policy is `Strict` and a catalog is ragged or the catalogs differ, and when the archive was declared without a value.

## Practical Examples

### Example 1

A rectangular stack converts as it is.

<!-- example: kindle/reference/archive/tabelize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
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

Keys of different lengths inside each catalog, padded with `Align::Outer` so every frame is as long as the longest.

<!-- example: kindle/reference/archive/tabelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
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

`Align::Inner` keeps only the records every key has.

<!-- example: kindle/reference/archive/tabelize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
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

<!-- example: kindle/reference/archive/tabelize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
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

<!-- example: kindle/reference/archive/tabelize_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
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

<!-- example: kindle/reference/archive/tabelize_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Stream(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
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

An error: the default policy refuses keys of different lengths.

<!-- example: kindle/reference/archive/tabelize_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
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
tabelize: Archive::tabelize: the keys differ in length or labels, and padding is opt-in. Pad with nulls by tabelize({.align = Align::Outer}), with a value by adding .fill = FillPolicy::Scalar and .fill_scalar, or pass a RaggedPolicy with absent = Null or Fill
```
<!-- /example -->

### Example 8

Catalogs of different lengths: `Align::Outer` pads every catalog to the longest.

<!-- example: kindle/reference/archive/tabelize_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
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

Catalogs of different lengths: `Align::Inner` cuts every catalog to the shortest.

<!-- example: kindle/reference/archive/tabelize_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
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

Padding across catalogs with a chosen value.

<!-- example: kindle/reference/archive/tabelize_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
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

An error: catalogs of different lengths are not padded unless the policy says so.

<!-- example: kindle/reference/archive/tabelize_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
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
tabelize: Archive::tabelize: the catalogs have different record counts (2 to 3); padding is opt-in. Pass a TabelizePolicy with align Outer to pad every catalog to the longest (and a fill), or Inner to cut every catalog to the shortest.
```
<!-- /example -->

### Example 12

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/tabelize_12.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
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
tabelize: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`scribbelize`](scribbelize.md): convert to an `Axel`
- [`catalog`](catalog.md): one catalog of the stack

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
