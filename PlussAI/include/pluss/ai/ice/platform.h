#pragma once

#include "pluss/ai/compute.h"

// Ice chooses its platform with pluss::ai's rule (compute.h). pluss::ai::ice::Model::learn() moves both the model and
// the training data to the resolved platform for you. There is no way to select a specific GPU by index, and no
// distributed or multi-GPU training (see PlussAI/Ice/ICE_BLUEPRINT.md).
namespace pluss::ai::ice {

using ::pluss::ai::resolve_platform;
using ::pluss::ai::TrainPlatform;

}  // namespace pluss::ai::ice
