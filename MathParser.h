#pragma once

#include <memory>
#include <string>

class MathParser {
public:
    enum class NodeType {
        Number,
        VariableX,
        VariableY,
        UnaryMinus,
        BinaryOp,
        Function
    };

    struct Node {
        NodeType type = NodeType::Number;
        double value = 0.0;
        char op = 0;
        std::string funcName;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    bool compile(const std::string& expression, std::string& outError);
    double evaluate(double x, double y) const;
    bool isValid() const { return root_ != nullptr; }

private:
    std::unique_ptr<Node> root_;
    std::string expr_;
    size_t pos_ = 0;

    void skipSpaces();
    char peek() const;
    char get();

    std::unique_ptr<Node> parseExpression();
    std::unique_ptr<Node> parseTerm();
    std::unique_ptr<Node> parsePower();
    std::unique_ptr<Node> parseUnary();
    std::unique_ptr<Node> parsePrimary();
    std::unique_ptr<Node> parseNumber();
    std::string parseIdentifier();

    static double evalNode(const Node* node, double x, double y);
};
