#pragma once
// User (abstract) with Admin and Cashier subclasses: role-based permissions via polymorphism.
#include <memory>
#include <string>
#include "Exceptions.h"
#include "Utils.h"

enum class Permission {
    ViewCatalog,
    EditCatalog,      // add / edit / delete / restock books
    ManageCustomers,  // register / edit customers
    DeleteCustomers,
    ProcessSales,
    ViewReports,
    ManageUsers
};

class User {
public:
    virtual ~User() = default;

    const std::string& username() const { return username_; }

    virtual std::string role() const = 0;
    virtual bool can(Permission p) const = 0;
    virtual std::string welcome() const = 0;

    bool checkPassword(const std::string& plain) const { return hash(username_, plain) == hash_; }
    void changePassword(const std::string& plain) {
        validatePassword(plain);
        hash_ = hash(username_, plain);
    }

    std::string serialize() const { return role() + "|" + username_ + "|" + hash_; }

    static std::string hash(const std::string& username, const std::string& plain) {
        return util::fnv1aHex(username + ":" + plain);  // username acts as salt
    }
    static void validatePassword(const std::string& p) {
        if (p.size() < 4) throw ValidationException("Password must be at least 4 characters");
    }

    static std::unique_ptr<User> create(const std::string& role, const std::string& username,
                                        const std::string& plainPassword);
    static std::unique_ptr<User> deserialize(const std::string& line);

protected:
    User(const std::string& username, const std::string& hash) : username_(username), hash_(hash) {}

private:
    std::string username_, hash_;
};

class Admin : public User {
public:
    Admin(const std::string& u, const std::string& h) : User(u, h) {}
    std::string role() const override { return "Admin"; }
    bool can(Permission) const override { return true; }
    std::string welcome() const override { return "Administrator - full access"; }
};

class Cashier : public User {
public:
    Cashier(const std::string& u, const std::string& h) : User(u, h) {}
    std::string role() const override { return "Cashier"; }
    bool can(Permission p) const override {
        switch (p) {
            case Permission::ViewCatalog:
            case Permission::ManageCustomers:
            case Permission::ProcessSales: return true;
            default: return false;
        }
    }
    std::string welcome() const override { return "Cashier - sales, customers, catalog search"; }
};

inline std::unique_ptr<User> User::create(const std::string& role, const std::string& username,
                                          const std::string& plainPassword) {
    const std::string name = util::clean(username);
    if (name.empty()) throw ValidationException("Username cannot be empty");
    for (char c : name)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_')
            throw ValidationException("Username may only contain letters, digits and '_'");
    validatePassword(plainPassword);
    const std::string h = hash(name, plainPassword);
    if (role == "Admin") return std::make_unique<Admin>(name, h);
    if (role == "Cashier") return std::make_unique<Cashier>(name, h);
    throw ValidationException("Unknown role '" + role + "'");
}

inline std::unique_ptr<User> User::deserialize(const std::string& line) {
    auto f = util::split(line, '|');
    if (f.size() != 3) throw ValidationException("Malformed user record");
    if (f[0] == "Admin") return std::make_unique<Admin>(f[1], f[2]);
    if (f[0] == "Cashier") return std::make_unique<Cashier>(f[1], f[2]);
    throw ValidationException("Unknown role '" + f[0] + "'");
}
