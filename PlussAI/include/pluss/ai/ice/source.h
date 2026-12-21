#pragma once

#include "pluss/ai/ice/data.h"
#include "pluss/ai/ice/step.h"
#include "pluss/tils/kit/data_loader.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace pluss::ai::ice {

struct BatchPlan {
  std::int64_t batch_size = 0;
  bool shuffle = false;
  std::uint64_t seed = 0;
};

struct SourceContext {
  const TrainOptions* recipe = nullptr;
  StepStage stage = StepStage::Infer;
  Platform target_platform = pluss::pCPU;
  ScalarType target_dtype = ScalarType::Float32;
};

class Source {
public:
  virtual ~Source() = default;

  virtual void prepare() = 0;
  [[nodiscard]] virtual const std::vector<data::Batch>& learn_batches() const = 0;
  [[nodiscard]] virtual const std::vector<data::Batch>& valid_batches() const = 0;
  [[nodiscard]] virtual const std::vector<data::Batch>& test_batches() const = 0;
  [[nodiscard]] virtual const std::vector<data::Batch>& infer_batches() const = 0;

  // How many batches a stage has, and one of them. The coach reads through these, so that a source which makes its
  // batches only when asked can override them and leave the lists above empty.
  [[nodiscard]] virtual std::size_t batch_count(StepStage stage) const { return held_(stage).size(); }
  [[nodiscard]] virtual data::Batch batch_at(StepStage stage, std::size_t index) const { return held_(stage).at(index); }
  virtual void start_epoch(std::int64_t) {}

  [[nodiscard]] Batch transfer_batch(const data::Batch& batch, const SourceContext& ctx) const;

protected:
  virtual void before_transfer(const data::Batch& batch, const SourceContext& ctx) const;
  [[nodiscard]] virtual Batch do_transfer_batch(const data::Batch& batch, const SourceContext& ctx) const = 0;
  virtual void after_transfer(Batch& batch, const SourceContext& ctx) const;

private:
  [[nodiscard]] const std::vector<data::Batch>& held_(StepStage stage) const {
    switch (stage) {
      case StepStage::Learn: return learn_batches();
      case StepStage::Valid: return valid_batches();
      case StepStage::Test: return test_batches();
      default: return infer_batches();
    }
  }
};

// Batches from loader::Dataset objects, read as training reaches them: for data too large to hold, such as folders of
// pictures, and for augmentation that is new each epoch. The datasets must outlive the source. A sample's first field
// is the input and its second the target.
class LoaderSource final : public Source {
public:
  LoaderSource(const pluss::loader::Dataset* learn, const pluss::loader::Dataset* valid,
               const pluss::loader::Dataset* test, BatchPlan learn_plan);

  void prepare() override {}
  [[nodiscard]] const std::vector<data::Batch>& learn_batches() const override { return none_; }
  [[nodiscard]] const std::vector<data::Batch>& valid_batches() const override { return none_; }
  [[nodiscard]] const std::vector<data::Batch>& test_batches() const override { return none_; }
  [[nodiscard]] const std::vector<data::Batch>& infer_batches() const override { return none_; }
  [[nodiscard]] std::size_t batch_count(StepStage stage) const override;
  [[nodiscard]] data::Batch batch_at(StepStage stage, std::size_t index) const override;
  void start_epoch(std::int64_t epoch) override;

protected:
  [[nodiscard]] Batch do_transfer_batch(const data::Batch& batch, const SourceContext& ctx) const override;

private:
  [[nodiscard]] pluss::loader::DataLoader* loader_(StepStage stage) const;

  mutable std::optional<pluss::loader::DataLoader> learn_{};
  mutable std::optional<pluss::loader::DataLoader> valid_{};
  mutable std::optional<pluss::loader::DataLoader> test_{};
  std::vector<data::Batch> none_{};
};

class TensorSource final : public Source {
public:
  TensorSource(Series x_train,
               Series y_train,
               std::optional<Series> x_valid,
               std::optional<Series> y_valid,
               BatchPlan learn_plan);
  explicit TensorSource(Series x_infer, BatchPlan infer_plan = {});
  TensorSource(Series x_test, Series y_test);

  void prepare() override;
  [[nodiscard]] const std::vector<data::Batch>& learn_batches() const override { return learn_batches_; }
  [[nodiscard]] const std::vector<data::Batch>& valid_batches() const override { return valid_batches_; }
  [[nodiscard]] const std::vector<data::Batch>& test_batches() const override { return test_batches_; }
  [[nodiscard]] const std::vector<data::Batch>& infer_batches() const override { return infer_batches_; }
  // With `shuffle` set, epoch `e` visits the rows in the order of a shuffle seeded with `seed + e`, as a DataLoader does.
  void start_epoch(std::int64_t epoch) override;

protected:
  [[nodiscard]] Batch do_transfer_batch(const data::Batch& batch, const SourceContext& ctx) const override;

private:
  Series x_train_ = pluss::series::undefined();
  Series y_train_ = pluss::series::undefined();
  std::optional<Series> x_valid_ = std::nullopt;
  std::optional<Series> y_valid_ = std::nullopt;
  std::optional<Series> x_test_ = std::nullopt;
  std::optional<Series> y_test_ = std::nullopt;
  std::optional<Series> x_infer_ = std::nullopt;
  BatchPlan learn_plan_{};
  BatchPlan infer_plan_{};
  bool prepared_ = false;
  std::vector<data::Batch> learn_batches_{};
  std::vector<data::Batch> valid_batches_{};
  std::vector<data::Batch> test_batches_{};
  std::vector<data::Batch> infer_batches_{};
};

class DataSetSource final : public Source {
public:
  DataSetSource(data::DataSet train,
                std::optional<data::DataSet> valid = std::nullopt,
                std::optional<data::DataSet> test = std::nullopt,
                std::optional<data::DataSet> infer = std::nullopt,
                BatchPlan learn_plan = {},
                BatchPlan eval_plan = {});

  void prepare() override;
  [[nodiscard]] const std::vector<data::Batch>& learn_batches() const override { return learn_batches_; }
  [[nodiscard]] const std::vector<data::Batch>& valid_batches() const override { return valid_batches_; }
  [[nodiscard]] const std::vector<data::Batch>& test_batches() const override { return test_batches_; }
  [[nodiscard]] const std::vector<data::Batch>& infer_batches() const override { return infer_batches_; }

  void start_epoch(std::int64_t epoch) override;  // the same reshuffle per epoch as TensorSource

protected:
  [[nodiscard]] Batch do_transfer_batch(const data::Batch& batch, const SourceContext& ctx) const override;

private:
  data::DataSet train_;
  std::optional<data::DataSet> valid_;
  std::optional<data::DataSet> test_;
  std::optional<data::DataSet> infer_;
  BatchPlan learn_plan_{};
  BatchPlan eval_plan_{};
  bool prepared_ = false;
  std::vector<data::Batch> learn_batches_{};
  std::vector<data::Batch> valid_batches_{};
  std::vector<data::Batch> test_batches_{};
  std::vector<data::Batch> infer_batches_{};
};

} // namespace pluss::ai::ice
