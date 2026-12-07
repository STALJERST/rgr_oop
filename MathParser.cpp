#include "MathParser.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
constexpr double PI_VAL = 3.14159265358979323846;
constexpr double E_VAL = 2.71828182845904523536;

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}
} // namespace

void MathParser::skipSpaces() {
    while (pos_ < expr_.size() && std::isspace(static_cast<unsigned char>(expr_[pos_]))) {
        ++pos_;
    }
}

char MathParser::peek() const {
    if (pos_ >= expr_.size()) return '\0';
    return expr_[pos_];
}

char MathParser::get() {
    if (pos_ >= expr_.size()) return '\0';
    return expr_[pos_++];
}

bool MathParser::compile(const std::string& expression, std::string& outError) {
    expr_ = expression;
    for (char& ch : expr_) {
        if (ch == ',') ch = '.';
    }
    pos_ = 0;
    root_.reset();
    outError.clear();

    try {
        skipSpaces();
        if (peek() == '\0') {
            outError = "Порожній вираз";
            return false;
        }
        auto node = parseExpression();
        skipSpaces();
        if (peek() != '\0') {
            outError = std::string("Неочікуваний символ: '") + peek() + "'";
            return false;
        }
        root_ = std::move(node);
        return true;
    } catch (const std::exception& ex) {
        outError = ex.what();
        root_.reset();
        return false;
    }
}

double MathParser::evaluate(double x, double y) const {
    if (!root_) return std::numeric_limits<double>::quiet_NaN();
    return evalNode(root_.get(), x, y);
}

std::unique_ptr<MathParser::Node> MathParser::parseExpression() {
    auto left = parseTerm();
    while (true) {
        skipSpaces();
        char c = peek();
        if (c == '+' || c == '-') {
            get();
            auto right = parseTerm();
            auto node = std::make_unique<Node>();
            node->type = NodeType::BinaryOp;
            node->op = c;
            node->left = std::move(left);
            node->right = std::move(right);
            left = std::move(node);
        } else {
            break;
        }
    }
    return left;
}

std::unique_ptr<MathParser::Node> MathParser::parseTerm() {
    auto left = parsePower();
    while (true) {
        skipSpaces();
        char c = peek();
        if (c == '*' || c == '/') {
            get();
            auto right = parsePower();
            auto node = std::make_unique<Node>();
            node->type = NodeType::BinaryOp;
            node->op = c;
            node->left = std::move(left);
            node->right = std::move(right);
            left = std::move(node);
        } else {
            break;
        }
    }
    return left;
}

std::unique_ptr<MathParser::Node> MathParser::parsePower() {
    auto left = parseUnary();
    skipSpaces();
    if (peek() == '^') {
        get();
        auto right = parsePower(); // right-associative
        auto node = std::make_unique<Node>();
        node->type = NodeType::BinaryOp;
        node->op = '^';
        node->left = std::move(left);
        node->right = std::move(right);
        return node;
    }
    return left;
}

std::unique_ptr<MathParser::Node> MathParser::parseUnary() {
    skipSpaces();
    char c = peek();
    if (c == '+') {
        get();
        return parseUnary();
    }
    if (c == '-') {
        get();
        auto node = std::make_unique<Node>();
        node->type = NodeType::UnaryMinus;
        node->left = parseUnary();
        return node;
    }
    return parsePrimary();
}

std::unique_ptr<MathParser::Node> MathParser::parsePrimary() {
    skipSpaces();
    char c = peek();
    if (c == '(') {
        get();
        auto inner = parseExpression();
        skipSpaces();
        if (peek() != ')') {
            throw std::runtime_error("Очікується ')'");
        }
        get();
        return inner;
    }

    if (std::isdigit(static_cast<unsigned char>(c)) || c == '.') {
        return parseNumber();
    }

    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        std::string id = toLower(parseIdentifier());
        skipSpaces();
        if (peek() == '(') {
            get();
            auto arg = parseExpression();
            skipSpaces();
            if (peek() != ')') {
                throw std::runtime_error("Очікується ')' після аргументу функції " + id);
            }
            get();

            if (id != "sin" && id != "cos" && id != "tan" && id != "tg" &&
                id != "asin" && id != "acos" && id != "atan" &&
                id != "sqrt" && id != "abs" && id != "exp" &&
                id != "ln" && id != "log" && id != "lg" &&
                id != "sinh" && id != "cosh" && id != "tanh" &&
                id != "floor" && id != "ceil") {
                throw std::runtime_error("Невідома функція: " + id);
            }

            auto node = std::make_unique<Node>();
            node->type = NodeType::Function;
            node->funcName = id;
            node->left = std::move(arg);
            return node;
        }

        if (id == "x") {
            auto node = std::make_unique<Node>();
            node->type = NodeType::VariableX;
            return node;
        }
        if (id == "y") {
            auto node = std::make_unique<Node>();
            node->type = NodeType::VariableY;
            return node;
        }
        if (id == "pi") {
            auto node = std::make_unique<Node>();
            node->type = NodeType::Number;
            node->value = PI_VAL;
            return node;
        }
        if (id == "e") {
            auto node = std::make_unique<Node>();
            node->type = NodeType::Number;
            node->value = E_VAL;
            return node;
        }

        throw std::runtime_error("Невідома змінна: " + id);
    }

    throw std::runtime_error("Синтаксична помилка у виразі");
}

std::unique_ptr<MathParser::Node> MathParser::parseNumber() {
    size_t start = pos_;
    bool hasDot = false;
    while (pos_ < expr_.size()) {
        char c = expr_[pos_];
        if (std::isdigit(static_cast<unsigned char>(c))) {
            ++pos_;
        } else if (c == '.' && !hasDot) {
            hasDot = true;
            ++pos_;
        } else {
            break;
        }
    }
    double val = std::stod(expr_.substr(start, pos_ - start));
    auto node = std::make_unique<Node>();
    node->type = NodeType::Number;
    node->value = val;
    return node;
}

std::string MathParser::parseIdentifier() {
    size_t start = pos_;
    while (pos_ < expr_.size()) {
        char c = expr_[pos_];
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
            ++pos_;
        } else {
            break;
        }
    }
    return expr_.substr(start, pos_ - start);
}

double MathParser::evalNode(const Node* node, double x, double y) {
    switch (node->type) {
    case NodeType::Number:
        return node->value;
    case NodeType::VariableX:
        return x;
    case NodeType::VariableY:
        return y;
    case NodeType::UnaryMinus:
        return -evalNode(node->left.get(), x, y);
    case NodeType::BinaryOp: {
        double a = evalNode(node->left.get(), x, y);
        double b = evalNode(node->right.get(), x, y);
        switch (node->op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/': return (b == 0.0) ? std::numeric_limits<double>::quiet_NaN() : (a / b);
        case '^': return std::pow(a, b);
        default: return std::numeric_limits<double>::quiet_NaN();
        }
    }
    case NodeType::Function: {
        double v = evalNode(node->left.get(), x, y);
        const std::string& f = node->funcName;
        if (f == "sin") return std::sin(v);
        if (f == "cos") return std::cos(v);
        if (f == "tan" || f == "tg") return std::tan(v);
        if (f == "asin") return std::asin(v);
        if (f == "acos") return std::acos(v);
        if (f == "atan") return std::atan(v);
        if (f == "sqrt") return std::sqrt(v);
        if (f == "abs") return std::abs(v);
        if (f == "exp") return std::exp(v);
        if (f == "ln") return std::log(v);
        if (f == "log" || f == "lg") return std::log10(v);
        if (f == "sinh") return std::sinh(v);
        if (f == "cosh") return std::cosh(v);
        if (f == "tanh") return std::tanh(v);
        if (f == "floor") return std::floor(v);
        if (f == "ceil") return std::ceil(v);
        return std::numeric_limits<double>::quiet_NaN();
    }
    }
    return std::numeric_limits<double>::quiet_NaN();
}
