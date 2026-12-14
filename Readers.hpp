#pragma once

#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

constexpr int CARD_VALID_DAYS = 365;
constexpr int CARD_RENEW_DAYS = 365;

class Reader;

class LibraryCard final {
    private:
        std::string id_;
        int issueDay_;
        int expiryDay_;
        std::weak_ptr<Reader> owner_;
    public:
        LibraryCard(const std::string& id, int issueDay, std::weak_ptr<Reader> owner)
            : id_(id), issueDay_(issueDay), expiryDay_(issueDay + CARD_VALID_DAYS),
              owner_(std::move(owner)) {}

        bool isValid(int today) const { return today <= expiryDay_; }
        void renew(int today) { expiryDay_ = std::max(expiryDay_, today) + CARD_RENEW_DAYS; }
        int expiresOn() const { return expiryDay_; }
        int issueDay() const { return issueDay_; }

        void print(std::ostream& os, int today) const {
            os << id_ << ": ";
            if (isValid(today)) os << "valid until day " << expiryDay_;
            else os << "expired (day " << expiryDay_ << ")";
        }

        std::string ownerName() const;
};

class Reader final {
    private:
        std::string id_;
        std::string name_;
        bool banned_;
        std::vector<std::string> holdings_;
        std::unique_ptr<LibraryCard> card_;

        Reader(const std::string& id, const std::string& name)
            : id_(id), name_(name), banned_(false) {}
    public:
        static std::shared_ptr<Reader> create(const std::string& id,
                                              const std::string& name, int today) {
            auto reader = std::shared_ptr<Reader>(new Reader(id, name));
            reader->card_ = std::make_unique<LibraryCard>("C-" + id, today, reader);
            return reader;
        }

        Reader(const Reader&) = delete;
        Reader& operator=(const Reader&) = delete;
        Reader(Reader&&) = delete;
        Reader& operator=(Reader&&) = delete;

        std::string id() const { return id_; }
        std::string name() const { return name_; }
        void print(std::ostream& os) const { os << id_ << " " << name_; }

        void ban() { banned_ = true; }
        void unban() { banned_ = false; }
        bool isBanned() const { return banned_; }

        void addHolding(const std::string& id) { holdings_.push_back(id); }
        void removeHolding(const std::string& id) {
            for (size_t i = 0; i < holdings_.size(); ++i) {
                if (holdings_[i] == id) {
                    holdings_.erase(holdings_.begin() + i);
                    return;
                }
            }
        }
        const std::vector<std::string>& holdings() const { return holdings_; }

        LibraryCard& card() { return *card_; }
        const LibraryCard& card() const { return *card_; }
};

inline std::string LibraryCard::ownerName() const {
    if (auto sp = owner_.lock()) return sp->name();
    return "unknown";
}

inline std::ostream& operator<<(std::ostream& os, const Reader& reader) {
    reader.print(os);
    return os;
}
