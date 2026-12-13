// Trains a small convolutional network on a folder of pictures, from the image files to the test accuracy.

#include <pluss/ai/insight.h>
#include <pluss/nn.h>
#include <pluss/pluss.h>

#include <iostream>

#include "shapes_data.h"

namespace nn = pluss::nn;
namespace insight = pluss::ai::insight;

int main() {
  shapes::write("shapes_data/train", 600, 1);  // your own pictures go here, one subfolder per class
  shapes::write("shapes_data/test", 150, 2);

  const auto platform = nn::best_platform();
  const insight::ImageFolder train("shapes_data/train", {.mode = insight::ImageReadMode::Gray});
  const insight::ImageFolder test("shapes_data/test", {.mode = insight::ImageReadMode::Gray});
  pluss::loader::DataLoader batches(train, {.batch_size = 32, .shuffle = true, .target_platform = platform});
  pluss::loader::DataLoader held_out(test, {.batch_size = 64, .target_platform = platform});

  nn::Schedule model(nn::Conv2d(1, 8, 5), nn::ReLU(), nn::MaxPool2d(2),
                     nn::Conv2d(8, 16, 5), nn::ReLU(),
                     nn::AdaptiveMaxPool2d(1), nn::Flatten(),
                     nn::Fusion(16, 3));
  model->to(platform);
  nn::optim::Adam optimizer(model->parameters(), {.learning_rate = 0.02});

  for (int epoch = 1; epoch <= 8; ++epoch) {
    double total = 0;
    for (const auto& batch : batches) {
      const auto loss = nn::losses::CrossEntropy(model->forward(batch.x()), batch.y());
      optimizer.clear();
      loss.reverse();
      optimizer.step();
      total += loss.item<float>();
    }
    std::cout << "epoch " << epoch << "  loss " << total / static_cast<double>(batches.batch_count())
              << "  test accuracy " << nn::accuracy(model, held_out) << "\n";
  }
}
