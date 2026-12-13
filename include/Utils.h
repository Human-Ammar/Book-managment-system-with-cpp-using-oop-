#pragma once
// Small helper functions shared by all classes.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include "Exceptions.h"

namespace util {

inline std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

inline std::vector<std::string> split(const std::string& s, char delim) {
    std::vector<std::string> out;
    std::string cur;
    std::stringstream ss(s);
    while (std::getline(ss, cur, delim)) out.push_back(cur);
    if (!s.empty() && s.back() == delim) out.push_back("");
    return out;
}

inline std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

inline bool containsCI(const std::string& hay, const std::string& needle) {
    return lower(hay).find(lower(needle)) != std::string::npos;
}

// Removes characters that would break the pipe-delimited storage format.
inline std::string clean(const std::string& s) {
    std::string r = s;
    for (char& c : r)
        if (c == '|' || c == '\n' || c == '\r' || c == '\t') c = ' ';
    return trim(r);
}

inline std::string money(double v) {
    std::ostringstream o;
    o << "$" << std::fixed << std::setprecision(2) << v;
    return o.str();
}

inline std::string now() {
    std::time_t t = std::time(nullptr);
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", std::localtime(&t));
    return buf;
}

inline std::string today() { return now().substr(0, 10); }

inline int parseInt(const std::string& s) {
    try {
        size_t pos = 0;
        int v = std::stoi(trim(s), &pos);
        if (pos != trim(s).size()) throw ValidationException("Not a whole number: '" + s + "'");
        return v;
    } catch (const std::logic_error&) {
        throw ValidationException("Not a whole number: '" + s + "'");
    }
}

inline double parseDouble(const std::string& s) {
    try {
        size_t pos = 0;
        double v = std::stod(trim(s), &pos);
        if (pos != trim(s).size() || !std::isfinite(v)) throw ValidationException("Not a number: '" + s + "'");
        return v;
    } catch (const std::logic_error&) {
        throw ValidationException("Not a number: '" + s + "'");
    }
}

// Strips hyphens/spaces and upper-cases (no validation).
inline std::string stripISBN(const std::string& s) {
    std::string r;
    for (char c : s)
        if (c != '-' && c != ' ') r += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return r;
}

// Validates ISBN-10 / ISBN-13 (with check digit) and returns the normalised form.
inline std::string normalizeISBN(const std::string& raw) {
    std::string s = stripISBN(raw);
    if (s.size() == 13) {
        int sum = 0;
        for (int i = 0; i < 13; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(s[i]))) throw InvalidISBNException(raw);
            sum += (s[i] - '0') * (i % 2 == 0 ? 1 : 3);
        }
        if (sum % 10 != 0) throw InvalidISBNException(raw);
        return s;
    }
    if (s.size() == 10) {
        int sum = 0;
        for (int i = 0; i < 10; ++i) {
            int d;
            if (i == 9 && s[i] == 'X') d = 10;
            else if (std::isdigit(static_cast<unsigned char>(s[i]))) d = s[i] - '0';
            else throw InvalidISBNException(raw);
            sum += d * (10 - i);
        }
        if (sum % 11 != 0) throw InvalidISBNException(raw);
        return s;
    }
    throw InvalidISBNException(raw);
}

// Deterministic 64-bit FNV-1a hash (educational password hashing; see report).
inline std::string fnv1aHex(const std::string& s) {
    std::uint64_t h = 1469598103934665603ULL;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    std::ostringstream o;
    o << std::hex << std::setw(16) << std::setfill('0') << h;
    return o.str();
}

inline std::string trunc(const std::string& s, size_t w) {
    if (s.size() <= w) return s;
    return s.substr(0, w - 1) + "~";
}

}  // namespace util
