// pluss::loader::DataLoader over a Dataset: samples are read as batches are made, with and without workers.
#include <pluss/core.h>
#include <pluss/tils/kit/data_loader.h>

#include <atomic>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace loader = pluss::loader;

static int failures = 0;
static void expect(bool ok, const std::string& what) {
  std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
  failures += ok ? 0 : 1;
}

// Sample i is [i], labelled 2i; counts how often samples are read.
class Counting final : public loader::Dataset {
public:
  mutable std::atomic<int> reads{0};
  std::int64_t size() const override { return 10; }
  loader::DataBatch get(std::int64_t index) const override {
    ++reads;
    loader::DataBatch sample;
    sample.fields.push_back(pluss::make_series(std::vector<double>{static_cast<double>(index)}, {1}));
    sample.fields.push_back(pluss::make_series(std::vector<double>{2.0 * static_cast<double>(index)}, {1}));
    return sample;
  }
};

static_assert(!std::is_constructible_v<loader::DataLoader, Counting&&>, "a temporary dataset must be refused");

int main() {
  const Counting data;
  loader::DataLoaderOptions options;
  options.batch_size = 4;
  loader::DataLoader plain(data, options);
  expect(data.reads == 0, "making a loader reads no sample");
  expect(plain.sample_count() == 10 && plain.batch_count() == 3, "sample and batch counts come from size()");

  const auto first = plain.batch_at(0);
  expect(data.reads == 4, "a batch reads its own samples only");
  expect(first.x().sizes()[0] == 4 && first.x().sum().item<double>() == 6.0 && first.y().sum().item<double>() == 12.0,
         "the samples are joined field by field");
  expect(plain.batch_at(2).x().sum().item<double>() == 17.0, "the short last batch");

  for (const std::size_t workers : {std::size_t{0}, std::size_t{2}}) {
    options.shuffle = true;
    options.num_workers = workers;
    options.target_dtype = pluss::ScalarType::Float32;
    loader::DataLoader shuffled(data, options);
    data.reads = 0;
    double seen = 0;
    bool cast = true;
    for (const auto& batch : shuffled) {
      cast = cast && batch.x().scalar_type() == pluss::ScalarType::Float32;
      seen += batch.x().sum().item<float>();
    }
    const std::string with = " with " + std::to_string(workers) + " workers";
    expect(seen == 45.0 && data.reads == 10, "an epoch reads every sample once" + with);
    expect(cast, "target_dtype applies to samples read this way" + with);
  }

  loader::DataLoader moved(std::move(plain));
  expect(moved.batch_at(0).x().sum().item<double>() == 6.0, "a moved loader still reads its dataset");
  expect(moved.field_count() == 2, "field_count");

  std::cout << (failures == 0 ? "all passed" : "FAILURES: " + std::to_string(failures)) << "\n";
  return failures == 0 ? 0 : 1;
}
