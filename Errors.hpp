#pragma once
#include <stdexcept>
#include <string>

class LibraryError : public std::runtime_error {
    public:
        LibraryError(const std::string& str_err) : std::runtime_error(str_err) {}
};

class InspectionError : public LibraryError {
    public:
        InspectionError(const std::string& str_err) : LibraryError(str_err) {}
};

class ArgumentError : public LibraryError {
    public:
        ArgumentError(const std::string& str_err) : LibraryError(str_err) {}
};
