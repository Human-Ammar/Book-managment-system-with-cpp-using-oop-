// Bookshop Management System - entry point.
// Usage: bookshop [--data <folder>] [--no-color]
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "BookshopApp.h"

int main(int argc, char** argv) {
    std::string dataDir = "data";
    bool color = std::getenv("NO_COLOR") == nullptr;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--no-color")) color = false;
        else if (!std::strcmp(argv[i], "--data") && i + 1 < argc) dataDir = argv[++i];
        else {
            std::cerr << "Usage: " << argv[0] << " [--data <folder>] [--no-color]\n";
            return 2;
        }
    }
    BookshopApp app(dataDir, color);
    return app.run();
}
