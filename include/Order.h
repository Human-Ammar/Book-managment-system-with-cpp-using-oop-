#pragma once
// OrderItem (book + quantity, price frozen at sale time) and Order (composition of OrderItems).
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include "Book.h"

class OrderItem {
public:
    // Links a Book to a purchased quantity; the price/title are copied so history survives book edits.
    OrderItem(const Book& book, int quantity)
        : OrderItem(book.isbn(), book.title(), book.price(), quantity) {}

    OrderItem(const std::string& isbn, const std::string& title, double unitPrice, int quantity)
        : isbn_(isbn), title_(title), unitPrice_(unitPrice), quantity_(quantity) {
        if (quantity <= 0) throw ValidationException("Order quantity must be positive");
        if (unitPrice < 0) throw ValidationException("Unit price cannot be negative");
    }

    const std::string& isbn() const { return isbn_; }
    const std::string& title() const { return title_; }
    double unitPrice() const { return unitPrice_; }
    int quantity() const { return quantity_; }
    double subtotal() const { return unitPrice_ * quantity_; }
    void increase(int n) { quantity_ += n; }

private:
    std::string isbn_, title_;
    double unitPrice_;
    int quantity_;
};

class Order {
public:
    Order(int id, int customerId, const std::string& customerName, const std::string& cashier,
          const std::string& timestamp)
        : id_(id), customerId_(customerId), customerName_(customerName), cashier_(cashier),
          timestamp_(timestamp) {}

    int id() const { return id_; }
    int customerId() const { return customerId_; }
    const std::string& customerName() const { return customerName_; }
    const std::string& cashier() const { return cashier_; }
    const std::string& timestamp() const { return timestamp_; }
    std::string date() const { return timestamp_.substr(0, 10); }
    const std::vector<OrderItem>& items() const { return items_; }

    void addItem(const OrderItem& item) {
        for (auto& it : items_)
            if (it.isbn() == item.isbn() && it.unitPrice() == item.unitPrice()) {
                it.increase(item.quantity());
                return;
            }
        items_.push_back(item);
    }
    void addItem(const Book& b, int qty) { addItem(OrderItem(b, qty)); }

    double total() const {
        double t = 0;
        for (const auto& it : items_) t += it.subtotal();
        return t;
    }
    int itemCount() const {
        int n = 0;
        for (const auto& it : items_) n += it.quantity();
        return n;
    }

    std::string receipt() const {
        std::ostringstream o;
        const std::string line(62, '-'), dbl(62, '=');
        o << dbl << "\n" << std::setw(37) << "BOOKSHOP RECEIPT" << "\n" << dbl << "\n";
        o << "Order #" << id_ << "    Date: " << timestamp_ << "\n";
        o << "Customer: " << customerName_ << "    Cashier: " << cashier_ << "\n" << line << "\n";
        o << std::left << std::setw(30) << "Title" << std::right << std::setw(5) << "Qty" << std::setw(12)
          << "Unit price" << std::setw(15) << "Subtotal" << "\n" << line << "\n";
        for (const auto& it : items_)
            o << std::left << std::setw(30) << util::trunc(it.title(), 30) << std::right << std::setw(5)
              << it.quantity() << std::setw(12) << util::money(it.unitPrice()) << std::setw(15)
              << util::money(it.subtotal()) << "\n";
        o << line << "\n" << std::left << std::setw(47) << "TOTAL (" + std::to_string(itemCount()) + " items)"
          << std::right << std::setw(15) << util::money(total()) << "\n" << dbl << "\n"
          << std::setw(40) << "Thank you for shopping with us!" << "\n";
        return o.str();
    }

    // One ORDER line followed by one ITEM line per item.
    std::vector<std::string> serialize() const {
        std::vector<std::string> out;
        out.push_back("ORDER|" + std::to_string(id_) + "|" + std::to_string(customerId_) + "|" + customerName_ +
                      "|" + cashier_ + "|" + timestamp_);
        for (const auto& it : items_) {
            std::ostringstream o;
            o << "ITEM|" << it.isbn() << "|" << it.title() << "|" << std::fixed << std::setprecision(2)
              << it.unitPrice() << "|" << it.quantity();
            out.push_back(o.str());
        }
        return out;
    }

private:
    int id_, customerId_;
    std::string customerName_, cashier_, timestamp_;
    std::vector<OrderItem> items_;
};
