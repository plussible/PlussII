<!-- pluss-hand-authored -->

# `pluss::ai::insight::split_objects`

Takes the objects of a batch apart.

## Signature

```cpp
std::vector<pluss::ai::insight::ops::Objects> pluss::ai::insight::split_objects(
    const pluss::Series& objects, const pluss::Series& counts);
```

## What It Does

A batch of a [`DetectionSet`](DetectionSet.md) keeps the objects of all its pictures one after another in `[M, 5]`, and the second field says how many belong to each. This returns each picture's objects, boxes `[n, 4]` and labels `[n]`, ready for [`DetectionMetric::add`](../metrics/DetectionMetric/add.md) or a loss.

## Parameters

`const pluss::Series& objects`
: `[M, 5]`: `class, x1, y1, x2, y2`, the pictures' objects in order.

`const pluss::Series& counts`
: `[N]`: the number of objects of each of the `N` pictures; they add up to `M`.

## Returns

A vector of `N` `ops::Objects`, with an empty `scores`.

## Errors

A `pluss::Error` when `objects` is not `[M, 5]`, `counts` is not one-dimensional, or the counts do not add up to `M`.

## Practical Examples

### Example 1

A batch.

<!-- example: NodeV/reference/datasets/split_objects_1.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Writes `count` PNG pictures of 4 x 6, 1.png, 2.png, ... into `folder`: picture k is flat grey, `step` * k in each channel (40 * k unless said otherwise).
void make_pictures(const std::string& folder, int count, int first = 1, double step = 40.0) {
  std::filesystem::create_directories(folder);
  for (int k = first; k < first + count; ++k) {
    insight::save(folder + "/" + std::to_string(k) + ".png", pluss::series::full({3, 4, 6}, step * k, pluss::ScalarType::UInt8));
  }
}

// Three pictures with YOLO labels: 1 has a cat in the middle, 2 has a dog on the left and a cat on the right, 3 has no label file.
void make_yolo(const std::string& root) {
  make_pictures(root + "/images", 3);
  std::filesystem::create_directories(root + "/labels");
  std::ofstream(root + "/labels/1.txt") << "0 0.5 0.5 0.5 0.5\n";
  std::ofstream(root + "/labels/2.txt") << "1 0.25 0.5 0.5 1.0\n0 0.75 0.5 0.5 1.0\n";
  std::ofstream(root + "/classes.txt") << "cat\ndog\n";
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Three pictures with YOLO labels.
  make_yolo("yolo");
  // Take a batch of three pictures apart again.
  const insight::DetectionFolder data("yolo");
  pluss::loader::DataLoader loader(data, {.batch_size = 3});
  for (const auto& batch : loader) {
    for (const auto& objects : insight::split_objects(batch.at(1), batch.at(2))) std::cout << objects.boxes.size(0) << " objects, classes " << values(objects.labels) << "\n";
  }
}
```

Output

```text
1 objects, classes 0
2 objects, classes 1 0
0 objects, classes
```
<!-- /example -->

### Example 2

By hand.

<!-- example: NodeV/reference/datasets/split_objects_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // By hand: five objects of two pictures, 3 and 2 of them.
  const auto packed = pluss::make_series({0.0f, 1.0f, 1.0f, 3.0f, 3.0f,
                                          1.0f, 0.0f, 0.0f, 2.0f, 2.0f,
                                          0.0f, 4.0f, 4.0f, 6.0f, 6.0f,
                                          2.0f, 1.0f, 2.0f, 5.0f, 6.0f,
                                          1.0f, 0.0f, 0.0f, 1.0f, 1.0f}).reshape({5, 5});
  const auto each = insight::split_objects(packed, pluss::make_series({3, 2}).to(pluss::ScalarType::Int64));
  std::cout << values(each[0].boxes) << " | " << values(each[1].boxes) << "\n";
}
```

Output

```text
1 1 3 3 0 0 2 2 4 4 6 6 | 1 2 5 6 0 0 1 1
```
<!-- /example -->

### Example 3

No objects.

<!-- example: NodeV/reference/datasets/split_objects_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // A picture with no objects has a count of 0 and an empty list.
  const auto packed = pluss::make_series({0.0f, 1.0f, 1.0f, 3.0f, 3.0f}).reshape({1, 5});
  const auto each = insight::split_objects(packed, pluss::make_series({0, 1}).to(pluss::ScalarType::Int64));
  std::cout << each[0].boxes.size(0) << " " << each[1].boxes.size(0) << "\n";
}
```

Output

```text
0 1
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/datasets/split_objects_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  const auto packed = pluss::make_series({0.0f, 1.0f, 1.0f, 3.0f, 3.0f}).reshape({1, 5});
  attempt([&] { (void)insight::split_objects(packed.slice(1, 0, 4), pluss::make_series({1}).to(pluss::ScalarType::Int64)); });
  attempt([&] { (void)insight::split_objects(packed, pluss::make_series({2}).to(pluss::ScalarType::Int64)); });
  attempt([&] { (void)insight::split_objects(packed, pluss::make_series({0}).to(pluss::ScalarType::Int64)); });
}
```

Output

```text
insight::split_objects: expected objects [M, 5] and one count per picture
insight::split_objects: the counts exceed the objects
insight::split_objects: the counts do not account for every object
```
<!-- /example -->

## See Also

- [`DetectionSet`](DetectionSet.md)
- [`ops::Objects`](../ops/Objects.md)
