#pragma once
// StorageManager: persists everything in plain pipe-delimited text files inside one data folder.
//   books.txt, customers.txt, orders.txt, users.txt
// Lines starting with '#' are comments. A bad line is reported and skipped; it never crashes the app.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <vector>
#include "Customer.h"
#include "Inventory.h"
#include "Order.h"
#include "User.h"

class StorageManager {
public:
    explicit StorageManager(const std::string& dir) : dir_(dir) {}

    const std::filesystem::path& directory() const { return dir_; }

    // ---------- books ----------
    void saveBooks(const Inventory& inv) const {
        std::vector<std::string> lines{"# kind|isbn|title|author|category|price|quantity|extra"};
        for (const Book* b : inv.all()) lines.push_back(b->serialize());
        writeLines("books.txt", lines);
    }
    void loadBooks(Inventory& inv) const {
        for (const auto& l : readLines("books.txt"))
            guarded("books.txt", l, [&] { inv.add(Book::deserialize(l)); });
    }

    // ---------- customers ----------
    void saveCustomers(const std::vector<Customer>& cs) const {
        std::vector<std::string> lines{"# id|name|phone|email|orderIds(comma separated)"};
        for (const auto& c : cs) lines.push_back(c.serialize());
        writeLines("customers.txt", lines);
    }
    void loadCustomers(std::vector<Customer>& cs) const {
        for (const auto& l : readLines("customers.txt"))
            guarded("customers.txt", l, [&] { cs.push_back(Customer::deserialize(l)); });
    }

    // ---------- orders ----------
    void saveOrders(const std::vector<Order>& os) const {
        std::vector<std::string> lines{
            "# ORDER|id|customerId|customerName|cashier|timestamp   followed by   ITEM|isbn|title|unitPrice|qty"};
        for (const auto& o : os)
            for (const auto& s : o.serialize()) lines.push_back(s);
        writeLines("orders.txt", lines);
    }
    void loadOrders(std::vector<Order>& os) const {
        for (const auto& l : readLines("orders.txt")) {
            guarded("orders.txt", l, [&] {
                auto f = util::split(l, '|');
                if (f[0] == "ORDER") {
                    if (f.size() != 6) throw ValidationException("Malformed ORDER record");
                    os.emplace_back(util::parseInt(f[1]), util::parseInt(f[2]), f[3], f[4], f[5]);
                } else if (f[0] == "ITEM") {
                    if (f.size() != 5 || os.empty()) throw ValidationException("Malformed ITEM record");
                    os.back().addItem(OrderItem(f[1], f[2], util::parseDouble(f[3]), util::parseInt(f[4])));
                } else {
                    throw ValidationException("Unknown record type");
                }
            });
        }
    }

    // ---------- users ----------
    void saveUsers(const std::vector<std::unique_ptr<User>>& us) const {
        std::vector<std::string> lines{"# role|username|passwordHash"};
        for (const auto& u : us) lines.push_back(u->serialize());
        writeLines("users.txt", lines);
    }
    void loadUsers(std::vector<std::unique_ptr<User>>& us) const {
        for (const auto& l : readLines("users.txt"))
            guarded("users.txt", l, [&] { us.push_back(User::deserialize(l)); });
    }

    // ---------- receipts ----------
    void saveReceipt(const Order& o) const {
        namespace fs = std::filesystem;
        try {
            fs::create_directories(dir_ / "receipts");
        } catch (const fs::filesystem_error& e) {
            throw StorageException(std::string("Cannot create receipts folder: ") + e.what());
        }
        std::ofstream out(dir_ / "receipts" / ("receipt_" + std::to_string(o.id()) + ".txt"));
        if (!out) throw StorageException("Cannot write receipt file");
        out << o.receipt();
    }

private:
    std::filesystem::path dir_;

    template <typename F>
    void guarded(const std::string& file, const std::string& line, F f) const {
        try {
            f();
        } catch (const BookshopException& e) {
            std::cerr << "[warning] " << file << ": skipped bad line (" << e.what() << "): " << line << "\n";
        }
    }

    std::vector<std::string> readLines(const std::string& name) const {
        std::vector<std::string> out;
        std::ifstream in(dir_ / name);
        if (!in) return out;  // missing file = empty data set
        std::string line;
        while (std::getline(in, line)) {
            line = util::trim(line);
            if (line.empty() || line[0] == '#') continue;
            out.push_back(line);
        }
        return out;
    }

    void writeLines(const std::string& name, const std::vector<std::string>& lines) const {
        namespace fs = std::filesystem;
        try {
            fs::create_directories(dir_);
            const fs::path tmp = dir_ / (name + ".tmp"), dst = dir_ / name;
            {
                std::ofstream out(tmp);
                if (!out) throw StorageException("Cannot write " + tmp.string());
                for (const auto& l : lines) out << l << '\n';
                out.flush();
                if (!out) throw StorageException("Write failed for " + tmp.string());
            }
            fs::rename(tmp, dst);  // write-then-rename so a crash never leaves a half-written file
        } catch (const fs::filesystem_error& e) {
            throw StorageException(std::string("File system error: ") + e.what());
        }
    }
};
