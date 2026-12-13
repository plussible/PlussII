#include <pluss/ai/insight/datasets.h>

#include <pluss/ai/insight/transforms/convert.h>
#include <pluss/tils/kit/json.h>

#include "files.h"

#include "CodeM/core/Series.h"

#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>

namespace pluss::ai::insight {
namespace {

namespace fs = std::filesystem;
using ::pluss::ScalarType;
using ::pluss::Series;

constexpr double kSmallestSide = 1.0;  // pixels: a box thinner than this after a transform holds nothing to find

std::string whole_file(const std::string& path, const char* who) {
  std::ifstream file(path, std::ios::binary);
  PLUSS_CHECK(file.good(), std::string(who) + ": cannot read " + path);
  std::ostringstream text;
  text << file.rdbuf();
  return text.str();
}

Series rows(const std::vector<float>& values, std::int64_t columns) {
  Series out = ::pluss::codem::factory::empty({static_cast<std::int64_t>(values.size()) / columns, columns},
                                              ScalarType::Float32);
  std::copy(values.begin(), values.end(), reinterpret_cast<float*>(out.raw_data()));
  return out;
}

}  // namespace

ops::Objects DetectionSet::objects(std::int64_t index) const {
  PLUSS_CHECK(index >= 0 && index < size(), "insight::DetectionSet: index out of range");
  float across = 1.0f, down = 1.0f;
  if (relative_) {
    const Series picture = detail::load_still(files_[index], options_.mode);
    across = static_cast<float>(picture.size(-1));
    down = static_cast<float>(picture.size(-2));
  }
  std::vector<float> boxes;
  std::vector<std::int64_t> labels;
  for (const Marked& mark : marks_[index]) {
    boxes.insert(boxes.end(), {mark.box[0] * across, mark.box[1] * down, mark.box[2] * across, mark.box[3] * down});
    labels.push_back(mark.label);
  }
  const auto count = static_cast<std::int64_t>(labels.size());
  Series numbers = ::pluss::codem::factory::empty({count}, ScalarType::Int64);
  std::copy(labels.begin(), labels.end(), reinterpret_cast<std::int64_t*>(numbers.raw_data()));
  return {rows(boxes, 4), numbers, Series()};
}

::pluss::loader::DataBatch DetectionSet::get(std::int64_t index) const {
  PLUSS_CHECK(index >= 0 && index < size(), "insight::DetectionSet::get: index out of range");
  Series picture = to_dtype(detail::load_still(files_[index], options_.mode), ScalarType::Float32, true);
  const float across = relative_ ? static_cast<float>(picture.size(-1)) : 1.0f;
  const float down = relative_ ? static_cast<float>(picture.size(-2)) : 1.0f;
  std::vector<float> corners;
  for (const Marked& mark : marks_[index]) {
    corners.insert(corners.end(),
                   {mark.box[0] * across, mark.box[1] * down, mark.box[2] * across, mark.box[3] * down});
  }
  Boxes boxes{rows(corners, 4), picture.size(-2), picture.size(-1)};
  if (options_.transform) {
    std::tie(picture, boxes) = options_.transform(picture, boxes);
    PLUSS_CHECK(boxes.xyxy.size(0) == static_cast<std::int64_t>(marks_[index].size()),
                "insight::DetectionSet: a transform must move the boxes, not add or remove them");
  }

  const std::vector<float> moved = boxes.xyxy.to(::pluss::pCPU).to(ScalarType::Float32).contiguous().reshape({-1})
                                       .items<float>();
  std::vector<float> objects;
  for (std::size_t i = 0; i < marks_[index].size(); ++i) {
    const float* box = moved.data() + 4 * i;
    if (box[2] - box[0] < kSmallestSide || box[3] - box[1] < kSmallestSide) continue;
    objects.insert(objects.end(), {static_cast<float>(marks_[index][i].label), box[0], box[1], box[2], box[3]});
  }
  ::pluss::loader::DataBatch sample;
  sample.fields.push_back(picture.unsqueeze(0));
  sample.fields.push_back(rows(objects, 5));
  sample.fields.push_back(
      ::pluss::make_series(std::vector<std::int64_t>{static_cast<std::int64_t>(objects.size() / 5)}, {1}));
  return sample;
}

DetectionFolder::DetectionFolder(const std::string& root, DetectionOptions options)
    : DetectionSet(std::move(options), /*relative=*/true) {
  const fs::path images = fs::path(root) / "images";
  PLUSS_CHECK(fs::is_directory(images), "insight::DetectionFolder: " + root + " needs an images/ subfolder");
  for (const auto& entry : fs::directory_iterator(images)) {
    if (entry.is_regular_file() && detail::is_image(entry.path())) files_.push_back(entry.path().string());
  }
  std::sort(files_.begin(), files_.end());
  PLUSS_CHECK(!files_.empty(), "insight::DetectionFolder: no images in " + images.string());

  std::int64_t largest = -1;
  for (const std::string& file : files_) {
    const fs::path labels = fs::path(root) / "labels" / (fs::path(file).stem().string() + ".txt");
    std::vector<Marked> marks;
    std::ifstream lines(labels);
    for (std::string line; std::getline(lines, line);) {
      if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
      std::istringstream words(line);
      std::int64_t label = -1;
      float x = 0, y = 0, w = 0, h = 0;
      words >> label >> x >> y >> w >> h;
      PLUSS_CHECK(!words.fail() && label >= 0 && w >= 0 && h >= 0,
                  "insight::DetectionFolder: bad line in " + labels.string() + ": " + line);
      marks.push_back({label, {x - w / 2, y - h / 2, x + w / 2, y + h / 2}});
      largest = std::max(largest, label);
    }
    marks_.push_back(std::move(marks));
  }

  std::ifstream names(fs::path(root) / "classes.txt");
  for (std::string name; std::getline(names, name);) {
    if (!name.empty() && name.back() == '\r') name.pop_back();
    if (!name.empty()) classes_.push_back(name);
  }
  if (classes_.empty()) {
    for (std::int64_t c = 0; c <= largest; ++c) classes_.push_back(std::to_string(c));
  }
  PLUSS_CHECK(largest < static_cast<std::int64_t>(classes_.size()),
              "insight::DetectionFolder: a label file names class " + std::to_string(largest) +
                  ", beyond classes.txt");
}

CocoDetection::CocoDetection(const std::string& images, const std::string& annotations, DetectionOptions options)
    : DetectionSet(std::move(options), /*relative=*/false) {
  const ::pluss::json::Value file = ::pluss::json::read(whole_file(annotations, "insight::CocoDetection"));

  std::map<std::int64_t, std::string> categories;
  for (const auto& category : file.at("categories").array()) {
    categories.emplace(category.at("id").integer(), category.at("name").text());
  }
  std::map<std::int64_t, std::int64_t> label_of;
  for (const auto& [id, name] : categories) {
    label_of.emplace(id, static_cast<std::int64_t>(classes_.size()));
    classes_.push_back(name);
  }

  std::map<std::int64_t, std::size_t> place_of;
  for (const auto& image : file.at("images").array()) {
    place_of.emplace(image.at("id").integer(), files_.size());
    files_.push_back((fs::path(images) / image.at("file_name").text()).string());
    PLUSS_CHECK(fs::is_regular_file(files_.back()), "insight::CocoDetection: no picture " + files_.back());
  }
  marks_.resize(files_.size());

  for (const auto& annotation : file.at("annotations").array()) {
    const auto* crowd = annotation.find("iscrowd");
    if (crowd != nullptr && crowd->number() != 0) continue;
    const auto image = place_of.find(annotation.at("image_id").integer());
    const auto label = label_of.find(annotation.at("category_id").integer());
    PLUSS_CHECK(image != place_of.end() && label != label_of.end(),
                "insight::CocoDetection: an annotation names a missing picture or category");
    const auto& box = annotation.at("bbox").array();  // x, y, width, height
    PLUSS_CHECK(box.size() == 4, "insight::CocoDetection: a bbox has four numbers");
    const auto x = static_cast<float>(box[0].number()), y = static_cast<float>(box[1].number());
    marks_[image->second].push_back(
        {label->second,
         {x, y, x + static_cast<float>(box[2].number()), y + static_cast<float>(box[3].number())}});
  }
}

std::vector<ops::Objects> split_objects(const Series& objects, const Series& counts) {
  PLUSS_CHECK(objects.defined() && objects.dim() == 2 && objects.size(1) == 5 && counts.defined() && counts.dim() == 1,
              "insight::split_objects: expected objects [M, 5] and one count per picture");
  const std::vector<std::int64_t> each = counts.to(::pluss::pCPU).to(ScalarType::Int64).contiguous()
                                             .items<std::int64_t>();
  std::vector<ops::Objects> out;
  std::int64_t start = 0;
  for (const std::int64_t count : each) {
    PLUSS_CHECK(count >= 0 && start + count <= objects.size(0), "insight::split_objects: the counts exceed the objects");
    const Series mine = objects.slice(0, start, start + count);
    out.push_back({mine.slice(1, 1, 5), mine.select(1, 0).to(ScalarType::Int64), Series()});
    start += count;
  }
  PLUSS_CHECK(start == objects.size(0), "insight::split_objects: the counts do not account for every object");
  return out;
}

}  // namespace pluss::ai::insight
