#pragma once

// A flat open-addressing table from a 64-bit key to the id of its group: ids are given in the order the keys first appear.
// Used where many rows have to be sorted into groups of equal cells (grouping, distinct values, duplicates).

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pluss::table::detail {

class KeyTable {
 public:
  KeyTable() = default;
  // A table that holds `expected` keys without growing (each growth rehashes every key).
  explicit KeyTable(std::size_t expected) {
    while (bits_ < 40 && (std::size_t{1} << bits_) < expected * 2 + 2) {
      ++bits_;
    }
    table_.assign(std::size_t{1} << bits_, Slot_{});
  }

  // The group of `key`, and whether it was new (then it took the next id).
  std::int64_t find_or_add(std::uint64_t key, bool& added) {
    const auto mask = table_.size() - 1;
    auto pos = place_(key, bits_);
    while (table_[pos].group >= 0) {
      if (table_[pos].key == key) {
        added = false;
        return table_[pos].group;
      }
      pos = (pos + 1) & mask;
    }
    added = true;
    const auto id = static_cast<std::int64_t>(count_++);
    table_[pos] = Slot_{key, id};
    if (count_ * 2 > table_.size()) {
      grow_();
    }
    return id;
  }

  // The group of `key`, or -1 when no row had it. Adds nothing.
  std::int64_t find(std::uint64_t key) const {
    const auto mask = table_.size() - 1;
    auto pos = place_(key, bits_);
    while (table_[pos].group >= 0) {
      if (table_[pos].key == key) return table_[pos].group;
      pos = (pos + 1) & mask;
    }
    return -1;
  }

  std::size_t size() const { return count_; }

 private:
  struct Slot_ {
    std::uint64_t key{0};
    std::int64_t group{-1};
  };
  static std::size_t place_(std::uint64_t key, std::size_t bits) {
    return static_cast<std::size_t>((key * 0x9E3779B97F4A7C15ULL) >> (64U - bits));
  }
  void grow_() {
    ++bits_;
    std::vector<Slot_> bigger(std::size_t{1} << bits_);
    const auto mask = bigger.size() - 1;
    for (const auto& slot : table_) {
      if (slot.group < 0) continue;
      auto at = place_(slot.key, bits_);
      while (bigger[at].group >= 0) at = (at + 1) & mask;
      bigger[at] = slot;
    }
    table_.swap(bigger);
  }

  std::size_t bits_{10};
  std::size_t count_{0};
  std::vector<Slot_> table_ = std::vector<Slot_>(std::size_t{1} << 10);
};

}  // namespace pluss::table::detail
