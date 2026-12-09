#pragma once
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

} //namespace quant::book
