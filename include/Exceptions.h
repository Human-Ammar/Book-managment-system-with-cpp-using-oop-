#pragma once
// Exception hierarchy for the Bookshop Management System.
#include <stdexcept>
#include <string>

class BookshopException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ValidationException : public BookshopException {
public:
    using BookshopException::BookshopException;
};

class InvalidISBNException : public ValidationException {
public:
    explicit InvalidISBNException(const std::string& isbn)
        : ValidationException("Invalid ISBN: '" + isbn + "' (need a valid ISBN-10 or ISBN-13)") {}
};

class InsufficientStockException : public BookshopException {
    std::string isbn_;
    int requested_, available_;
public:
    InsufficientStockException(const std::string& isbn, int requested, int available)
        : BookshopException("Insufficient stock for ISBN " + isbn + ": requested " +
                            std::to_string(requested) + ", available " + std::to_string(available)),
          isbn_(isbn), requested_(requested), available_(available) {}
    const std::string& isbn() const { return isbn_; }
    int requested() const { return requested_; }
    int available() const { return available_; }
};

class RecordNotFoundException : public BookshopException {
public:
    using BookshopException::BookshopException;
};

class DuplicateRecordException : public BookshopException {
public:
    using BookshopException::BookshopException;
};

class AuthenticationException : public BookshopException {
public:
    using BookshopException::BookshopException;
};

class PermissionDeniedException : public BookshopException {
public:
    using BookshopException::BookshopException;
};

class StorageException : public BookshopException {
public:
    using BookshopException::BookshopException;
};

// Thrown when stdin is closed (Ctrl+D / end of piped input). Not a BookshopException on purpose.
struct InputClosed {};
