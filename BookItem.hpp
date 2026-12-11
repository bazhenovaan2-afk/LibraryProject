#pragma once

#include <iostream>
#include <string>

class BookItem {
    public:
        virtual ~BookItem() = default;
        virtual std::string bookId() const = 0;
        virtual std::string title() const = 0;
        virtual std::string author() const = 0;
        virtual std::string describe() const = 0;
        virtual void print(std::ostream& os) const = 0;
        virtual void take(const std::string& userId, int today) = 0;
        virtual void put(const std::string& userId) = 0;

        bool operator<(const BookItem& other) const {
            return bookId() < other.bookId();
        }
};

std::ostream& operator<<(std::ostream& os, const BookItem& item);

class TimeLimited {
    public:
        virtual ~TimeLimited() = default;
        virtual int loanDays() const = 0;
};
