#pragma once

#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "Errors.hpp"

template <typename T, int Cap, typename Ptr = std::unique_ptr<T>>
class Registry {
    private:
        std::vector<Ptr> items_;
    public:
        void add(Ptr item) {
            if (items_.size() >= static_cast<size_t>(Cap))
                throw ArgumentError("library is full");
            items_.push_back(std::move(item));
        }

        void removeById(const std::string& id) {
            for (size_t i = 0; i < items_.size(); ++i) {
                if (items_[i]->id() == id) {
                    items_.erase(items_.begin() + i);
                    break;
                }
            }
        }

        size_t size() const { return items_.size(); }

        const T& operator[](size_t index) const { return *items_[index]; }
        T& operator[](size_t index) { return *items_[index]; }
};

template <typename T, int Cap, typename Ptr>
std::ostream& operator<<(std::ostream& os, const Registry<T, Cap, Ptr>& reg) {
    for (size_t i = 0; i < reg.size(); ++i) {
        os << reg[i] << "\n";
    }
    return os;
}

template <>
class Registry<std::string, 0> {
    public:
        void add(const std::string&) {}
        size_t size() const { return 0; }
};
