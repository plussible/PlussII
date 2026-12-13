// Adopted in part from torchvision.
#pragma once

// An object detector: it says where the objects of a picture are and what each one is.
//
// One stage and without anchors, as FCOS (Tian et al., 2019): a ResNet backbone, a
// pyramid of feature maps for objects of different sizes, and at every point of each map a score per class, the
// distances to the four sides of a box, and how central the point is in it. A program that uses it links the vision
// library as well as pluss.

#include "pluss/ai/ice/model.h"
#include "pluss/ai/ice/models/insight/resnet.h"

#include <pluss/ai/insight/datasets.h>
#include <pluss/ai/insight/metrics.h>
#include <pluss/ai/insight/ops.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace pluss::ai::ice::models {

struct DetectorOptions {
  std::int64_t classes = 1;
  std::int64_t channels = 3;
  int depth = 18;            // of the ResNet backbone
  std::int64_t width = 256;  // channels of the pyramid and the head
  int head_layers = 4;
  // Each channel of a picture is normalised by these. Empty: ImageNet's values for three channels, which pretrained
  // backbones expect, and 0.5 and 0.25 otherwise.
  std::vector<double> mean{};
  std::vector<double> deviation{};
};

struct DetectOptions {
  double score = 0.2;                // objects scored lower are left out
  double overlap = 0.6;              // of two boxes of a class overlapping more than this, the better one is kept
  std::int64_t most = 100;           // objects per picture
  std::int64_t candidates = 1000;    // boxes of each map that go into that comparison
};

// Train it with learn() on a insight::DetectionSet (TrainOptions::loss is not used: the detector has its own), with the
// pictures of a set brought to one size by the set's transform.
class Detector final : public Model {
public:
  explicit Detector(DetectorOptions options = {});

  using Model::forward;
  using Model::compute_loss;
  // Pictures [N, channels, height, width], values 0..1, to [N, points, classes + 5]: for every point of every map the
  // class scores (before the sigmoid), the distances in pixels to the left, top, right and bottom of its box, and the
  // centre score. detect() turns this into objects.
  [[nodiscard]] Series forward(const Series& x) const override;
  // The loss of a batch of a DetectionSet: focal loss of the classes, generalized IoU of the boxes and the centre score.
  [[nodiscard]] Series compute_loss(const Series& predictions, const Batch& batch,
                                    const StepContext& ctx) const override;
  [[nodiscard]] StepResult test_step(const Batch& batch, const StepContext& ctx) const override;

  // The objects found in each picture, on the CPU, best first.
  [[nodiscard]] std::vector<::pluss::ai::insight::ops::Objects> detect(const Series& pictures,
                                                                     const DetectOptions& options = {}) const;
  // Mean average precision over a set, the COCO way.
  [[nodiscard]] ::pluss::ai::insight::DetectionMetric::Result evaluate(const ::pluss::ai::insight::DetectionSet& data,
                                                                     std::int64_t batch_size = 8) const;

  // Pretrained ResNet values for the backbone (ResNet::load_pretrained); the rest keeps its fresh values.
  void load_backbone(const std::string& path) { backbone_.load_pretrained(path); }

  [[nodiscard]] const DetectorOptions& options() const noexcept { return options_; }

  struct Head;

private:
  DetectorOptions options_;
  ResNet backbone_;
  std::shared_ptr<pluss::nn::Module> head_;
};

}  // namespace pluss::ai::ice::models
