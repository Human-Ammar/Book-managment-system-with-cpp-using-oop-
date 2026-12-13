#pragma once
// Book (base class) and its subtypes Textbook and Novel.
#include <memory>
#include <string>
#include "Exceptions.h"
#include "Utils.h"

class Book {
public:
    static constexpr int LOW_STOCK_THRESHOLD = 5;

    Book(const std::string& isbn, const std::string& title, const std::string& author,
         const std::string& category, double price, int quantity)
        : isbn_(util::normalizeISBN(isbn)) {
        setTitle(title);
        setAuthor(author);
        setCategory(category);
        setPrice(price);
        setQuantity(quantity);
    }
    virtual ~Book() = default;

    // ---- getters ----
    const std::string& isbn() const { return isbn_; }
    const std::string& title() const { return title_; }
    const std::string& author() const { return author_; }
    const std::string& category() const { return category_; }
    double price() const { return price_; }
    int quantity() const { return quantity_; }

    // ---- setters with validation (ISBN is the key and is immutable) ----
    void setTitle(const std::string& t) {
        std::string v = util::clean(t);
        if (v.empty()) throw ValidationException("Title cannot be empty");
        title_ = v;
    }
    void setAuthor(const std::string& a) {
        std::string v = util::clean(a);
        if (v.empty()) throw ValidationException("Author cannot be empty");
        author_ = v;
    }
    void setCategory(const std::string& c) {
        std::string v = util::clean(c);
        if (v.empty()) throw ValidationException("Category cannot be empty");
        category_ = v;
    }
    void setPrice(double p) {
        if (!(p >= 0.0) || p > 100000.0) throw ValidationException("Price must be between 0 and 100000");
        price_ = p;
    }
    void setQuantity(int q) {
        if (q < 0) throw ValidationException("Quantity cannot be negative");
        quantity_ = q;
    }

    // ---- stock operations ----
    void addStock(int n) {
        if (n <= 0) throw ValidationException("Amount to add must be positive");
        quantity_ += n;
    }
    void reduceStock(int n) {
        if (n <= 0) throw ValidationException("Amount to remove must be positive");
        if (n > quantity_) throw InsufficientStockException(isbn_, n, quantity_);
        quantity_ -= n;
    }
    bool isOutOfStock() const { return quantity_ == 0; }
    bool isLowStock(int threshold = LOW_STOCK_THRESHOLD) const { return quantity_ <= threshold; }

    // ---- polymorphic behaviour ----
    virtual std::string kind() const { return "Book"; }
    virtual std::string extra() const { return ""; }  // subtype specific field, stored in the file
    virtual std::string describe() const { return title_ + " by " + author_; }

    std::string serialize() const {
        std::ostringstream o;
        o << kind() << '|' << isbn_ << '|' << title_ << '|' << author_ << '|' << category_ << '|'
          << std::fixed << std::setprecision(2) << price_ << '|' << quantity_ << '|' << extra();
        return o.str();
    }

    static std::unique_ptr<Book> deserialize(const std::string& line);

private:
    std::string isbn_, title_, author_, category_;
    double price_ = 0;
    int quantity_ = 0;
};

class Textbook : public Book {
public:
    Textbook(const std::string& isbn, const std::string& title, const std::string& author,
             const std::string& category, double price, int quantity, int edition)
        : Book(isbn, title, author, category, price, quantity) {
        setEdition(edition);
    }
    int edition() const { return edition_; }
    void setEdition(int e) {
        if (e < 1 || e > 99) throw ValidationException("Edition must be between 1 and 99");
        edition_ = e;
    }
    std::string kind() const override { return "Textbook"; }
    std::string extra() const override { return std::to_string(edition_); }
    std::string describe() const override {
        return Book::describe() + " [Textbook, edition " + std::to_string(edition_) + "]";
    }

private:
    int edition_ = 1;
};

class Novel : public Book {
public:
    Novel(const std::string& isbn, const std::string& title, const std::string& author,
          const std::string& category, double price, int quantity, const std::string& genre)
        : Book(isbn, title, author, category, price, quantity) {
        setGenre(genre);
    }
    const std::string& genre() const { return genre_; }
    void setGenre(const std::string& g) {
        std::string v = util::clean(g);
        genre_ = v.empty() ? "General" : v;
    }
    std::string kind() const override { return "Novel"; }
    std::string extra() const override { return genre_; }
    std::string describe() const override { return Book::describe() + " [Novel, " + genre_ + "]"; }

private:
    std::string genre_ = "General";
};

inline std::unique_ptr<Book> Book::deserialize(const std::string& line) {
    auto f = util::split(line, '|');
    if (f.size() < 7) throw ValidationException("Malformed book record: " + line);
    const std::string kind = f[0];
    const std::string extra = f.size() > 7 ? f[7] : "";
    double price = util::parseDouble(f[5]);
    int qty = util::parseInt(f[6]);
    if (kind == "Textbook")
        return std::make_unique<Textbook>(f[1], f[2], f[3], f[4], price, qty, util::parseInt(extra));
    if (kind == "Novel") return std::make_unique<Novel>(f[1], f[2], f[3], f[4], price, qty, extra);
    if (kind == "Book") return std::make_unique<Book>(f[1], f[2], f[3], f[4], price, qty);
    throw ValidationException("Unknown book type '" + kind + "'");
}
