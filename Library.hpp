#pragma once

#include <algorithm>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "Algorithms.hpp"
#include "Books.hpp"
#include "Errors.hpp"
#include "Readers.hpp"
#include "Registry.hpp"
#include "Service.hpp"

class Library final {
    private:
        static constexpr int BOOKS_CAP = 1000;
        static constexpr int READERS_CAP = 500;
        static constexpr int PAPER_LIMIT = 3;

        Registry<BookItem, BOOKS_CAP> books_;
        Registry<Reader, READERS_CAP> readers_;
        std::map<std::string, std::shared_ptr<BookSpec>> specs_;
        std::map<std::string, std::shared_ptr<Reader>> handles_;
        int today_;

        BookItem* findBook(const std::string& id) { return findById(books_, id); }
        Reader* findReader(const std::string& id) { return findById(readers_, id); }

        int paperCount(const Reader& reader) {
            return static_cast<int>(std::count_if(
                reader.holdings().begin(), reader.holdings().end(),
                [this](const std::string& id) {
                    return dynamic_cast<const Book*>(findById(books_, id)) != nullptr;
                }));
        }

        std::shared_ptr<BookSpec> getSpec(const std::string& title, const std::string& author) {
            auto it = specs_.find(title);
            if (it != specs_.end()) return it->second;
            return std::make_shared<BookSpec>(BookSpec{author, title});
        }

        static std::string lower(std::string s) {
            std::transform(s.begin(), s.end(), s.begin(), ::tolower);
            return s;
        }

        int dueDayOf(const BookItem& item) const {
            const auto* paper = dynamic_cast<const Book*>(&item);
            const auto* tl = dynamic_cast<const TimeLimited*>(&item);
            return paper->takeDay() + tl->loanDays();
        }

        bool isOverdue(const BookItem& item) const {
            const auto* paper = dynamic_cast<const Book*>(&item);
            return paper != nullptr && paper->isTaken() && today_ > dueDayOf(item);
        }

        bool isOnLoan(const BookItem& item) const {
            const auto* paper = dynamic_cast<const Book*>(&item);
            if (paper != nullptr) return paper->isTaken();
            const auto* ebook = dynamic_cast<const EBook*>(&item);
            return ebook != nullptr && !ebook->access().empty();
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

        std::vector<std::string> check(const std::string& userId) {
            Reader* reader = findReader(userId);
            if (reader == nullptr) throw ArgumentError("unknown user: " + userId);

            std::vector<std::string> lines;
            std::ostringstream head;
            head << *reader << ": " << (reader->isBanned() ? "banned" : "active");
            lines.push_back(head.str());

            std::ostringstream cardLine;
            cardLine << "card ";
            reader->card().print(cardLine, today_);
            lines.push_back(cardLine.str());

            for (const std::string& id : reader->holdings()) {
                const BookItem* item = findById(books_, id);
                std::ostringstream os;
                os << *item << ": ";
                const Book* paper = dynamic_cast<const Book*>(item);
                if (paper != nullptr) {
                    int due = dueDayOf(*item);
                    os << "taken day " << paper->takeDay() << ", due day " << due;
                    if (today_ > due) os << ", OVERDUE";
                } else {
                    const EBook* ebook = dynamic_cast<const EBook*>(item);
                    for (const auto& entry : ebook->access()) {
                        if (entry.first == userId) {
                            os << "ebook, since day " << entry.second;
                            break;
                        }
                    }
                }
                lines.push_back(os.str());
            }
            return lines;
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

        std::vector<const BookItem*> list() {
            std::vector<const BookItem*> items =
                filter(books_, [](const BookItem&) { return true; });
            std::sort(items.begin(), items.end(),
                      [](const BookItem* a, const BookItem* b) { return *a < *b; });
            return items;
        }

        std::vector<const BookItem*> search(const std::string& query) {
            std::string q = lower(query);
            std::vector<const BookItem*> items = filter(books_, [&q](const BookItem& item) {
                return lower(item.title()).find(q) != std::string::npos ||
                       lower(item.author()).find(q) != std::string::npos;
            });
            std::sort(items.begin(), items.end(),
                      [](const BookItem* a, const BookItem* b) { return *a < *b; });
            return items;
        }

        std::vector<std::string> overdue() {
            std::vector<const BookItem*> items =
                filter(books_, [this](const BookItem& item) { return isOverdue(item); });
            std::sort(items.begin(), items.end(),
                      [](const BookItem* a, const BookItem* b) { return *a < *b; });

            std::vector<std::string> lines;
            for (const BookItem* item : items) {
                const Book* paper = dynamic_cast<const Book*>(item);
                std::ostringstream os;
                os << *item << ": user " << paper->who()
                   << ", overdue by " << (today_ - dueDayOf(*item)) << " days";
                lines.push_back(os.str());
            }
            if (lines.empty()) lines.push_back("no overdue books");
            return lines;
        }

        std::vector<std::string> report() {
            size_t onLoan = filter(books_, [this](const BookItem& b) { return isOnLoan(b); }).size();
            size_t over = filter(books_, [this](const BookItem& b) { return isOverdue(b); }).size();
            size_t banned = filter(readers_, [](const Reader& r) { return r.isBanned(); }).size();

            std::vector<std::string> lines;
            lines.push_back("books: " + std::to_string(books_.size()) +
                            " (on loan: " + std::to_string(onLoan) +
                            ", overdue: " + std::to_string(over) + ")");
            lines.push_back("readers: " + std::to_string(readers_.size()) +
                            " (banned: " + std::to_string(banned) + ")");
            return lines;
        }

        void remove(const std::string& id) {
            BookItem* item = findBook(id);
            if (item == nullptr) throw ArgumentError("unknown book: " + id);
            const Book* paper = dynamic_cast<const Book*>(item);
            if (paper != nullptr) {
                if (paper->isTaken()) throw ArgumentError("book is on loan");
            } else {
                const EBook* ebook = dynamic_cast<const EBook*>(item);
                if (!ebook->access().empty()) throw ArgumentError("book has readers");
            }
            std::string title = item->title();
            books_.removeById(id);
            bool stillThere = !filter(books_, [&title](const BookItem& b) {
                                   return b.title() == title;
                               }).empty();
            if (!stillThere) specs_.erase(title);
        }

        int tick(int n = 1) {
            if (n < 1) throw ArgumentError("tick must be >= 1");
            today_ += n;
            for (size_t i = 0; i < readers_.size(); ++i) {
                Reader& reader = readers_[i];
                if (!reader.isBanned() && !reader.card().isValid(today_)) reader.ban();
            }
            return today_;
        }
};
