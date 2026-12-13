#include "MainWindow.h"

#include <QApplication>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

QString qs(const std::string& s) { return QString::fromStdString(s); }
std::string ss(const QString& s) { return s.trimmed().toStdString(); }

QTableWidget* makeTable(const QStringList& headers) {
    auto* t = new QTableWidget(0, headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->verticalHeader()->setVisible(false);
    t->horizontalHeader()->setStretchLastSection(true);
    return t;
}

// Adds a row; 'key' is stored in the first cell so we can find the selected record later.
int addRow(QTableWidget* t, const QStringList& cells, const QVariant& key = QVariant(),
           const QList<int>& rightAligned = {}) {
    int r = t->rowCount();
    t->insertRow(r);
    for (int c = 0; c < cells.size(); ++c) {
        auto* it = new QTableWidgetItem(cells[c]);
        if (rightAligned.contains(c)) it->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        if (c == 0) it->setData(Qt::UserRole, key);
        t->setItem(r, c, it);
    }
    return r;
}

void markRed(QTableWidget* t, int row, int col) {
    if (auto* it = t->item(row, col)) {
        it->setForeground(Qt::red);
        QFont f = it->font();
        f.setBold(true);
        it->setFont(f);
    }
}

QVariant selectedKey(QTableWidget* t) {
    int r = t->currentRow();
    if (r < 0 || !t->item(r, 0)) throw RecordNotFoundException("Please select a row first");
    return t->item(r, 0)->data(Qt::UserRole);
}

// ---------------------------------------------------------------- Book dialog (add + edit)
class BookDialog : public QDialog {
public:
    BookDialog(QWidget* parent, const Book* existing = nullptr) : QDialog(parent) {
        setWindowTitle(existing ? "Edit book" : "Add book");
        type_ = new QComboBox;
        type_->addItems({"Book", "Textbook", "Novel"});
        isbn_ = new QLineEdit;
        title_ = new QLineEdit;
        author_ = new QLineEdit;
        category_ = new QLineEdit;
        extra_ = new QLineEdit;
        extra_->setPlaceholderText("Textbook: edition number  |  Novel: genre");
        price_ = new QDoubleSpinBox;
        price_->setRange(0, 100000);
        price_->setDecimals(2);
        price_->setPrefix("$ ");
        qty_ = new QSpinBox;
        qty_->setRange(0, 1000000);

        auto* form = new QFormLayout;
        form->addRow("Type", type_);
        form->addRow("ISBN", isbn_);
        form->addRow("Title", title_);
        form->addRow("Author", author_);
        form->addRow("Category", category_);
        form->addRow("Price", price_);
        form->addRow("Quantity", qty_);
        form->addRow("Edition / Genre", extra_);

        if (existing) {
            type_->setCurrentText(qs(existing->kind()));
            type_->setEnabled(false);
            isbn_->setText(qs(existing->isbn()));
            isbn_->setEnabled(false);  // ISBN is the key
            title_->setText(qs(existing->title()));
            author_->setText(qs(existing->author()));
            category_->setText(qs(existing->category()));
            price_->setValue(existing->price());
            qty_->setValue(existing->quantity());
            extra_->setText(qs(existing->extra()));
        }

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            try {
                built_ = build();  // all validation happens in the Book constructors/setters
                accept();
            } catch (const BookshopException& e) {
                QMessageBox::warning(this, "Invalid data", qs(e.what()));
            }
        });
        auto* lay = new QVBoxLayout(this);
        lay->addLayout(form);
        lay->addWidget(buttons);
    }
    std::unique_ptr<Book> take() { return std::move(built_); }

private:
    std::unique_ptr<Book> build() const {
        const std::string i = ss(isbn_->text()), t = ss(title_->text()), a = ss(author_->text()),
                          c = ss(category_->text()), x = ss(extra_->text());
        const double p = price_->value();
        const int q = qty_->value();
        switch (type_->currentIndex()) {
            case 1: return std::make_unique<Textbook>(i, t, a, c, p, q, util::parseInt(x));
            case 2: return std::make_unique<Novel>(i, t, a, c, p, q, x);
            default: return std::make_unique<Book>(i, t, a, c, p, q);
        }
    }
    QComboBox* type_;
    QLineEdit *isbn_, *title_, *author_, *category_, *extra_;
    QDoubleSpinBox* price_;
    QSpinBox* qty_;
    std::unique_ptr<Book> built_;
};

// ---------------------------------------------------------------- Customer dialog
class CustomerDialog : public QDialog {
public:
    CustomerDialog(QWidget* parent, int id, const Customer* existing = nullptr) : QDialog(parent), id_(id) {
        setWindowTitle(existing ? "Edit customer" : "Register customer");
        name_ = new QLineEdit;
        phone_ = new QLineEdit;
        email_ = new QLineEdit;
        if (existing) {
            name_->setText(qs(existing->name()));
            phone_->setText(qs(existing->phone()));
            email_->setText(qs(existing->email()));
        }
        auto* form = new QFormLayout;
        form->addRow("Name", name_);
        form->addRow("Phone", phone_);
        form->addRow("Email", email_);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            try {
                built_ = std::make_unique<Customer>(id_, ss(name_->text()), ss(phone_->text()), ss(email_->text()));
                accept();
            } catch (const BookshopException& e) {
                QMessageBox::warning(this, "Invalid data", qs(e.what()));
            }
        });
        auto* lay = new QVBoxLayout(this);
        lay->addLayout(form);
        lay->addWidget(buttons);
    }
    std::unique_ptr<Customer> take() { return std::move(built_); }

private:
    int id_;
    QLineEdit *name_, *phone_, *email_;
    std::unique_ptr<Customer> built_;
};

}  // namespace

// ====================================================================== MainWindow
MainWindow::MainWindow(const std::string& dataDir) : storage_(dataDir) {
    storage_.loadBooks(inv_);
    storage_.loadCustomers(customers_);
    storage_.loadOrders(orders_);
    storage_.loadUsers(users_);
    if (users_.empty()) {  // first run: create default accounts
        users_.push_back(User::create("Admin", "admin", "admin123"));
        users_.push_back(User::create("Cashier", "cashier", "cash123"));
        storage_.saveUsers(users_);
    }
    setWindowTitle("Bookshop Management System");
    buildUi();
}

bool MainWindow::login() {
    QDialog dlg;
    dlg.setWindowTitle("Bookshop - Login");
    auto* name = new QLineEdit;
    auto* pass = new QLineEdit;
    pass->setEchoMode(QLineEdit::Password);
    auto* hint = new QLabel("Demo accounts:  admin / admin123   |   cashier / cash123");
    hint->setStyleSheet("color: gray");
    auto* form = new QFormLayout;
    form->addRow("Username", name);
    form->addRow("Password", pass);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    auto* lay = new QVBoxLayout(&dlg);
    lay->addLayout(form);
    lay->addWidget(hint);
    lay->addWidget(buttons);

    for (int attempt = 0; attempt < 3; ++attempt) {
        pass->clear();
        if (dlg.exec() != QDialog::Accepted) return false;
        for (auto& u : users_)
            if (u->username() == ss(name->text()) && u->checkPassword(pass->text().toStdString())) {
                user_ = u.get();
                applyPermissions();
                statusBar()->showMessage(qs("Logged in as " + user_->username() + " (" + user_->role() + ")"));
                return true;
            }
        QMessageBox::warning(nullptr, "Login failed", "Wrong username or password.");
    }
    return false;
}

void MainWindow::bind(QPushButton* b, void (MainWindow::*fn)()) {
    connect(b, &QPushButton::clicked, this, [this, fn] { guarded([&] { (this->*fn)(); }); });
}

void MainWindow::buildUi() {
    tabs_ = new QTabWidget;
    tabs_->addTab(buildInventoryTab(), "Inventory");
    tabs_->addTab(buildCustomersTab(), "Customers");
    tabs_->addTab(buildSalesTab(), "Sales");
    tabs_->addTab(buildReportsTab(), "Reports");
    setCentralWidget(tabs_);
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int) { refreshAll(); });
    refreshAll();
}

void MainWindow::applyPermissions() {
    const bool edit = user_->can(Permission::EditCatalog);
    for (auto* b : {addBookBtn_, editBookBtn_, delBookBtn_, restockBtn_}) b->setEnabled(edit);
    delCustBtn_->setEnabled(user_->can(Permission::DeleteCustomers));
    tabs_->setTabEnabled(3, user_->can(Permission::ViewReports));
}

// ---------------------------------------------------------------- tab builders
QWidget* MainWindow::buildInventoryTab() {
    auto* w = new QWidget;
    searchEdit_ = new QLineEdit;
    searchEdit_->setPlaceholderText("Search...");
    searchEdit_->setClearButtonEnabled(true);
    fieldBox_ = new QComboBox;
    fieldBox_->addItems({"Any field", "Title", "Author", "ISBN", "Category"});  // same order as SearchField
    addBookBtn_ = new QPushButton("Add");
    editBookBtn_ = new QPushButton("Edit");
    delBookBtn_ = new QPushButton("Delete");
    restockBtn_ = new QPushButton("Restock");
    booksTable_ = makeTable({"ISBN", "Title", "Author", "Category", "Type", "Price", "Stock", "Status"});
    booksTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    alertLabel_ = new QLabel;

    auto* top = new QHBoxLayout;
    top->addWidget(new QLabel("Search:"));
    top->addWidget(searchEdit_, 1);
    top->addWidget(fieldBox_);
    top->addSpacing(20);
    for (auto* b : {addBookBtn_, editBookBtn_, delBookBtn_, restockBtn_}) top->addWidget(b);
    auto* lay = new QVBoxLayout(w);
    lay->addLayout(top);
    lay->addWidget(booksTable_);
    lay->addWidget(alertLabel_);

    connect(searchEdit_, &QLineEdit::textChanged, this, [this] { refreshBooks(); });
    connect(fieldBox_, &QComboBox::currentIndexChanged, this, [this] { refreshBooks(); });
    bind(addBookBtn_, &MainWindow::addBook);
    bind(editBookBtn_, &MainWindow::editBook);
    bind(delBookBtn_, &MainWindow::deleteBook);
    bind(restockBtn_, &MainWindow::restockBook);
    return w;
}

QWidget* MainWindow::buildCustomersTab() {
    auto* w = new QWidget;
    addCustBtn_ = new QPushButton("Register");
    editCustBtn_ = new QPushButton("Edit");
    delCustBtn_ = new QPushButton("Delete");
    custTable_ = makeTable({"ID", "Name", "Phone", "Email", "Orders", "Total spent"});
    custTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    auto* top = new QHBoxLayout;
    top->addWidget(addCustBtn_);
    top->addWidget(editCustBtn_);
    top->addWidget(delCustBtn_);
    top->addStretch();
    auto* lay = new QVBoxLayout(w);
    lay->addLayout(top);
    lay->addWidget(custTable_);
    bind(addCustBtn_, &MainWindow::addCustomer);
    bind(editCustBtn_, &MainWindow::editCustomer);
    bind(delCustBtn_, &MainWindow::deleteCustomer);
    return w;
}

QWidget* MainWindow::buildSalesTab() {
    auto* w = new QWidget;
    saleCustBox_ = new QComboBox;
    saleBookBox_ = new QComboBox;
    saleBookBox_->setMinimumWidth(320);
    saleQty_ = new QSpinBox;
    saleQty_->setRange(1, 10000);
    auto* addBtn = new QPushButton("Add to sale");
    auto* remBtn = new QPushButton("Remove selected");
    auto* clrBtn = new QPushButton("Clear sale");
    auto* outBtn = new QPushButton("Checkout");
    outBtn->setStyleSheet("font-weight: bold; padding: 8px 24px;");
    cartTable_ = makeTable({"Title", "Qty", "Unit price", "Subtotal"});
    cartTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    totalLabel_ = new QLabel("Total: $0.00");
    totalLabel_->setStyleSheet("font-size: 20px; font-weight: bold;");

    auto* pick = new QHBoxLayout;
    pick->addWidget(new QLabel("Customer:"));
    pick->addWidget(saleCustBox_);
    pick->addSpacing(20);
    pick->addWidget(new QLabel("Book:"));
    pick->addWidget(saleBookBox_, 1);
    pick->addWidget(new QLabel("Qty:"));
    pick->addWidget(saleQty_);
    pick->addWidget(addBtn);
    auto* bottom = new QHBoxLayout;
    bottom->addWidget(remBtn);
    bottom->addWidget(clrBtn);
    bottom->addStretch();
    bottom->addWidget(totalLabel_);
    bottom->addSpacing(20);
    bottom->addWidget(outBtn);
    auto* lay = new QVBoxLayout(w);
    lay->addWidget(new QLabel("<b>Current Sale</b>"));
    lay->addLayout(pick);
    lay->addWidget(cartTable_);
    lay->addLayout(bottom);

    bind(addBtn, &MainWindow::addToCart);
    bind(remBtn, &MainWindow::removeFromCart);
    bind(clrBtn, &MainWindow::clearCart);
    bind(outBtn, &MainWindow::checkout);
    return w;
}

QWidget* MainWindow::buildReportsTab() {
    auto* w = new QWidget;
    reportDate_ = new QDateEdit(QDate::currentDate());
    reportDate_->setCalendarPopup(true);
    reportDate_->setDisplayFormat("yyyy-MM-dd");
    dailyTable_ = makeTable({"Order #", "Time", "Customer", "Cashier", "Items", "Total"});
    dailyTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    dailyTotalLabel_ = new QLabel;
    dailyTotalLabel_->setStyleSheet("font-size: 16px; font-weight: bold;");
    bestTable_ = makeTable({"#", "Title", "ISBN", "Copies sold", "Revenue"});
    bestTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);

    auto* top = new QHBoxLayout;
    top->addWidget(new QLabel("<b>Daily sales</b>   Date:"));
    top->addWidget(reportDate_);
    top->addStretch();
    top->addWidget(dailyTotalLabel_);
    auto* lay = new QVBoxLayout(w);
    lay->addLayout(top);
    lay->addWidget(dailyTable_, 1);
    lay->addWidget(new QLabel("<b>Best-selling books</b>"));
    lay->addWidget(bestTable_, 1);
    connect(reportDate_, &QDateEdit::dateChanged, this, [this] { refreshReports(); });
    return w;
}

// ---------------------------------------------------------------- refresh
void MainWindow::refreshAll() {
    refreshBooks();
    refreshCustomers();
    refreshSaleChoices();
    refreshCart();
    refreshReports();
}

void MainWindow::refreshBooks() {
    auto field = static_cast<SearchField>(fieldBox_->currentIndex());
    auto books = inv_.search(ss(searchEdit_->text()), field);
    booksTable_->setRowCount(0);
    for (const Book* b : books) {
        const char* status = b->isOutOfStock() ? "OUT OF STOCK" : b->isLowStock() ? "LOW" : "OK";
        int r = addRow(booksTable_,
                       {qs(b->isbn()), qs(b->title()), qs(b->author()), qs(b->category()), qs(b->kind()),
                        qs(util::money(b->price())), QString::number(b->quantity()), status},
                       qs(b->isbn()), {5, 6});
        if (b->isLowStock()) {  // low-stock quantities are shown in red
            markRed(booksTable_, r, 6);
            markRed(booksTable_, r, 7);
        }
    }
    booksTable_->resizeColumnsToContents();
    booksTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    int low = 0, out = 0;
    for (const Book* b : inv_.lowStock()) (b->isOutOfStock() ? out : low)++;
    if (low + out == 0) {
        alertLabel_->setText("All books sufficiently stocked.");
        alertLabel_->setStyleSheet("color: green");
    } else {
        alertLabel_->setText(QString("Stock alert: %1 book(s) low (%2 or fewer), %3 out of stock.")
                                 .arg(low).arg(Book::LOW_STOCK_THRESHOLD).arg(out));
        alertLabel_->setStyleSheet("color: red; font-weight: bold");
    }
}

void MainWindow::refreshCustomers() {
    custTable_->setRowCount(0);
    for (const auto& c : customers_) {
        double spent = 0;
        for (const auto& o : orders_)
            if (o.customerId() == c.id()) spent += o.total();
        addRow(custTable_, {QString::number(c.id()), qs(c.name()), qs(c.phone()), qs(c.email()),
                            QString::number(c.history().size()), qs(util::money(spent))},
               c.id(), {0, 4, 5});
    }
    custTable_->resizeColumnsToContents();
    custTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
}

void MainWindow::refreshSaleChoices() {
    const QVariant keepCust = saleCustBox_->currentData();
    const QVariant keepBook = saleBookBox_->currentData();
    saleCustBox_->clear();
    saleCustBox_->addItem("Walk-in customer", 0);
    for (const auto& c : customers_) saleCustBox_->addItem(QString("%1 - %2").arg(c.id()).arg(qs(c.name())), c.id());
    saleBookBox_->clear();
    for (const Book* b : inv_.all()) {
        QString label = QString("%1  (%2)  %3").arg(qs(b->title()), qs(util::money(b->price())),
                                                    b->isOutOfStock() ? "OUT OF STOCK"
                                                                      : QString("%1 in stock").arg(b->quantity()));
        saleBookBox_->addItem(label, qs(b->isbn()));
    }
    int i = saleCustBox_->findData(keepCust);
    if (i >= 0) saleCustBox_->setCurrentIndex(i);
    i = saleBookBox_->findData(keepBook);
    if (i >= 0) saleBookBox_->setCurrentIndex(i);
}

void MainWindow::refreshCart() {
    cartTable_->setRowCount(0);
    for (const auto& l : cart_) {
        const Book& b = inv_.find(l.isbn);
        addRow(cartTable_, {qs(b.title()), QString::number(l.qty), qs(util::money(b.price())),
                            qs(util::money(b.price() * l.qty))},
               qs(l.isbn), {1, 2, 3});
    }
    totalLabel_->setText("Total: " + qs(util::money(cartTotal())));
}

void MainWindow::refreshReports() {
    const std::string day = reportDate_->date().toString("yyyy-MM-dd").toStdString();
    dailyTable_->setRowCount(0);
    double total = 0;
    int n = 0;
    for (const auto& o : orders_)
        if (o.date() == day) {
            addRow(dailyTable_, {QString::number(o.id()), qs(o.timestamp().substr(11)), qs(o.customerName()),
                                 qs(o.cashier()), QString::number(o.itemCount()), qs(util::money(o.total()))},
                   o.id(), {0, 4, 5});
            total += o.total();
            ++n;
        }
    dailyTotalLabel_->setText(QString("Orders: %1     DAILY TOTAL: %2").arg(n).arg(qs(util::money(total))));
    dailyTable_->resizeColumnsToContents();
    dailyTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);

    struct Row {
        std::string title;
        int qty = 0;
        double revenue = 0;
    };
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
    bestTable_->setRowCount(0);
    for (size_t i = 0; i < v.size() && i < 10; ++i)
        addRow(bestTable_, {QString::number(i + 1), qs(v[i].second.title), qs(v[i].first),
                            QString::number(v[i].second.qty), qs(util::money(v[i].second.revenue))},
               qs(v[i].first), {0, 3, 4});
    bestTable_->resizeColumnsToContents();
    bestTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
}

// ---------------------------------------------------------------- inventory actions
void MainWindow::addBook() {
    BookDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;
    inv_.add(dlg.take());  // throws DuplicateRecordException if the ISBN exists
    storage_.saveBooks(inv_);
    refreshAll();
}

void MainWindow::editBook() {
    Book& b = inv_.find(selectedKey(booksTable_).toString().toStdString());
    BookDialog dlg(this, &b);
    if (dlg.exec() != QDialog::Accepted) return;
    auto nb = dlg.take();  // already validated by the dialog
    b.setTitle(nb->title());
    b.setAuthor(nb->author());
    b.setCategory(nb->category());
    b.setPrice(nb->price());
    b.setQuantity(nb->quantity());
    if (auto* tb = dynamic_cast<Textbook*>(&b)) tb->setEdition(static_cast<Textbook*>(nb.get())->edition());
    if (auto* nv = dynamic_cast<Novel*>(&b)) nv->setGenre(static_cast<Novel*>(nb.get())->genre());
    storage_.saveBooks(inv_);
    refreshAll();
}

void MainWindow::deleteBook() {
    const std::string isbn = selectedKey(booksTable_).toString().toStdString();
    const Book& b = inv_.find(isbn);
    if (QMessageBox::question(this, "Delete book", "Delete '" + qs(b.title()) + "'?") != QMessageBox::Yes) return;
    inv_.remove(isbn);
    cart_.erase(std::remove_if(cart_.begin(), cart_.end(), [&](const CartLine& l) { return l.isbn == isbn; }),
                cart_.end());
    storage_.saveBooks(inv_);
    refreshAll();
}

void MainWindow::restockBook() {
    Book& b = inv_.find(selectedKey(booksTable_).toString().toStdString());
    bool ok = false;
    int n = QInputDialog::getInt(this, "Restock", "Copies received for\n" + qs(b.title()), 1, 1, 100000, 1, &ok);
    if (!ok) return;
    b.addStock(n);
    storage_.saveBooks(inv_);
    refreshAll();
}

// ---------------------------------------------------------------- customer actions
const Customer* MainWindow::findCustomer(int id) const {
    for (const auto& c : customers_)
        if (c.id() == id) return &c;
    return nullptr;
}
Customer* MainWindow::findCustomer(int id) {
    for (auto& c : customers_)
        if (c.id() == id) return &c;
    return nullptr;
}
int MainWindow::nextCustomerId() const {
    int m = 0;
    for (const auto& c : customers_) m = std::max(m, c.id());
    return m + 1;
}
int MainWindow::nextOrderId() const {
    int m = 0;
    for (const auto& o : orders_) m = std::max(m, o.id());
    return m + 1;
}

void MainWindow::addCustomer() {
    CustomerDialog dlg(this, nextCustomerId());
    if (dlg.exec() != QDialog::Accepted) return;
    customers_.push_back(*dlg.take());
    storage_.saveCustomers(customers_);
    refreshAll();
}

void MainWindow::editCustomer() {
    Customer* c = findCustomer(selectedKey(custTable_).toInt());
    if (!c) throw RecordNotFoundException("Customer not found");
    CustomerDialog dlg(this, c->id(), c);
    if (dlg.exec() != QDialog::Accepted) return;
    auto nc = dlg.take();
    c->setName(nc->name());
    c->setPhone(nc->phone());
    c->setEmail(nc->email());
    storage_.saveCustomers(customers_);
    refreshAll();
}

void MainWindow::deleteCustomer() {
    const int id = selectedKey(custTable_).toInt();
    Customer* c = findCustomer(id);
    if (!c) throw RecordNotFoundException("Customer not found");
    if (QMessageBox::question(this, "Delete customer", "Delete '" + qs(c->name()) + "'?") != QMessageBox::Yes) return;
    customers_.erase(std::remove_if(customers_.begin(), customers_.end(), [&](const Customer& x) { return x.id() == id; }),
                     customers_.end());
    storage_.saveCustomers(customers_);
    refreshAll();
}

// ---------------------------------------------------------------- sales
double MainWindow::cartTotal() const {
    double t = 0;
    for (const auto& l : cart_) t += inv_.find(l.isbn).price() * l.qty;
    return t;
}

void MainWindow::addToCart() {
    if (saleBookBox_->currentIndex() < 0) throw RecordNotFoundException("There are no books to sell");
    Book& b = inv_.find(saleBookBox_->currentData().toString().toStdString());
    const int qty = saleQty_->value();
    int already = 0;
    for (const auto& l : cart_)
        if (l.isbn == b.isbn()) already = l.qty;
    if (b.isOutOfStock()) throw InsufficientStockException(b.isbn(), qty, 0);  // out-of-stock handling
    if (already + qty > b.quantity()) throw InsufficientStockException(b.isbn(), already + qty, b.quantity());
    bool found = false;
    for (auto& l : cart_)
        if (l.isbn == b.isbn()) {
            l.qty += qty;
            found = true;
        }
    if (!found) cart_.push_back({b.isbn(), qty});
    refreshCart();
}

void MainWindow::removeFromCart() {
    const std::string isbn = selectedKey(cartTable_).toString().toStdString();
    cart_.erase(std::remove_if(cart_.begin(), cart_.end(), [&](const CartLine& l) { return l.isbn == isbn; }),
                cart_.end());
    refreshCart();
}

void MainWindow::clearCart() {
    cart_.clear();
    refreshCart();
}

void MainWindow::checkout() {
    if (cart_.empty()) throw ValidationException("The current sale is empty");
    for (const auto& l : cart_) {  // validate everything first: all-or-nothing
        const Book& b = inv_.find(l.isbn);
        if (l.qty > b.quantity()) throw InsufficientStockException(l.isbn, l.qty, b.quantity());
    }
    const int custId = saleCustBox_->currentData().toInt();
    const Customer* cust = findCustomer(custId);
    Order order(nextOrderId(), custId, cust ? cust->name() : "Walk-in customer", user_->username(), util::now());
    for (const auto& l : cart_) {
        Book& b = inv_.find(l.isbn);
        order.addItem(b, l.qty);
        b.reduceStock(l.qty);
    }
    orders_.push_back(order);
    if (cust) findCustomer(custId)->addPurchase(order.id());
    storage_.saveBooks(inv_);
    storage_.saveCustomers(customers_);
    storage_.saveOrders(orders_);
    storage_.saveReceipt(order);

    QStringList warnings;
    for (const auto& l : cart_) {
        const Book& b = inv_.find(l.isbn);
        if (b.isLowStock())
            warnings << QString("%1: %2 (%3 left)").arg(qs(b.title()), b.isOutOfStock() ? "OUT OF STOCK" : "low stock").arg(b.quantity());
    }
    cart_.clear();
    refreshAll();
    showText("Receipt #" + QString::number(order.id()), qs(order.receipt()));
    if (!warnings.isEmpty()) QMessageBox::warning(this, "Stock alert", warnings.join("\n"));
}

void MainWindow::showText(const QString& title, const QString& text) {
    QDialog dlg(this);
    dlg.setWindowTitle(title);
    auto* box = new QPlainTextEdit(text);
    box->setReadOnly(true);
    box->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    auto* close = new QPushButton("Close");
    connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
    auto* lay = new QVBoxLayout(&dlg);
    lay->addWidget(box);
    lay->addWidget(close);
    dlg.resize(620, 420);
    dlg.exec();
}
