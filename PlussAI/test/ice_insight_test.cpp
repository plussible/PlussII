// Ice with pictures: training from folders, saving and reloading, augmenting a picture with its mask, the dataset
// readers and ResNet's pretrained weights. On the CPU, and training on each GPU.
#include <pluss/ai/ice/insight.h>
#include <pluss/pluss.h>
#include <pluss/tils/datasets.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "../examples/NodeV/scenes_data.h"
#include "../examples/NodeV/shapes_data.h"
#include "gpu_places.h"

namespace {

namespace nn = pluss::nn;
namespace ice = pluss::ai::ice;
namespace insight = pluss::ai::insight;
using pluss::ScalarType;
using pluss::Series;
namespace fs = std::filesystem;

int failures = 0;
void check(bool good, const std::string& what) {
  if (!good) {
    std::cout << "FAILED: " << what << std::endl;
    ++failures;
  }
}

double gap(const Series& a, const Series& b) {
  return (a.to(pluss::pCPU).to(ScalarType::Float32) - b.to(pluss::pCPU).to(ScalarType::Float32)).abs().max().item<float>();
}

template <class Call>
bool raises(Call&& call) {
  try {
    call();
  } catch (const pluss::Error&) {
    return true;
  }
  return false;
}

ice::Outline classifier() {
  return ice::Outline(nn::Conv2d(1, 8, 3, {.padding = 1}), nn::BatchNorm(8), nn::ReLU(), nn::MaxPool2d(2),
                      nn::Conv2d(8, 16, 5), nn::ReLU(), nn::AdaptiveMaxPool2d(1), nn::Flatten(), nn::Fusion(16, 3));
}

void training(const fs::path& root, ice::TrainPlatform platform, const std::string& name) {
  const auto mode = insight::ImageReadMode::Gray;
  const ice::insight::Augment augment({ice::insight::hflip(), ice::insight::jitter({.brightness = 0.2})}, 3);
  const insight::ImageFolder train((root / "train").string(), {.mode = mode, .transform = augment});
  const insight::ImageFolder valid((root / "valid").string(), {.mode = mode});
  const ice::TrainOptions options{.learning_rate = 0.02,
                                  .loss = ice::LossKind::CrossEntropy,
                                  .loop_regularization = {.patience = 10, .restore_best_weights = true},
                                  .execution = {.max_epochs = 8, .platform = platform}};
  auto model = classifier();
  model.learn(train, valid, options);
  const auto report = model.assess(valid, options.loss);
  check(report.metric > 0.95, name + ": accuracy " + std::to_string(report.metric));

  const std::string saved = (root / "model").string();
  model.save(saved);
  auto restored = classifier();
  restored.load(saved);
  restored.to(model.schedule()->parameters().front()->platform());
  const Series x = insight::read_input(valid.files().front(), {.mode = mode}).unsqueeze(0);
  check(gap(model.infer(x), restored.infer(x)) == 0.0, name + ": a reloaded model, norm statistics included");
  check(ice::insight::classify(restored, valid.files().front(), train.classes(), {.mode = mode}) == "across",
        name + ": classify");
}

void segmentation(const fs::path& root, ice::TrainPlatform platform, const std::string& name) {
  const auto mode = insight::ImageReadMode::Gray;
  const insight::SegmentationFolder train((root / "train").string(), {.mode = mode});
  const insight::SegmentationFolder valid((root / "valid").string(), {.mode = mode});
  ice::Outline model(nn::Conv2d(1, 16, 3, {.padding = 1}), nn::ReLU(), nn::MaxPool2d(2),
                     nn::Conv2d(16, 16, 3, {.padding = 1}), nn::ReLU(),
                     nn::ConvTranspose2d(16, 16, 2, {.stride = 2}), nn::ReLU(), nn::Conv2d(16, 3, 3, {.padding = 1}));
  const ice::TrainOptions options{.batch_size = 8,
                                  .learning_rate = 0.02,
                                  .loss = ice::LossKind::PixelCrossEntropy,
                                  .execution = {.max_epochs = 6, .platform = platform}};
  model.learn(train, valid, options);
  const auto report = model.assess(valid, options.loss);
  check(report.metric_name == "pixel_accuracy" && report.metric > 0.9, name + ": pixel accuracy " + std::to_string(report.metric));
  check(ice::insight::mean_iou(model, valid, 3) > 0.4, name + ": mean IoU");
  const Series mask = ice::insight::segment(model, valid.files().front(), {.mode = mode});
  check(mask.dim() == 2 && mask.size(0) == 48 && mask.size(1) == 48, name + ": segment gives [height, width]");
}

void paired_augmentation() {
  const Series mask = pluss::series::arange(0, 400, 1).to(ScalarType::Float32).fmod(3.0).reshape({1, 20, 20}).to(ScalarType::UInt8);
  const Series picture = mask.to(ScalarType::Float32);
  const std::initializer_list<ice::insight::Step> steps{ice::insight::hflip(), ice::insight::vflip(),
                                                       ice::insight::rotate(90), ice::insight::crop({16, 16})};
  const ice::insight::Augment first(steps, 5), second(steps, 5);
  for (int i = 0; i < 4; ++i) {
    const auto [moved, moved_mask] = first(picture, mask);
    check(gap(moved, moved_mask) == 0.0, "a mask moves with its picture");
    check(gap(second(picture), moved) == 0.0, "the same seed repeats the sequence");
  }
}

void write_bytes(const fs::path& path, const std::vector<std::uint8_t>& bytes) {
  std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),
                                              static_cast<std::streamsize>(bytes.size()));
}

void dataset_readers(const fs::path& root) {
  fs::create_directories(root);
  // Two 2x2 images and their labels in the IDX format.
  write_bytes(root / "t10k-images-idx3-ubyte", {0, 0, 8, 3, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 51, 102, 153, 204, 255, 0, 0});
  write_bytes(root / "t10k-labels-idx1-ubyte", {0, 0, 8, 1, 0, 0, 0, 2, 7, 3});
  const auto mnist = pluss::datasets::mnist(root, false);
  pluss::loader::DataLoader batches(mnist, {.batch_size = 2});
  for (const auto& batch : batches) {
    check(batch.x().sizes() == std::vector<std::int64_t>({2, 1, 2, 2}) && std::abs(batch.x().sum().item<float>() - 3.0f) < 1e-6f,
          "mnist images are scaled to 0..1");
    check(batch.y().items<std::int64_t>() == std::vector<std::int64_t>({7, 3}), "mnist labels");
  }
  check(raises([&] { pluss::datasets::mnist(root, true); }), "a missing file raises");

  std::vector<std::uint8_t> record{4, 9};  // coarse, fine
  record.resize(2 + 3072, 255);
  write_bytes(root / "test.bin", record);
  const auto cifar = pluss::datasets::cifar100(root, false, [](const Series& x) { return x * 0.5; });
  const auto sample = cifar.get(0);
  check(cifar.size() == 1 && sample.y().items<std::int64_t>() == std::vector<std::int64_t>({9}) &&
            std::abs(sample.x().mean().item<float>() - 0.5f) < 1e-6f,
        "cifar100 takes the fine label and applies the transform");
}

// A .safetensors file of these values.
void write_safetensors(const fs::path& path, const std::vector<nn::Module::SnapshotEntry>& entries) {
  std::string header = "{";
  std::vector<std::uint8_t> values;
  for (const auto& entry : entries) {
    const Series x = entry.value.to(pluss::pCPU).contiguous();
    const std::size_t from = values.size(), bytes = static_cast<std::size_t>(x.numel()) * 4;
    const auto* data = reinterpret_cast<const std::uint8_t*>(x.raw_data());
    values.insert(values.end(), data, data + bytes);
    std::string shape;
    for (const std::int64_t size : x.sizes()) shape += (shape.empty() ? "" : ",") + std::to_string(size);
    header += (header.size() > 1 ? "," : "") + ("\"" + entry.name + "\":{\"dtype\":\"F32\",\"shape\":[" + shape +
                                                 "],\"data_offsets\":[" + std::to_string(from) + "," +
                                                 std::to_string(from + bytes) + "]}");
  }
  header += "}";
  std::vector<std::uint8_t> file;
  for (int i = 0; i < 8; ++i) file.push_back(static_cast<std::uint8_t>((header.size() >> (8 * i)) & 0xff));
  file.insert(file.end(), header.begin(), header.end());
  file.insert(file.end(), values.begin(), values.end());
  write_bytes(path, file);
}

std::int64_t count(ice::models::ResNet& model) {
  std::int64_t total = 0;
  for (const Series* p : model.module().parameters()) total += p->numel();
  return total;
}

void resnet(const fs::path& root) {
  ice::models::ResNet source({.depth = 18});
  check(count(source) == 11689512, "ResNet-18 has torchvision's number of parameters");
  ice::models::ResNet deep({.depth = 50});
  check(count(deep) == 25557032, "ResNet-50 has torchvision's number of parameters");

  auto entries = source.module().snapshot().parameters;
  const auto buffers = source.module().snapshot().buffers;
  entries.insert(entries.end(), buffers.begin(), buffers.end());
  const fs::path weights = root / "resnet18.safetensors";
  write_safetensors(weights, entries);

  const Series x = pluss::series::arange(0, 3 * 64 * 64, 1).to(ScalarType::Float32).sin().reshape({1, 3, 64, 64});
  ice::models::ResNet copy({.depth = 18});
  copy.load_pretrained(weights.string());
  source.eval();
  copy.eval();
  const pluss::DisableGrad no_grad;
  check(gap(source.forward(x), copy.forward(x)) == 0.0, "pretrained weights give the source's outputs");

  ice::models::ResNet ten({.depth = 18, .classes = 10});
  ten.load_pretrained(weights.string());
  ten.eval();
  check(ten.forward(x).size(1) == 10, "another number of classes keeps its own last layer");
  check(raises([&] { ice::models::ResNet({.depth = 34}).load_pretrained(weights.string()); }), "another depth raises");
}

}  // namespace

int main() {
  const fs::path root = fs::temp_directory_path() / "pluss_ice_insight";
  fs::remove_all(root);
  pluss::rng_seed(1);
  shapes::write(root / "shapes" / "train", 300, 1);
  shapes::write(root / "shapes" / "valid", 60, 2);
  scenes::write(root / "scenes" / "train", 160, 1);
  scenes::write(root / "scenes" / "valid", 32, 2);

  paired_augmentation();
  dataset_readers(root / "files");
  resnet(root / "files");
  training(root / "shapes", ice::TrainPlatform::CPU, "cpu");
  segmentation(root / "scenes", ice::TrainPlatform::CPU, "cpu");
  if (!gpu_places::all().empty()) {
    training(root / "shapes", ice::TrainPlatform::GPU, "gpu");
    segmentation(root / "scenes", ice::TrainPlatform::GPU, "gpu");
  }

  fs::remove_all(root);
  std::cout << (failures == 0 ? "ice insight passed" : "FAILED") << std::endl;
  return failures == 0 ? 0 : 1;
}
