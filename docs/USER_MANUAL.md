# Bookshop Management System - User Manual

## 0. GUI quick start (Fedora)

```bash
sudo dnf install gcc-c++ cmake make qt6-qtbase-devel
cmake -S . -B build && cmake --build build
./build/bookshop_gui
```
Log in (`admin`/`admin123` or `cashier`/`cash123`). The window has four tabs:

* **Inventory** - type in the search box to filter instantly (choose the field on the right). Buttons: Add, Edit, Delete, Restock (select a row first). Stock of 5 or fewer is red; the line at the bottom summarises alerts.
* **Customers** - Register / Edit / Delete (delete is admin only); shows number of orders and total spent.
* **Sales** - choose a customer (or Walk-in) and a book, set Qty, press *Add to sale*. The table is the Current Sale with a running total. *Checkout* saves the order, reduces stock and shows the receipt. Out-of-stock books and too-large quantities show an error message.
* **Reports** - pick a date for the daily total; best-selling books are listed below.

Cashiers have the book-editing buttons and the Reports tab disabled. Sections 1-5 below describe the console version, which has the same features.

## 1. Build and run (console version)

Requirements: a C++17 compiler (g++ 9+ or clang++), `make` (optional).

```bash
# Linux / macOS / Windows (MSYS2 or MinGW)
make                      # or: g++ -std=c++17 -Iinclude src/main.cpp -o bookshop
./bookshop                # uses the ./data folder (sample data included)
./bookshop --data mydata  # use another data folder (created automatically)
./bookshop --no-color     # disable red low-stock colouring (old Windows consoles)
```

Run it from the project folder so that `data/` is found.

## 2. Accounts

| Role    | Username  | Password   | Can do |
|---------|-----------|------------|--------|
| Admin   | `admin`   | `admin123` | Everything |
| Cashier | `cashier` | `cash123`  | Search catalog, manage customers, process sales |

Cashiers cannot add/edit/delete/restock books, delete customers, view reports or manage users.
You get 3 login attempts. Leave the username empty to quit. Admins can add users and change
passwords in **Main menu -> 5) Users**.

## 3. Navigation

Type the number of a menu item and press Enter. `0` always goes back / logs out.
The four "tabs" of the specification are the menus **Inventory**, **Customers**, **Sales**, **Reports**.

### 3.1 Inventory
| Option | What it does |
|---|---|
| List all books | Table sorted by title. Stock of **5 or fewer is red and tagged `LOW`**; zero is tagged `OUT`. |
| Search / filter | Pick a field (anything, title, author, ISBN, category) and type text. Case-insensitive, partial match. |
| Add book | Choose type (Book / Textbook / Novel), then ISBN, title, author, category, price, quantity (+ edition or genre). ISBN must be a valid ISBN-10/13 (check digit is verified; hyphens allowed). |
| Edit book | Press Enter to keep the current value of a field. ISBN cannot be changed. |
| Delete book | Asks for confirmation. Old receipts are unaffected. |
| Restock | Adds received copies to the stock. |
| Low-stock alerts | Lists every book with 5 or fewer copies, lowest first. |

### 3.2 Customers
Register (name required; phone 7-15 digits and email optional but validated), edit, delete (admin),
search by name, and view a customer's purchase history with the total spent.

### 3.3 Sales (the "Current Sale" panel)
1. **Select customer** by id (`0` = walk-in customer).
2. **Add book to sale**: enter ISBN and quantity. Out-of-stock books and quantities above the stock are refused.
3. **Show current sale** displays lines and the running total.
4. **Remove line** / **Cancel sale** to correct mistakes.
5. **CHECKOUT**: confirms, deducts stock, stores the order, adds it to the customer's history, prints the receipt
   and saves it as `data/receipts/receipt_<id>.txt`. A warning is shown if a sold book became low/out of stock.
6. **Reprint a receipt** by order id.

The current sale stays in memory while you move between menus, but is not saved if you quit.

### 3.4 Reports (admin)
* **Daily sales total** - enter a date `YYYY-MM-DD` (Enter = today): orders, books sold, total.
* **Best-selling books** - top 10 by copies sold, with revenue.
* **All orders** - full list and lifetime sales.

## 4. Data files (folder `data/`)

Plain text, one record per line, fields separated by `|`. Lines starting with `#` are comments.

| File | Format |
|---|---|
| `books.txt` | `kind|isbn|title|author|category|price|quantity|extra` (kind = Book, Textbook or Novel; extra = edition / genre) |
| `customers.txt` | `id|name|phone|email|orderIds` |
| `orders.txt` | `ORDER|id|customerId|name|cashier|timestamp` followed by `ITEM|isbn|title|unitPrice|qty` lines |
| `users.txt` | `role|username|passwordHash` |

Files are saved after every change. A corrupt line is skipped with a `[warning]` message instead of crashing the program.
To start fresh, delete the folder: default accounts are re-created on the next start.

## 5. Common messages

| Message | Meaning |
|---|---|
| `Invalid ISBN` | Wrong length or failed check digit. |
| `A book with that ISBN already exists` | Use Restock instead of Add. |
| `Insufficient stock for ISBN ...` | Requested more than available (or book is out of stock). |
| `No book / customer / order with ...` | The id or ISBN does not exist. |
| `... accounts are not allowed to ...` | Your role lacks permission. |
