# Bookshop Management System (C++17, OOP, Qt GUI)

## Fedora - build and run the GUI
```bash
sudo dnf install gcc-c++ cmake make qt6-qtbase-devel
cmake -S . -B build
cmake --build build
./build/bookshop_gui        # run from this folder so ./data is found
```
Login: `admin` / `admin123` (full access) or `cashier` / `cash123` (sales, customers, search only).

A console version is built too: `./build/bookshop`.

* `include/`  - classes (Book, Customer, Order, Inventory, User, StorageManager, MainWindow, BookshopApp, exceptions)
* `src/` - `gui_main.cpp` + `MainWindow.cpp` (GUI), `main.cpp` (console)
* `data/` - sample data (15 books, 4 customers, 7 orders, 2 users)
* `docs/` - UML class diagram (PNG/SVG/DOT), USER_MANUAL.md, REPORT.md
# Book-managment-system-with-cpp-using-oop-
# Book-managment-system-with-cpp-using-oop-
# Book-managment-system-with-cpp-using-oop-
