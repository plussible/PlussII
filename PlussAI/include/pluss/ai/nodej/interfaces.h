#pragma once

#include "pluss/ai/nodej/dataset.h"
#include "MSharp/RangeView.h"

#include <optional>

namespace pluss::ai::nodej {

// Where a fitted model should go, or what type it should compute in. A `dry` pass only asks whether it can, so that a
// model made of several parts moves all of them or none.
struct Placement {
  std::optional<Platform> platform{};
  std::optional<ScalarType> type{};
  bool dry = false;
};

class EstimatorBase {
public:
  virtual ~EstimatorBase() = default;

  [[nodiscard]] virtual TaskKind task_kind() const noexcept = 0;
  [[nodiscard]] virtual bool trained() const noexcept = 0;

  virtual Status learn(const LabeledBatch& batch, const TrainOptions& options = {}) = 0;
  [[nodiscard]] virtual StatusOr<Series> infer(const FeatureBatch& batch, const InferOptions& options = {}) const = 0;
  [[nodiscard]] virtual StatusOr<Series> assess(const LabeledBatch& batch,
                                                const AssessOptions& options = {}) const = 0;

  // Moves what the model learned, or converts it to Float32 or Float64. Data given to the model afterwards must match.
  Status to(Platform platform) { return move_all_({.platform = platform}); }
  Status to(ScalarType type) { return move_all_({.type = type}); }
  virtual Status place(const Placement& where) {
    (void)where;
    return Status::not_implemented("Moving this estimator is not supported yet.");
  }

  [[nodiscard]] virtual StatusOr<std::vector<Series>> dump_state() const {
    return StatusOr<std::vector<Series>>(Status::not_implemented("dump_state() is not supported yet for this estimator."));
  }
  virtual Status load_state(pluss::msharp::RangeView::Series state) {
    (void)state;
    return Status::not_implemented("load_state() is not supported yet for this estimator.");
  }

private:
  Status move_all_(Placement where) {
    where.dry = true;
    Status possible = place(where);
    if (!possible.ok()) return possible;
    where.dry = false;
    return place(where);
  }
};

class ClassifierBase : public EstimatorBase {
public:
  [[nodiscard]] TaskKind task_kind() const noexcept override { return TaskKind::Classification; }
  [[nodiscard]] virtual StatusOr<Series> infer_scores(const FeatureBatch& batch,
                                                      const InferOptions& options = {}) const = 0;
};

class RegressorBase : public EstimatorBase {
public:
  [[nodiscard]] TaskKind task_kind() const noexcept override { return TaskKind::Regression; }
};

class TransformerBase {
public:
  virtual ~TransformerBase() = default;

  [[nodiscard]] virtual bool trained() const noexcept = 0;
  virtual Status learn(const FeatureBatch& batch, const TrainOptions& options = {}) = 0;
  [[nodiscard]] virtual StatusOr<Series> map(const FeatureBatch& batch, const InferOptions& options = {}) const = 0;
  [[nodiscard]] virtual StatusOr<Series> learn_map(const FeatureBatch& batch,
                                                   const TrainOptions& learn_options = {},
                                                   const InferOptions& infer_options = {}) = 0;

  // Supervised transforms (target / weight-of-evidence encoding) override these:
  // the pipeline hands the training target to `learn_supervised` when
  // `needs_target()` is true, and otherwise falls back to `learn`.
  [[nodiscard]] virtual bool needs_target() const noexcept { return false; }
  virtual Status learn_supervised(const FeatureBatch& batch,
                                  const Series& target,
                                  const TrainOptions& options = {}) {
    (void)target;
    return learn(batch, options);
  }

  // Moves what the model learned, or converts it to Float32 or Float64. Data given to the model afterwards must match.
  Status to(Platform platform) { return move_all_({.platform = platform}); }
  Status to(ScalarType type) { return move_all_({.type = type}); }
  virtual Status place(const Placement& where) {
    (void)where;
    return Status::not_implemented("Moving this transformer is not supported yet.");
  }

  [[nodiscard]] virtual StatusOr<std::vector<Series>> dump_state() const {
    return StatusOr<std::vector<Series>>(Status::not_implemented("dump_state() is not supported yet for this transformer."));
  }
  virtual Status load_state(pluss::msharp::RangeView::Series state) {
    (void)state;
    return Status::not_implemented("load_state() is not supported yet for this transformer.");
  }

private:
  Status move_all_(Placement where) {
    where.dry = true;
    Status possible = place(where);
    if (!possible.ok()) return possible;
    where.dry = false;
    return place(where);
  }
};

} // namespace pluss::ai::nodej
