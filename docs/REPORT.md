# Bookshop Management System - Final Report

## 1. Overview
A console application in C++17 that manages a bookshop's inventory, customers and sales, with role-based
login (Admin / Cashier), low-stock alerts, sales reports and persistent file storage. The "tabs" of the sample GUI
(Inventory, Customers, Sales, Reports) are implemented as menus, and the Current Sale panel as a cart with a running
total and a Checkout action. The brief allowed "a menu or GUI"; a console menu keeps the project portable (standard
library only) and lets the design effort go into the class model.

**GUI:** `MainWindow` (Qt Widgets) is a second presentation class using the *same* domain classes unchanged, which shows the
benefit of keeping Book, Inventory, Order, User and StorageManager free of any I/O. Validation lives in the domain classes:
the dialogs just construct the objects and show any `BookshopException` in a message box.

## 2. Architecture
Layers: **domain classes** (Book, Customer, Order, User) - **services** (Inventory, StorageManager) -
**presentation** (BookshopApp). Domain classes know nothing about files or the console; BookshopApp is the only class
that does input/output. The project is header-only (`include/*.h` plus `src/main.cpp`) so it builds with one command.
See `UML_class_diagram.png`.

| Class | Responsibility |
|---|---|
| `Book`, `Textbook`, `Novel` | Book data with validation and stock operations; subtypes add edition / genre |
| `Customer` | Customer data and list of order ids (purchase history) |
| `Inventory` | Owns all books (`std::map<isbn, unique_ptr<Book>>`): add, remove, find, search, low-stock list |
| `OrderItem` / `Order` | One purchased line / a whole transaction with total and receipt |
| `User` (abstract), `Admin`, `Cashier` | Login and role permissions |
| `StorageManager` | Reads/writes all data files |
| `BookshopApp` | Menus, cart, checkout, reports |
| `BookshopException` family | Typed errors |

## 3. OOP concepts and where they appear
* **Encapsulation** - every data member is private. Setters validate: price >= 0, quantity >= 0, non-empty title/author,
  valid ISBN (check digit), customer phone/email format, password length. The ISBN is the record key and has no setter.
  `reduceStock()` refuses to go below zero.
* **Inheritance** - `Admin` and `Cashier` derive from abstract `User`; `Textbook` and `Novel` derive from `Book`;
  all exceptions derive from `BookshopException` (itself a `std::runtime_error`).
* **Polymorphism** - `User::can(Permission)` is pure virtual, each role answers differently, so the application never
  tests `if (role == "Admin")`. `Book::kind()`, `extra()` and `describe()` are virtual: the inventory holds
  `unique_ptr<Book>` and serialisation/printing works for every subtype. Virtual destructor in both hierarchies.
* **Association / composition** - `Order` owns its `OrderItem`s (composition); `OrderItem` is created from a `Book`;
  `Inventory` owns its books; `Order` refers to a `Customer` by id.
* **Exception handling** - `InsufficientStockException`, `InvalidISBNException`, `RecordNotFoundException`,
  `DuplicateRecordException`, `ValidationException`, `PermissionDeniedException`, `AuthenticationException`,
  `StorageException`. Each menu loop catches `BookshopException`, prints the message and continues, so a user mistake
  never ends the program.

## 4. Design decisions
1. **Order items store a snapshot** (ISBN, title, unit price). If a book's price changes or the book is deleted, old
   receipts and reports remain correct - as in a real accounting record.
2. **Checkout is all-or-nothing.** Stock for every cart line is validated first; only then are quantities deducted,
   so a failure cannot leave half a sale applied.
3. **Low stock** is a single constant (`Book::LOW_STOCK_THRESHOLD = 5`) used by the red table cells, the alert list
   and the post-sale warning. Out-of-stock books cannot be added to a sale.
4. **Storage in text files** (`|` separated, `#` comments) - readable, editable by hand, no dependency. The field
   separator is stripped from user input (`util::clean`). Saves are write-to-temp-then-rename so a crash cannot
   corrupt a data file. Unreadable lines are skipped with a warning.
5. **Permissions, not role names.** A `Permission` enum plus virtual `can()` makes it easy to add a new role
   (e.g. Manager) by writing one class.
6. **ISBN validation** implements the real ISBN-10 and ISBN-13 check-digit algorithms.
7. **IDs**: customers and orders get `max(id)+1`; id 0 is the built-in walk-in customer.

## 5. Testing
Built with `g++ -std=c++17 -Wall -Wextra` with zero warnings. Scripted sessions on the sample data verified: login success/failure;
search by field; invalid and duplicate ISBN rejected; add book; checkout (stock reduced, order and receipt saved,
customer history updated); requested quantity above stock rejected; out-of-stock book rejected; Cashier denied
delete/reports/users; daily total and best-seller reports; corrupt data line skipped with a warning.

## 6. Limitations and future work
* Console interface; a Qt front-end could reuse all classes unchanged because they do no I/O.
* Passwords use a salted FNV-1a hash and are typed with echo on - adequate for a course project, but a real system
  should use bcrypt/argon2 and a hidden password prompt.
* Text files do not support concurrent users; a database (SQLite) behind `StorageManager` would.
* Possible extras: returns/refunds, discounts, tax, supplier orders, unit tests (Catch2/GoogleTest).
