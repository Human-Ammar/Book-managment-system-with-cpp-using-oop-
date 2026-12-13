#pragma once
// MainWindow: the Qt GUI. Four tabs (Inventory, Customers, Sales, Reports) on top of the same
// domain classes used by the console version (Inventory, Customer, Order, User, StorageManager).
#include <QMainWindow>
#include <QMessageBox>
#include <memory>
#include <string>
#include <vector>
#include "Customer.h"
#include "Inventory.h"
#include "Order.h"
#include "StorageManager.h"
#include "User.h"

class QTabWidget;
class QTableWidget;
class QLineEdit;
class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QDateEdit;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(const std::string& dataDir);
    bool login();  // shows the login dialog; false = user cancelled / too many failures

private:
    struct CartLine {
        std::string isbn;
        int qty;
    };

    // ---- model (same classes as the console version) ----
    StorageManager storage_;
    Inventory inv_;
    std::vector<Customer> customers_;
    std::vector<Order> orders_;
    std::vector<std::unique_ptr<User>> users_;
    User* user_ = nullptr;
    std::vector<CartLine> cart_;

    // ---- widgets ----
    QTabWidget* tabs_ = nullptr;
    // inventory tab
    QLineEdit* searchEdit_ = nullptr;
    QComboBox* fieldBox_ = nullptr;
    QTableWidget* booksTable_ = nullptr;
    QLabel* alertLabel_ = nullptr;
    QPushButton *addBookBtn_ = nullptr, *editBookBtn_ = nullptr, *delBookBtn_ = nullptr, *restockBtn_ = nullptr;
    // customers tab
    QTableWidget* custTable_ = nullptr;
    QPushButton *addCustBtn_ = nullptr, *editCustBtn_ = nullptr, *delCustBtn_ = nullptr;
    // sales tab
    QComboBox* saleCustBox_ = nullptr;
    QComboBox* saleBookBox_ = nullptr;
    QSpinBox* saleQty_ = nullptr;
    QTableWidget* cartTable_ = nullptr;
    QLabel* totalLabel_ = nullptr;
    // reports tab
    QDateEdit* reportDate_ = nullptr;
    QTableWidget* dailyTable_ = nullptr;
    QLabel* dailyTotalLabel_ = nullptr;
    QTableWidget* bestTable_ = nullptr;

    // ---- construction ----
    void buildUi();
    QWidget* buildInventoryTab();
    QWidget* buildCustomersTab();
    QWidget* buildSalesTab();
    QWidget* buildReportsTab();
    void applyPermissions();

    // ---- refresh views ----
    void refreshBooks();
    void refreshCustomers();
    void refreshSaleChoices();
    void refreshCart();
    void refreshReports();
    void refreshAll();

    // ---- actions ----
    void addBook();
    void editBook();
    void deleteBook();
    void restockBook();
    void addCustomer();
    void editCustomer();
    void deleteCustomer();
    void addToCart();
    void removeFromCart();
    void clearCart();
    void checkout();

    // ---- helpers ----
    const Customer* findCustomer(int id) const;
    Customer* findCustomer(int id);
    int nextCustomerId() const;
    int nextOrderId() const;
    double cartTotal() const;
    void showText(const QString& title, const QString& text);

    // Runs f(); any BookshopException becomes a message box instead of a crash.
    template <typename F>
    void guarded(F f) {
        try {
            f();
        } catch (const BookshopException& e) {
            QMessageBox::warning(this, "Error", QString::fromStdString(e.what()));
        }
    }
    void bind(QPushButton* b, void (MainWindow::*fn)());
};
