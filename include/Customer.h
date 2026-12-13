#pragma once
// Customer: personal data plus purchase history (list of order ids).
#include <string>
#include <vector>
#include "Exceptions.h"
#include "Utils.h"

class Customer {
public:
    Customer(int id, const std::string& name, const std::string& phone, const std::string& email)
        : id_(id) {
        if (id < 0) throw ValidationException("Customer id cannot be negative");
        setName(name);
        setPhone(phone);
        setEmail(email);
    }

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& phone() const { return phone_; }
    const std::string& email() const { return email_; }
    const std::vector<int>& history() const { return orderIds_; }

    void setName(const std::string& n) {
        std::string v = util::clean(n);
        if (v.empty()) throw ValidationException("Customer name cannot be empty");
        name_ = v;
    }
    void setPhone(const std::string& p) {
        std::string v = util::clean(p);
        int digits = 0;
        for (char c : v) {
            if (std::isdigit(static_cast<unsigned char>(c))) ++digits;
            else if (!(c == '+' || c == '-' || c == ' ' || c == '(' || c == ')'))
                throw ValidationException("Phone may only contain digits, + - ( ) and spaces");
        }
        if (!v.empty() && (digits < 7 || digits > 15))
            throw ValidationException("Phone number must have 7 to 15 digits");
        phone_ = v;
    }
    void setEmail(const std::string& e) {
        std::string v = util::clean(e);
        if (!v.empty()) {
            size_t at = v.find('@');
            if (at == std::string::npos || at == 0 || v.find('.', at) == std::string::npos ||
                v.find(' ') != std::string::npos)
                throw ValidationException("Invalid email address: " + v);
        }
        email_ = v;
    }

    void addPurchase(int orderId) { orderIds_.push_back(orderId); }

    std::string serialize() const {
        std::string ids;
        for (size_t i = 0; i < orderIds_.size(); ++i) ids += (i ? "," : "") + std::to_string(orderIds_[i]);
        return std::to_string(id_) + "|" + name_ + "|" + phone_ + "|" + email_ + "|" + ids;
    }

    static Customer deserialize(const std::string& line) {
        auto f = util::split(line, '|');
        if (f.size() < 4) throw ValidationException("Malformed customer record: " + line);
        Customer c(util::parseInt(f[0]), f[1], f[2], f[3]);
        if (f.size() > 4 && !f[4].empty())
            for (const auto& s : util::split(f[4], ',')) c.addPurchase(util::parseInt(s));
        return c;
    }

private:
    int id_;
    std::string name_, phone_, email_;
    std::vector<int> orderIds_;
};
