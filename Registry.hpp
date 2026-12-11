#pragma once

#include <iostream>
#include <memory>
#include <string>
#include <vector>

template <typename T, int Cap>
class Registry {
    private:
        std::vector<std::unique_ptr<T>> items_;
    public:
        void add(std::unique_ptr<T> item) {
            if (items_.size() < static_cast<size_t>(Cap)) {
                items_.push_back(std::move(item));
            }
        }

        void removeById(const std::string& id) {
            for (size_t i = 0; i < items_.size(); ++i) {
                if (items_[i]->bookId() == id) {
                    items_.erase(items_.begin() + i);
                    break;
                }
            }
        }

        size_t size() const { return items_.size(); }

        const T& operator[](size_t index) const { return *items_[index]; }
        T& operator[](size_t index) { return *items_[index]; }
};

template <typename T, int Cap>
std::ostream& operator<<(std::ostream& os, const Registry<T, Cap>& reg) {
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
