#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>

// make() refuses options that would change nothing: only the deterministic
// schedule and the uncached run exist.
int main() {
  namespace lymph = pluss::ai::lymph;
  namespace workflow = lymph::workflow;

  workflow::WorkflowOptions adaptive{};
  adaptive.schedule = workflow::WorkflowSchedule::Adaptive;
  try {
    (void)workflow::make(workflow::Policy{}, std::vector<workflow::WorkflowBranchSpec>{}, adaptive);
  } catch (const pluss::Error& e) {
    std::cout << "schedule: " << e.message() << "\n";
  }

  workflow::WorkflowOptions cached{};
  cached.cache = workflow::WorkflowCache::Stage;
  try {
    (void)workflow::make(workflow::Policy{}, std::vector<workflow::WorkflowBranchSpec>{}, cached);
  } catch (const pluss::Error& e) {
    std::cout << "cache: " << e.message() << "\n";
  }
  return 0;
}
