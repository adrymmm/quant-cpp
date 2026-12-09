#pragma once
#include <vector>
#include <utility>
#include <type_traits>
#include <cassert>
#include "book_types.hpp"
#include <map>

namespace quant::book {

template <typename Compare>
class MapLevels {
public:
    Level& get_or_create(Price price){
        return levels_[price];
    }
    
    Level* find_or_none(Price price) {
        const auto it = levels_.find(price); 
        if (it == levels_.end()) return nullptr;
        return &(it->second);
    }

    void erase(Price price) {
        levels_.erase(price);
    }

    bool empty() const {
        return levels_.empty();
    }

    Price best_price() const {
        assert(!levels_.empty());
        return levels_.begin()->first;
    }

    Level& best_level() {
        assert(!levels_.empty());
        return levels_.begin()->second;
    }

    void pop_best() {
        assert(!levels_.empty());
        levels_.erase(levels_.begin());
    }

private:
    std::map<Price, Level, Compare> levels_;
};

template <typename Compare>
class VectorLevels {
static_assert(std::is_nothrow_move_constructible_v<Level>);
public:
    Level& get_or_create(Price price) {
        const auto i = find_gap(price);
        if (i > 0 && levels_[i - 1].first == price) {
            return levels_[i - 1].second;
        }
        // place and shift all elements
        auto it = levels_.emplace(levels_.begin() + i, price, Level{});
        return it->second;
    }

    Level* find_or_none(Price price) {
        const auto i = find_gap(price);
        if (i > 0 && levels_[i - 1].first == price) {
            return &levels_[i - 1].second;
        }
        return nullptr;
    }

    void erase(Price price) {
        const auto i = find_gap(price);
        // assert that level must exist
        assert(i > 0 && levels_[i - 1].first == price);
        levels_.erase(levels_.begin() + (i - 1));
    }

    bool empty() const {
        return levels_.empty();
    }

    Price best_price() const {
        assert(!levels_.empty());
        return levels_.back().first;
    }

    Level& best_level() {
        assert(!levels_.empty());
        return levels_.back().second;
    }

    void pop_best() {
        assert(!levels_.empty());
        levels_.pop_back();
    }

private:
    std::vector<std::pair<Price, Level>> levels_;
    std::size_t find_gap(Price price) const {
        std::size_t i = levels_.size();
        // compare with previous value, greater than if bids and less than if asks, and return back idx in gap e.g. 17 [i] 19 20
        while (i > 0 && Compare{}(levels_[i - 1].first, price)) --i;
        return i;
    }
};

} //namespace quant::book
