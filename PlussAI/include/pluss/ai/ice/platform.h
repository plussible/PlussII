#pragma once

#include "pluss/ai/compute.h"

// Ice chooses its platform with pluss::ai's rule (compute.h). pluss::ai::ice::Model::learn() moves both the model and
// the training data to the resolved platform for you. There is no way to select a specific GPU by index, and no
// multi-GPU or multi-machine training. Several replicas of a model on one platform of one machine train with
// pluss::ai::nn::parallel::DataParallel.
namespace pluss::ai::ice {

using ::pluss::ai::resolve_platform;
using ::pluss::ai::TrainPlatform;

}  // namespace pluss::ai::ice
