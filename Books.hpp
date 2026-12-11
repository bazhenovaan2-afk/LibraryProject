#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "BookItem.hpp"
#include "Errors.hpp"

constexpr int LOAN_DAYS = 14;

struct BookSpec {
    std::string author;
    std::string title;
};

class Book : public BookItem {
    protected:
        std::string id_;
        std::string type_;
        std::shared_ptr<BookSpec> spec_;
        bool taken_;
        int takeDay_;
        std::string who_;
    public:
        Book(const std::string& id, const std::string& type, std::shared_ptr<BookSpec> spec)
            : id_(id), type_(type), spec_(std::move(spec)), taken_(false), takeDay_(0) {}

        std::string bookId() const override { return id_; }
        std::string title() const override { return spec_->title; }
        std::string author() const override { return spec_->author; }
        void print(std::ostream& os) const override {
            os << id_ << " " << spec_->title;
        }

        void take(const std::string& userId, int today) override {
            if (taken_) throw ArgumentError("book is already taken");
            taken_ = true;
            takeDay_ = today;
            who_ = userId;
        }

        void put(const std::string& userId) override {
            if (!taken_) throw ArgumentError("book is not taken");
            if (who_ != userId) throw ArgumentError("wrong holder");
            taken_ = false;
            takeDay_ = 0;
            who_.clear();
        }

        bool isTaken() const { return taken_; }
        int takeDay() const { return takeDay_; }
        std::string who() const { return who_; }
        std::string typeName() const { return type_; }
        const BookSpec& spec() const { return *spec_; }
};

class FictionBook final : public Book, public TimeLimited {
    private:
        int days_;
    public:
        FictionBook(const std::string& id, std::shared_ptr<BookSpec> spec, int days)
            : Book(id, "fiction", std::move(spec)), days_(days) {}

        std::string describe() const override { return "Fiction: " + spec_->title; }
        int loanDays() const override { return days_; }
};

class PopularBook final : public Book, public TimeLimited {
    private:
        int days_;
    public:
        PopularBook(const std::string& id, std::shared_ptr<BookSpec> spec, int days)
            : Book(id, "popular", std::move(spec)), days_(days) {}

        std::string describe() const override { return "Popular science: " + spec_->title; }
        int loanDays() const override { return days_; }
};

class ScienceBook final : public Book, public TimeLimited {
    private:
        int days_;
    public:
        ScienceBook(const std::string& id, std::shared_ptr<BookSpec> spec, int days)
            : Book(id, "science", std::move(spec)), days_(days) {}

        std::string describe() const override { return "Science: " + spec_->title; }
        int loanDays() const override { return days_; }
};

class ChildrenBook final : public Book, public TimeLimited {
    private:
        int days_;
    public:
        ChildrenBook(const std::string& id, std::shared_ptr<BookSpec> spec, int days)
            : Book(id, "children", std::move(spec)), days_(days) {}

        std::string describe() const override { return "Children book: " + spec_->title; }
        int loanDays() const override { return days_; }
};

class TextbookBook final : public Book, public TimeLimited {
    private:
        int days_;
    public:
        TextbookBook(const std::string& id, std::shared_ptr<BookSpec> spec, int days)
            : Book(id, "textbook", std::move(spec)), days_(days) {}

        std::string describe() const override { return "Textbook: " + spec_->title; }
        int loanDays() const override { return days_; }
};

class EBook final : public BookItem {
    private:
        std::string id_;
        std::string type_;
        std::shared_ptr<BookSpec> spec_;
        std::vector<std::pair<std::string, int>> access_;
    public:
        EBook(const std::string& id, std::shared_ptr<BookSpec> spec)
            : id_(id), type_("ebook"), spec_(std::move(spec)) {}

        std::string bookId() const override { return id_; }
        std::string title() const override { return spec_->title; }
        std::string author() const override { return spec_->author; }
        std::string describe() const override { return "EBook: " + spec_->title; }
        void print(std::ostream& os) const override {
            os << id_ << " " << spec_->title;
        }

        void take(const std::string& userId, int today) override {
            for (const auto& entry : access_) {
                if (entry.first == userId) throw ArgumentError("already has access");
            }
            access_.emplace_back(userId, today);
        }

        void put(const std::string& userId) override {
            for (size_t i = 0; i < access_.size(); ++i) {
                if (access_[i].first == userId) {
                    access_.erase(access_.begin() + i);
                    return;
                }
            }
            throw ArgumentError("no access");
        }

        const std::vector<std::pair<std::string, int>>& access() const { return access_; }
        std::string typeName() const { return type_; }
        const BookSpec& spec() const { return *spec_; }
};
