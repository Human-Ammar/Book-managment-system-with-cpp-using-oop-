#pragma once
// BookshopApp: console UI (tabs = menus: Inventory, Customers, Sales, Reports) tying all classes together.
#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <vector>
#include "Customer.h"
#include "Inventory.h"
#include "Order.h"
#include "StorageManager.h"
#include "User.h"

class BookshopApp {
public:
    BookshopApp(const std::string& dataDir, bool color) : storage_(dataDir), color_(color) {}

    int run() {
        try {
            loadAll();
            std::cout << "\n=========== BOOKSHOP MANAGEMENT SYSTEM ===========\n"
                      << "Data folder: " << storage_.directory().string() << "\n";
            while (login()) {
                mainMenu();
                current_ = nullptr;
            }
            std::cout << "Goodbye!\n";
        } catch (const InputClosed&) {
            std::cout << "\n(input closed) Goodbye!\n";
        } catch (const BookshopException& e) {
            std::cerr << "Fatal error: " << e.what() << "\n";
            return 1;
        }
        return 0;
    }

private:
    struct CartLine {
        std::string isbn;
        int qty;
    };

    StorageManager storage_;
    Inventory inventory_;
    std::vector<Customer> customers_;
    std::vector<Order> orders_;
    std::vector<std::unique_ptr<User>> users_;
    User* current_ = nullptr;
    bool color_;

    // current sale ("Current Sale" panel)
    int cartCustomerId_ = 0;  // 0 = walk-in customer
    std::vector<CartLine> cart_;

    // ------------------------------------------------------------------ input helpers
    static std::string ask(const std::string& label) {
        std::cout << label << ": " << std::flush;
        std::string s;
        if (!std::getline(std::cin, s)) throw InputClosed();
        return util::trim(s);
    }
    static int askInt(const std::string& label) {
        while (true) {
            try {
                return util::parseInt(ask(label));
            } catch (const ValidationException& e) {
                std::cout << "  " << e.what() << " - try again.\n";
            }
        }
    }
    static double askDouble(const std::string& label) {
        while (true) {
            try {
                return util::parseDouble(ask(label));
            } catch (const ValidationException& e) {
                std::cout << "  " << e.what() << " - try again.\n";
            }
        }
    }
    static bool confirm(const std::string& q) {
        std::string a = util::lower(ask(q + " (y/n)"));
        return a == "y" || a == "yes";
    }

    void require(Permission p, const char* what) const {
        if (!current_->can(p))
            throw PermissionDeniedException(current_->role() + " accounts are not allowed to " + what);
    }

    // ------------------------------------------------------------------ persistence
    void loadAll() {
        storage_.loadBooks(inventory_);
        storage_.loadCustomers(customers_);
        storage_.loadOrders(orders_);
        storage_.loadUsers(users_);
        if (users_.empty()) {
            users_.push_back(User::create("Admin", "admin", "admin123"));
            users_.push_back(User::create("Cashier", "cashier", "cash123"));
            storage_.saveUsers(users_);
            std::cout << "(first run: default accounts admin/admin123 and cashier/cash123 created)\n";
        }
    }
    void saveBooks() const { storage_.saveBooks(inventory_); }
    void saveCustomers() const { storage_.saveCustomers(customers_); }

    // ------------------------------------------------------------------ display helpers
    std::string red(const std::string& s) const { return color_ ? "\033[31m" + s + "\033[0m" : s; }
    static std::string padLeft(const std::string& s, size_t w) { return s.size() >= w ? s : std::string(w - s.size(), ' ') + s; }
    static std::string padRight(const std::string& s, size_t w) { return s.size() >= w ? s : s + std::string(w - s.size(), ' '); }

    void printBooks(const std::vector<const Book*>& v) const {
        if (v.empty()) {
            std::cout << "  (no books found)\n";
            return;
        }
        std::cout << padRight("ISBN", 15) << padRight("Title", 31) << padRight("Author", 21) << padRight("Category", 14)
                  << padRight("Type", 10) << padLeft("Price", 9) << padLeft("Stock", 10) << "\n"
                  << std::string(110, '-') << "\n";
        for (const Book* b : v) {
            std::string stock = std::to_string(b->quantity());
            if (b->isOutOfStock()) stock += " OUT";
            else if (b->isLowStock()) stock += " LOW";
            stock = padLeft(stock, 10);
            std::cout << padRight(b->isbn(), 15) << padRight(util::trunc(b->title(), 30), 31)
                      << padRight(util::trunc(b->author(), 20), 21) << padRight(util::trunc(b->category(), 13), 14)
                      << padRight(b->kind(), 10) << padLeft(util::money(b->price()), 9)
                      << (b->isLowStock() ? red(stock) : stock) << "\n";
        }
        std::cout << v.size() << " book(s). Stock shown in red = " << Book::LOW_STOCK_THRESHOLD
                  << " or fewer (LOW) / zero (OUT).\n";
    }

    void printCustomers(const std::vector<const Customer*>& v) const {
        if (v.empty()) {
            std::cout << "  (no customers)\n";
            return;
        }
        std::cout << padRight("ID", 6) << padRight("Name", 26) << padRight("Phone", 18) << padRight("Email", 28)
                  << padLeft("Orders", 8) << "\n" << std::string(86, '-') << "\n";
        for (const Customer* c : v)
            std::cout << padRight(std::to_string(c->id()), 6) << padRight(util::trunc(c->name(), 25), 26)
                      << padRight(util::trunc(c->phone(), 17), 18) << padRight(util::trunc(c->email(), 27), 28)
                      << padLeft(std::to_string(c->history().size()), 8) << "\n";
    }

    // ------------------------------------------------------------------ lookup helpers
    Customer& findCustomer(int id) {
        for (auto& c : customers_)
            if (c.id() == id) return c;
        throw RecordNotFoundException("No customer with id " + std::to_string(id));
    }
    const Order& findOrder(int id) const {
        for (const auto& o : orders_)
            if (o.id() == id) return o;
        throw RecordNotFoundException("No order with id " + std::to_string(id));
    }
    int nextCustomerId() const {
        int m = 0;
        for (const auto& c : customers_) m = std::max(m, c.id());
        return m + 1;
    }
    int nextOrderId() const {
        int m = 0;
        for (const auto& o : orders_) m = std::max(m, o.id());
        return m + 1;
    }

    // ------------------------------------------------------------------ login / main menu
    bool login() {
        std::cout << "\n--- LOGIN (leave username empty to quit) ---\n";
        for (int attempt = 0; attempt < 3; ++attempt) {
            std::string u = ask("Username");
            if (u.empty()) return false;
            std::string p = ask("Password");
            try {
                for (auto& usr : users_)
                    if (usr->username() == u && usr->checkPassword(p)) {
                        current_ = usr.get();
                        std::cout << "\nWelcome, " << u << " [" << current_->welcome() << "]\n";
                        return true;
                    }
                throw AuthenticationException("Wrong username or password");
            } catch (const AuthenticationException& e) {
                std::cout << "Error: " << e.what() << " (" << (2 - attempt) << " attempt(s) left)\n";
            }
        }
        std::cout << "Too many failed attempts.\n";
        return false;
    }

    void mainMenu() {
        while (true) {
            std::cout << "\n=== MAIN MENU  (" << current_->username() << " / " << current_->role() << ") ===\n"
                      << " 1) Inventory\n 2) Customers\n 3) Sales";
            if (!cart_.empty()) std::cout << "   [current sale: " << cart_.size() << " line(s)]";
            std::cout << "\n 4) Reports\n 5) Users (admin)\n 0) Logout\n";
            std::string c = ask("Choice");
            if (c == "0") return;
            try {
                if (c == "1") inventoryMenu();
                else if (c == "2") customersMenu();
                else if (c == "3") salesMenu();
                else if (c == "4") reportsMenu();
                else if (c == "5") usersMenu();
                else std::cout << "Invalid choice.\n";
            } catch (const BookshopException& e) {
                std::cout << "Error: " << e.what() << "\n";
            }
        }
    }

    // ------------------------------------------------------------------ INVENTORY tab
    void inventoryMenu() {
        while (true) {
            std::cout << "\n--- INVENTORY ---\n 1) List all books\n 2) Search / filter\n 3) Add book\n 4) Edit book\n"
                         " 5) Delete book\n 6) Restock a book\n 7) Low-stock / out-of-stock alerts\n 0) Back\n";
            std::string c = ask("Choice");
            try {
                if (c == "0") return;
                else if (c == "1") printBooks(inventory_.all());
                else if (c == "2") searchBooks();
                else if (c == "3") addBook();
                else if (c == "4") editBook();
                else if (c == "5") deleteBook();
                else if (c == "6") restock();
                else if (c == "7") lowStockAlerts();
                else std::cout << "Invalid choice.\n";
            } catch (const BookshopException& e) {
                std::cout << "Error: " << e.what() << "\n";
            }
        }
    }

    void searchBooks() {
        std::cout << "Search in: 1) Anything  2) Title  3) Author  4) ISBN  5) Category\n";
        int f = askInt("Field");
        SearchField field = f == 2 ? SearchField::Title : f == 3 ? SearchField::Author
                          : f == 4 ? SearchField::ISBN : f == 5 ? SearchField::Category : SearchField::Any;
        if (field == SearchField::Category) {
            std::cout << "Categories:";
            for (const auto& c : inventory_.categories()) std::cout << " [" << c << "]";
            std::cout << "\n";
        }
        printBooks(inventory_.search(ask("Search text"), field));
    }

    void addBook() {
        require(Permission::EditCatalog, "add books");
        std::cout << "Type: 1) Book  2) Textbook  3) Novel\n";
        int t = askInt("Type");
        std::string isbn = ask("ISBN (10 or 13 digits, hyphens allowed)");
        util::normalizeISBN(isbn);  // fail fast before asking for the rest
        if (inventory_.contains(isbn)) throw DuplicateRecordException("A book with that ISBN already exists");
        std::string title = ask("Title"), author = ask("Author"), cat = ask("Category");
        double price = askDouble("Price");
        int qty = askInt("Quantity");
        std::unique_ptr<Book> b;
        if (t == 2) b = std::make_unique<Textbook>(isbn, title, author, cat, price, qty, askInt("Edition"));
        else if (t == 3) b = std::make_unique<Novel>(isbn, title, author, cat, price, qty, ask("Genre"));
        else b = std::make_unique<Book>(isbn, title, author, cat, price, qty);
        std::cout << "Added: " << b->describe() << "\n";
        inventory_.add(std::move(b));
        saveBooks();
    }

    void editBook() {
        require(Permission::EditCatalog, "edit books");
        Book& b = inventory_.find(ask("ISBN of the book to edit"));
        std::cout << "Editing: " << b.describe() << "  (press Enter to keep a value)\n";
        std::string title = ask("Title [" + b.title() + "]");
        std::string author = ask("Author [" + b.author() + "]");
        std::string cat = ask("Category [" + b.category() + "]");
        std::string price = ask("Price [" + util::money(b.price()) + "]");
        std::string qty = ask("Quantity [" + std::to_string(b.quantity()) + "]");
        // parse numbers first so a typo cannot leave the book half-edited
        double newPrice = price.empty() ? b.price() : util::parseDouble(price);
        int newQty = qty.empty() ? b.quantity() : util::parseInt(qty);
        if (newPrice < 0) throw ValidationException("Price cannot be negative");
        if (newQty < 0) throw ValidationException("Quantity cannot be negative");
        if (!title.empty()) b.setTitle(title);
        if (!author.empty()) b.setAuthor(author);
        if (!cat.empty()) b.setCategory(cat);
        b.setPrice(newPrice);
        b.setQuantity(newQty);
        saveBooks();
        std::cout << "Saved.\n";
    }

    void deleteBook() {
        require(Permission::EditCatalog, "delete books");
        Book& b = inventory_.find(ask("ISBN of the book to delete"));
        if (confirm("Delete '" + b.title() + "'?")) {
            std::string isbn = b.isbn();
            inventory_.remove(isbn);
            cart_.erase(std::remove_if(cart_.begin(), cart_.end(), [&](const CartLine& l) { return l.isbn == isbn; }),
                        cart_.end());
            saveBooks();
            std::cout << "Deleted. (Past receipts are not affected.)\n";
        }
    }

    void restock() {
        require(Permission::EditCatalog, "restock books");
        Book& b = inventory_.find(ask("ISBN"));
        int n = askInt("Copies received");
        b.addStock(n);
        saveBooks();
        std::cout << b.title() << " now has " << b.quantity() << " in stock.\n";
    }

    void lowStockAlerts() const {
        auto v = inventory_.lowStock();
        std::cout << red("!! STOCK ALERTS !!") << "\n";
        printBooks(v);
    }

    // ------------------------------------------------------------------ CUSTOMERS tab
    void customersMenu() {
        while (true) {
            std::cout << "\n--- CUSTOMERS ---\n 1) List customers\n 2) Search by name\n 3) Register customer\n"
                         " 4) Edit customer\n 5) Delete customer\n 6) Purchase history\n 0) Back\n";
            std::string c = ask("Choice");
            try {
                if (c == "0") return;
                else if (c == "1") listCustomers("");
                else if (c == "2") listCustomers(ask("Name contains"));
                else if (c == "3") registerCustomer();
                else if (c == "4") editCustomer();
                else if (c == "5") deleteCustomer();
                else if (c == "6") customerHistory();
                else std::cout << "Invalid choice.\n";
            } catch (const BookshopException& e) {
                std::cout << "Error: " << e.what() << "\n";
            }
        }
    }

    void listCustomers(const std::string& q) const {
        std::vector<const Customer*> v;
        for (const auto& c : customers_)
            if (q.empty() || util::containsCI(c.name(), q)) v.push_back(&c);
        printCustomers(v);
    }

    void registerCustomer() {
        require(Permission::ManageCustomers, "register customers");
        std::string name = ask("Name"), phone = ask("Phone (optional)"), email = ask("Email (optional)");
        Customer c(nextCustomerId(), name, phone, email);
        std::cout << "Registered customer #" << c.id() << " - " << c.name() << "\n";
        customers_.push_back(c);
        saveCustomers();
    }

    void editCustomer() {
        require(Permission::ManageCustomers, "edit customers");
        Customer& c = findCustomer(askInt("Customer id"));
        std::string name = ask("Name [" + c.name() + "]"), phone = ask("Phone [" + c.phone() + "]"),
                    email = ask("Email [" + c.email() + "]");
        Customer probe = c;  // validate on a copy so a bad value cannot leave a half-edited record
        if (!name.empty()) probe.setName(name);
        if (!phone.empty()) probe.setPhone(phone);
        if (!email.empty()) probe.setEmail(email);
        c = probe;
        saveCustomers();
        std::cout << "Saved.\n";
    }

    void deleteCustomer() {
        require(Permission::DeleteCustomers, "delete customers");
        int id = askInt("Customer id");
        Customer& c = findCustomer(id);
        if (confirm("Delete customer '" + c.name() + "'?")) {
            customers_.erase(std::remove_if(customers_.begin(), customers_.end(), [&](const Customer& x) { return x.id() == id; }),
                             customers_.end());
            if (cartCustomerId_ == id) cartCustomerId_ = 0;
            saveCustomers();
            std::cout << "Deleted.\n";
        }
    }

    void customerHistory() {
        Customer& c = findCustomer(askInt("Customer id"));
        std::cout << "Purchase history of " << c.name() << ":\n";
        if (c.history().empty()) std::cout << "  (no purchases yet)\n";
        double sum = 0;
        for (int id : c.history()) {
            try {
                const Order& o = findOrder(id);
                std::cout << "  Order #" << o.id() << "  " << o.timestamp() << "  " << o.itemCount() << " item(s)  "
                          << util::money(o.total()) << "\n";
                sum += o.total();
            } catch (const RecordNotFoundException&) {
                std::cout << "  Order #" << id << " (record missing)\n";
            }
        }
        if (!c.history().empty()) std::cout << "  Total spent: " << util::money(sum) << "\n";
    }

    // ------------------------------------------------------------------ SALES tab
    void salesMenu() {
        require(Permission::ProcessSales, "process sales");
        while (true) {
            std::cout << "\n--- SALES ---\n 1) Select customer\n 2) Add book to sale\n 3) Remove line from sale\n"
                         " 4) Show current sale\n 5) CHECKOUT\n 6) Cancel / clear sale\n 7) Reprint a receipt\n 0) Back\n";
            std::string c = ask("Choice");
            try {
                if (c == "0") return;
                else if (c == "1") selectCustomer();
                else if (c == "2") addToCart();
                else if (c == "3") removeFromCart();
                else if (c == "4") showCart();
                else if (c == "5") checkout();
                else if (c == "6") { cart_.clear(); cartCustomerId_ = 0; std::cout << "Sale cleared.\n"; }
                else if (c == "7") std::cout << findOrder(askInt("Order id")).receipt();
                else std::cout << "Invalid choice.\n";
            } catch (const BookshopException& e) {
                std::cout << "Error: " << e.what() << "\n";
            }
        }
    }

    std::string cartCustomerName() {
        return cartCustomerId_ == 0 ? "Walk-in customer" : findCustomer(cartCustomerId_).name();
    }

    void selectCustomer() {
        int id = askInt("Customer id (0 = walk-in)");
        if (id != 0) findCustomer(id);
        cartCustomerId_ = id;
        std::cout << "Customer: " << cartCustomerName() << "\n";
    }

    int inCart(const std::string& isbn) const {
        for (const auto& l : cart_)
            if (l.isbn == isbn) return l.qty;
        return 0;
    }

    void addToCart() {
        Book& b = inventory_.find(ask("ISBN"));
        if (b.isOutOfStock()) throw InsufficientStockException(b.isbn(), 1, 0);
        std::cout << b.describe() << " - " << util::money(b.price()) << ", " << b.quantity() << " in stock\n";
        int qty = askInt("Quantity");
        if (qty <= 0) throw ValidationException("Quantity must be positive");
        int already = inCart(b.isbn());
        if (already + qty > b.quantity()) throw InsufficientStockException(b.isbn(), already + qty, b.quantity());
        bool found = false;
        for (auto& l : cart_)
            if (l.isbn == b.isbn()) { l.qty += qty; found = true; }
        if (!found) cart_.push_back({b.isbn(), qty});
        showCart();
    }

    void removeFromCart() {
        if (cart_.empty()) throw ValidationException("The current sale is empty");
        showCart();
        std::string isbn = util::stripISBN(ask("ISBN to remove"));
        auto it = std::find_if(cart_.begin(), cart_.end(), [&](const CartLine& l) { return l.isbn == isbn; });
        if (it == cart_.end()) throw RecordNotFoundException("That book is not in the current sale");
        cart_.erase(it);
        showCart();
    }

    double cartTotal() const {
        double t = 0;
        for (const auto& l : cart_) t += inventory_.find(l.isbn).price() * l.qty;
        return t;
    }

    void showCart() {
        std::cout << "\n+-- CURRENT SALE --  Customer: " << cartCustomerName() << "\n";
        if (cart_.empty()) std::cout << "|  (empty)\n";
        for (const auto& l : cart_) {
            const Book& b = inventory_.find(l.isbn);
            std::cout << "|  " << padRight(util::trunc(b.title(), 32), 33) << padLeft(std::to_string(l.qty), 3) << " x "
                      << padLeft(util::money(b.price()), 8) << " = " << padLeft(util::money(b.price() * l.qty), 9) << "\n";
        }
        std::cout << "+-- TOTAL: " << util::money(cartTotal()) << "\n";
    }

    void checkout() {
        if (cart_.empty()) throw ValidationException("The current sale is empty");
        // 1. re-validate every line against current stock BEFORE changing anything (all-or-nothing)
        for (const auto& l : cart_) {
            const Book& b = inventory_.find(l.isbn);
            if (l.qty > b.quantity()) throw InsufficientStockException(l.isbn, l.qty, b.quantity());
        }
        showCart();
        if (!confirm("Complete this sale?")) return;
        Order order(nextOrderId(), cartCustomerId_, cartCustomerName(), current_->username(), util::now());
        for (const auto& l : cart_) {
            Book& b = inventory_.find(l.isbn);
            order.addItem(b, l.qty);
            b.reduceStock(l.qty);
        }
        orders_.push_back(order);
        if (cartCustomerId_ != 0) findCustomer(cartCustomerId_).addPurchase(order.id());
        storage_.saveBooks(inventory_);
        storage_.saveCustomers(customers_);
        storage_.saveOrders(orders_);
        storage_.saveReceipt(order);
        std::cout << "\n" << order.receipt();
        std::cout << "(receipt saved to " << (storage_.directory() / "receipts").string() << ")\n";
        for (const auto& l : cart_) {
            const Book& b = inventory_.find(l.isbn);
            if (b.isLowStock())
                std::cout << red("ALERT: '" + b.title() + "' is " + (b.isOutOfStock() ? "OUT OF STOCK" : "low on stock") +
                                 " (" + std::to_string(b.quantity()) + " left)") << "\n";
        }
        cart_.clear();
        cartCustomerId_ = 0;
    }

    // ------------------------------------------------------------------ REPORTS tab
    void reportsMenu() {
        require(Permission::ViewReports, "view reports");
        while (true) {
            std::cout << "\n--- REPORTS ---\n 1) Daily sales total\n 2) Best-selling books\n 3) All orders\n 0) Back\n";
            std::string c = ask("Choice");
            try {
                if (c == "0") return;
                else if (c == "1") dailyReport();
                else if (c == "2") bestSellers();
                else if (c == "3") allOrders();
                else std::cout << "Invalid choice.\n";
            } catch (const BookshopException& e) {
                std::cout << "Error: " << e.what() << "\n";
            }
        }
    }

    void dailyReport() const {
        std::string d = ask("Date YYYY-MM-DD (Enter = today)");
        if (d.empty()) d = util::today();
        double total = 0;
        int n = 0, items = 0;
        std::cout << "\nSales on " << d << ":\n";
        for (const auto& o : orders_)
            if (o.date() == d) {
                std::cout << "  Order #" << padRight(std::to_string(o.id()), 4) << o.timestamp().substr(11) << "  "
                          << padRight(util::trunc(o.customerName(), 22), 23) << padLeft(std::to_string(o.itemCount()), 3)
                          << " item(s)  " << padLeft(util::money(o.total()), 10) << "\n";
                total += o.total();
                items += o.itemCount();
                ++n;
            }
        if (n == 0) std::cout << "  (no sales)\n";
        std::cout << "Orders: " << n << "   Books sold: " << items << "   DAILY TOTAL: " << util::money(total) << "\n";
    }

    void bestSellers() const {
        struct Row { std::string title; int qty = 0; double revenue = 0; };
        std::map<std::string, Row> m;
        for (const auto& o : orders_)
            for (const auto& it : o.items()) {
                Row& r = m[it.isbn()];
                r.title = it.title();
                r.qty += it.quantity();
                r.revenue += it.subtotal();
            }
        std::vector<std::pair<std::string, Row>> v(m.begin(), m.end());
        std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) {
            return a.second.qty != b.second.qty ? a.second.qty > b.second.qty : a.second.revenue > b.second.revenue;
        });
        if (v.empty()) { std::cout << "  (no sales yet)\n"; return; }
        std::cout << "\n" << padRight("#", 4) << padRight("Title", 34) << padRight("ISBN", 15) << padLeft("Sold", 6)
                  << padLeft("Revenue", 12) << "\n" << std::string(71, '-') << "\n";
        for (size_t i = 0; i < v.size() && i < 10; ++i)
            std::cout << padRight(std::to_string(i + 1), 4) << padRight(util::trunc(v[i].second.title, 33), 34)
                      << padRight(v[i].first, 15) << padLeft(std::to_string(v[i].second.qty), 6)
                      << padLeft(util::money(v[i].second.revenue), 12) << "\n";
    }

    void allOrders() const {
        if (orders_.empty()) { std::cout << "  (no orders)\n"; return; }
        double sum = 0;
        for (const auto& o : orders_) {
            std::cout << "  #" << padRight(std::to_string(o.id()), 4) << o.timestamp() << "  "
                      << padRight(util::trunc(o.customerName(), 22), 23) << padRight(o.cashier(), 10)
                      << padLeft(util::money(o.total()), 10) << "\n";
            sum += o.total();
        }
        std::cout << "  Lifetime sales: " << util::money(sum) << " in " << orders_.size() << " order(s)\n";
    }

    // ------------------------------------------------------------------ USERS (admin)
    void usersMenu() {
        require(Permission::ManageUsers, "manage users");
        while (true) {
            std::cout << "\n--- USERS ---\n 1) List users\n 2) Add user\n 3) Change a password\n 0) Back\n";
            std::string c = ask("Choice");
            try {
                if (c == "0") return;
                else if (c == "1") for (const auto& u : users_) std::cout << "  " << padRight(u->username(), 16) << u->role() << "\n";
                else if (c == "2") {
                    std::string name = ask("Username");
                    for (const auto& u : users_)
                        if (u->username() == name) throw DuplicateRecordException("Username already exists");
                    std::string role = ask("Role (Admin/Cashier)");
                    users_.push_back(User::create(role, name, ask("Password")));
                    storage_.saveUsers(users_);
                    std::cout << "User created.\n";
                } else if (c == "3") {
                    std::string name = ask("Username");
                    User* target = nullptr;
                    for (auto& u : users_) if (u->username() == name) target = u.get();
                    if (!target) throw RecordNotFoundException("No user '" + name + "'");
                    target->changePassword(ask("New password"));
                    storage_.saveUsers(users_);
                    std::cout << "Password changed.\n";
                } else std::cout << "Invalid choice.\n";
            } catch (const BookshopException& e) {
                std::cout << "Error: " << e.what() << "\n";
            }
        }
    }
};
