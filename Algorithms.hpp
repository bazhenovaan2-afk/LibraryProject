#pragma once

#include <string>
#include <vector>

#include "Registry.hpp"

template <typename T, int Cap, typename Ptr>
T* findById(Registry<T, Cap, Ptr>& reg, const std::string& id) {
    for (size_t i = 0; i < reg.size(); ++i) {
        if (reg[i].id() == id) return &reg[i];
    }
    return nullptr;
}

template <typename T, int Cap, typename Ptr>
const T* findById(const Registry<T, Cap, Ptr>& reg, const std::string& id) {
    for (size_t i = 0; i < reg.size(); ++i) {
        if (reg[i].id() == id) return &reg[i];
    }
    return nullptr;
}

template <typename T, int Cap, typename Ptr, typename Pred>
std::vector<const T*> filter(const Registry<T, Cap, Ptr>& reg, Pred pred) {
    std::vector<const T*> result;
    for (size_t i = 0; i < reg.size(); ++i) {
        if (pred(reg[i])) result.push_back(&reg[i]);
    }
    return result;
}
