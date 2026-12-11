#pragma once

#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Books.hpp"
#include "Errors.hpp"
#include "Readers.hpp"
#include "Registry.hpp"
#include "Service.hpp"

class Library {
    private:
        static constexpr int BOOKS_CAP = 1000;
        static constexpr int READERS_CAP = 500;
        static constexpr int PAPER_LIMIT = 3;

        Registry<BookItem, BOOKS_CAP> books_;
        Registry<Reader, READERS_CAP> readers_;
        std::map<std::string, std::shared_ptr<BookSpec>> specs_;
        std::map<std::string, std::shared_ptr<Reader>> handles_;
        int today_;

        BookItem* findBook(const std::string& id) {
            for (size_t i = 0; i < books_.size(); ++i) {
                if (books_[i].bookId() == id) return &books_[i];
            }
            return nullptr;
        }

        Reader* findReader(const std::string& id) {
            for (size_t i = 0; i < readers_.size(); ++i) {
                if (readers_[i].bookId() == id) return &readers_[i];
            }
            return nullptr;
        }

        int paperCount(const Reader& reader) {
            int count = 0;
            for (const std::string& id : reader.holdings()) {
                if (dynamic_cast<const Book*>(findBook(id)) != nullptr) ++count;
            }
            return count;
        }

        std::shared_ptr<BookSpec> getSpec(const std::string& title, const std::string& author) {
            auto it = specs_.find(title);
            if (it != specs_.end()) return it->second;
            return std::make_shared<BookSpec>(BookSpec{author, title});
        }

    public:
        Library() : today_(0) {}

        void addBook(const std::string& type, const std::string& id,
                     const std::string& title, const std::string& author, int days) {
            if (id.empty()) throw ArgumentError("empty id");
            if (findBook(id) != nullptr) throw ArgumentError("duplicate id: " + id);
            if (days < 1) throw ArgumentError("days must be >= 1");
            Acceptor::inspect(title);
            if (books_.size() >= static_cast<size_t>(BOOKS_CAP)) throw ArgumentError("library is full");

            auto spec = getSpec(title, author);
            std::unique_ptr<BookItem> item;
            if (type == "fiction") item = std::make_unique<FictionBook>(id, spec, days);
            else if (type == "popular") item = std::make_unique<PopularBook>(id, spec, days);
            else if (type == "science") item = std::make_unique<ScienceBook>(id, spec, days);
            else if (type == "children") item = std::make_unique<ChildrenBook>(id, spec, days);
            else if (type == "textbook") item = std::make_unique<TextbookBook>(id, spec, days);
            else throw ArgumentError("unknown add type: " + type);

            specs_[title] = spec;
            books_.add(std::move(item));
        }

        void addEBook(const std::string& id, const std::string& title, const std::string& author) {
            if (id.empty()) throw ArgumentError("empty id");
            if (findBook(id) != nullptr) throw ArgumentError("duplicate id: " + id);
            Acceptor::inspect(title);
            if (books_.size() >= static_cast<size_t>(BOOKS_CAP)) throw ArgumentError("library is full");

            auto spec = getSpec(title, author);
            auto item = std::make_unique<EBook>(id, spec);
            specs_[title] = spec;
            books_.add(std::move(item));
        }

        void addUser(const std::string& id, const std::string& name) {
            if (id.empty()) throw ArgumentError("empty id");
            if (findReader(id) != nullptr) throw ArgumentError("duplicate id: " + id);
            if (readers_.size() >= static_cast<size_t>(READERS_CAP)) throw ArgumentError("library is full");

            auto reader = std::make_unique<Reader>(id, name);
            Reader* raw = reader.get();
            readers_.add(std::move(reader));

            auto handle = std::shared_ptr<Reader>(raw, [](Reader*) {});
            handles_[id] = handle;
            auto card = std::make_unique<LibraryCard>("C-" + id, today_, handle);
            raw->attachCard(std::move(card));
        }

        void take(const std::string& bookId, const std::string& userId) {
            BookItem* item = findBook(bookId);
            if (item == nullptr) throw ArgumentError("unknown book: " + bookId);
            Reader* reader = findReader(userId);
            if (reader == nullptr) throw ArgumentError("unknown user: " + userId);
            if (reader->isBanned()) throw ArgumentError("user is banned");
            if (!reader->card().isValid(today_)) {
                reader->ban();
                throw ArgumentError("card expired");
            }
            if (dynamic_cast<const Book*>(item) != nullptr && paperCount(*reader) >= PAPER_LIMIT)
                throw ArgumentError("limit exceeded");

            item->take(userId, today_);
            reader->addHolding(bookId);
        }

        void put(const std::string& bookId, const std::string& userId) {
            BookItem* item = findBook(bookId);
            if (item == nullptr) throw ArgumentError("unknown book: " + bookId);
            Reader* reader = findReader(userId);
            if (reader == nullptr) throw ArgumentError("unknown user: " + userId);
            item->put(userId);
            reader->removeHolding(bookId);
        }

        void check(const std::string& userId) {
            Reader* reader = findReader(userId);
            if (reader == nullptr) throw ArgumentError("unknown user: " + userId);

            std::cout << *reader << ": " << (reader->isBanned() ? "banned" : "active") << "\n";
            std::cout << "card ";
            reader->card().print(std::cout, today_);
            std::cout << "\n";

            for (const std::string& id : reader->holdings()) {
                BookItem* item = findBook(id);
                std::cout << *item << ": ";
                if (const Book* paper = dynamic_cast<const Book*>(item)) {
                    const TimeLimited* tl = dynamic_cast<const TimeLimited*>(item);
                    int due = paper->takeDay() + tl->loanDays();
                    std::cout << "taken day " << paper->takeDay() << ", due day " << due;
                    if (today_ > due) std::cout << ", OVERDUE";
                } else {
                    const EBook* ebook = dynamic_cast<const EBook*>(item);
                    for (const auto& entry : ebook->access()) {
                        if (entry.first == userId) {
                            std::cout << "ebook, since day " << entry.second;
                            break;
                        }
                    }
                }
                std::cout << "\n";
            }
        }

        void ban(const std::string& userId) {
            Reader* reader = findReader(userId);
            if (reader == nullptr) throw ArgumentError("unknown user: " + userId);
            reader->ban();
        }

        void unban(const std::string& userId) {
            Reader* reader = findReader(userId);
            if (reader == nullptr) throw ArgumentError("unknown user: " + userId);
            reader->unban();
        }

        void renew(const std::string& userId) {
            Reader* reader = findReader(userId);
            if (reader == nullptr) throw ArgumentError("unknown user: " + userId);
            reader->card().renew(today_);
        }

        void list() {
            std::vector<const BookItem*> items;
            for (size_t i = 0; i < books_.size(); ++i) items.push_back(&books_[i]);
            std::sort(items.begin(), items.end(),
                      [](const BookItem* a, const BookItem* b) { return *a < *b; });
            for (const BookItem* item : items) std::cout << *item << "\n";
        }

        void remove(const std::string& id) {
            BookItem* item = findBook(id);
            if (item == nullptr) throw ArgumentError("unknown book: " + id);
            if (const Book* paper = dynamic_cast<const Book*>(item)) {
                if (paper->isTaken()) throw ArgumentError("book is on loan");
            } else {
                const EBook* ebook = dynamic_cast<const EBook*>(item);
                if (!ebook->access().empty()) throw ArgumentError("book has readers");
            }
            std::string title = item->title();
            books_.removeById(id);
            bool last = true;
            for (size_t i = 0; i < books_.size(); ++i) {
                if (books_[i].title() == title) { last = false; break; }
            }
            if (last) specs_.erase(title);
        }

        void tick(int n = 1) {
            if (n < 1) throw ArgumentError("tick must be >= 1");
            today_ += n;
            for (size_t i = 0; i < readers_.size(); ++i) {
                Reader& reader = readers_[i];
                if (!reader.isBanned() && !reader.card().isValid(today_)) reader.ban();
            }
            std::cout << "day " << today_ << "\n";
        }
};
