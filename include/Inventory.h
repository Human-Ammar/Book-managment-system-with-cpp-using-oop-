#pragma once
// Inventory: owns all Book objects (std::map keyed by ISBN) and provides search/stock operations.
#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <vector>
#include "Book.h"

enum class SearchField { Any, Title, Author, ISBN, Category };

class Inventory {
public:
    void add(std::unique_ptr<Book> b) {
        if (!b) throw ValidationException("Cannot add a null book");
        const std::string key = b->isbn();
        if (books_.count(key)) throw DuplicateRecordException("A book with ISBN " + key + " already exists");
        books_[key] = std::move(b);
    }

    void remove(const std::string& isbn) {
        auto it = books_.find(util::stripISBN(isbn));
        if (it == books_.end()) throw RecordNotFoundException("No book with ISBN " + isbn);
        books_.erase(it);
    }

    Book& find(const std::string& isbn) {
        auto it = books_.find(util::stripISBN(isbn));
        if (it == books_.end()) throw RecordNotFoundException("No book with ISBN " + isbn);
        return *it->second;
    }
    const Book& find(const std::string& isbn) const {
        auto it = books_.find(util::stripISBN(isbn));
        if (it == books_.end()) throw RecordNotFoundException("No book with ISBN " + isbn);
        return *it->second;
    }
    bool contains(const std::string& isbn) const { return books_.count(util::stripISBN(isbn)) > 0; }

    void addStock(const std::string& isbn, int n) { find(isbn).addStock(n); }
    void removeStock(const std::string& isbn, int n) { find(isbn).reduceStock(n); }

    size_t size() const { return books_.size(); }
    bool empty() const { return books_.empty(); }

    // All books sorted by title (case-insensitive).
    std::vector<const Book*> all() const { return sorted([](const Book&) { return true; }); }

    std::vector<const Book*> search(const std::string& query, SearchField field = SearchField::Any) const {
        const std::string q = util::trim(query);
        return sorted([&](const Book& b) {
            if (q.empty()) return true;
            switch (field) {
                case SearchField::Title: return util::containsCI(b.title(), q);
                case SearchField::Author: return util::containsCI(b.author(), q);
                case SearchField::ISBN: return b.isbn().find(util::stripISBN(q)) != std::string::npos;
                case SearchField::Category: return util::containsCI(b.category(), q);
                default:
                    return util::containsCI(b.title(), q) || util::containsCI(b.author(), q) ||
                           util::containsCI(b.category(), q) ||
                           b.isbn().find(util::stripISBN(q)) != std::string::npos;
            }
        });
    }

    // Books with quantity <= threshold (includes out-of-stock), lowest stock first.
    std::vector<const Book*> lowStock(int threshold = Book::LOW_STOCK_THRESHOLD) const {
        auto v = sorted([&](const Book& b) { return b.isLowStock(threshold); });
        std::stable_sort(v.begin(), v.end(),
                         [](const Book* a, const Book* b) { return a->quantity() < b->quantity(); });
        return v;
    }

    std::vector<std::string> categories() const {
        std::set<std::string> s;
        for (const auto& kv : books_) s.insert(kv.second->category());
        return {s.begin(), s.end()};
    }

private:
    template <typename Pred>
    std::vector<const Book*> sorted(Pred pred) const {
        std::vector<const Book*> v;
        for (const auto& kv : books_)
            if (pred(*kv.second)) v.push_back(kv.second.get());
        std::sort(v.begin(), v.end(), [](const Book* a, const Book* b) {
            return util::lower(a->title()) < util::lower(b->title());
        });
        return v;
    }

    std::map<std::string, std::unique_ptr<Book>> books_;
};
