/*
 * ============================================================
 *       Dijkstra's Shunting-Yard Infix Expression Evaluator
 * ============================================================
 *
 * Description:
 *   Edsger Dijkstra's Shunting-Yard Algorithm (1961) parses
 *   mathematical expressions written in human infix notation into
 *   Reverse Polish Notation (RPN) or evaluates them directly in
 *   O(N) time without recursive-descent stack depth limits:
 *
 *     - Handles operator precedence:
 *         1: `+`, `-` (binary addition/subtraction, left-associative)
 *         2: `*`, `/` (multiplication/division, left-associative)
 *         3: `^`      (exponentiation, RIGHT-associative: 2^3^2 = 2^9 = 512)
 *         4: `u-`     (unary negation, right-associative: -3^2 = -9 or (-3)^2 = 9)
 *     - Handles nested parentheses `(` `)` and multi-argument
 *       functions `sin(x)`, `cos(x)`, `sqrt(x)`, `max(a, b)`, `min(a, b)`.
 *
 * Complexity:
 *   Time:  O(N) where N is the expression string length
 *   Space: O(N) for operator and value stacks
 * ============================================================
 */

#include <iostream>
#include <string>
#include <vector>
#include <cmath>
#include <cctype>
#include <stdexcept>
#include <iomanip>
#include <algorithm>

namespace shunting_yard {

    enum class TokKind { NUMBER, OP, LPAREN, RPAREN, COMMA, FUNC };

    struct Token {
        TokKind kind;
        double number = 0.0;
        std::string text;
    };

    int precedence(const std::string& op) {
        if (op == "+" || op == "-") return 1;
        if (op == "*" || op == "/") return 2;
        if (op == "u-") return 3;
        if (op == "^")  return 4;
        return 0;
    }

    bool is_right_associative(const std::string& op) {
        return op == "^" || op == "u-";
    }

    std::vector<Token> tokenize(const std::string& expr) {
        std::vector<Token> out;
        size_t i = 0, n = expr.size();
        while (i < n) {
            if (std::isspace(static_cast<unsigned char>(expr[i]))) { ++i; continue; }
            if (std::isdigit(static_cast<unsigned char>(expr[i])) || expr[i] == '.') {
                size_t start = i;
                while (i < n && (std::isdigit(static_cast<unsigned char>(expr[i])) || expr[i] == '.')) ++i;
                out.push_back({TokKind::NUMBER, std::stod(expr.substr(start, i - start)), ""});
            } else if (std::isalpha(static_cast<unsigned char>(expr[i]))) {
                size_t start = i;
                while (i < n && std::isalpha(static_cast<unsigned char>(expr[i]))) ++i;
                std::string id = expr.substr(start, i - start);
                if (id == "pi") out.push_back({TokKind::NUMBER, std::acos(-1.0), ""});
                else            out.push_back({TokKind::FUNC, 0.0, id});
            } else if (expr[i] == '(') {
                out.push_back({TokKind::LPAREN, 0.0, "("}); ++i;
            } else if (expr[i] == ')') {
                out.push_back({TokKind::RPAREN, 0.0, ")"}); ++i;
            } else if (expr[i] == ',') {
                out.push_back({TokKind::COMMA, 0.0, ","}); ++i;
            } else {
                std::string op(1, expr[i++]);
                bool unary = out.empty() || out.back().kind == TokKind::LPAREN ||
                             out.back().kind == TokKind::OP || out.back().kind == TokKind::COMMA;
                if (unary && op == "-") op = "u-";
                if (unary && op == "+") continue;
                out.push_back({TokKind::OP, 0.0, op});
            }
        }
        return out;
    }

    std::vector<Token> to_rpn(const std::vector<Token>& tokens) {
        std::vector<Token> output, op_stack;
        for (const auto& t : tokens) {
            if (t.kind == TokKind::NUMBER) {
                output.push_back(t);
            } else if (t.kind == TokKind::FUNC || t.kind == TokKind::LPAREN) {
                op_stack.push_back(t);
            } else if (t.kind == TokKind::COMMA) {
                while (!op_stack.empty() && op_stack.back().kind != TokKind::LPAREN) {
                    output.push_back(op_stack.back());
                    op_stack.pop_back();
                }
            } else if (t.kind == TokKind::OP) {
                int p1 = precedence(t.text);
                bool right = is_right_associative(t.text);
                while (!op_stack.empty() && op_stack.back().kind == TokKind::OP) {
                    int p2 = precedence(op_stack.back().text);
                    if ((!right && p1 <= p2) || (right && p1 < p2)) {
                        output.push_back(op_stack.back());
                        op_stack.pop_back();
                    } else break;
                }
                op_stack.push_back(t);
            } else if (t.kind == TokKind::RPAREN) {
                while (!op_stack.empty() && op_stack.back().kind != TokKind::LPAREN) {
                    output.push_back(op_stack.back());
                    op_stack.pop_back();
                }
                if (!op_stack.empty()) op_stack.pop_back(); // pop '('
                if (!op_stack.empty() && op_stack.back().kind == TokKind::FUNC) {
                    output.push_back(op_stack.back());
                    op_stack.pop_back();
                }
            }
        }
        while (!op_stack.empty()) {
            output.push_back(op_stack.back());
            op_stack.pop_back();
        }
        return output;
    }

    double eval_rpn(const std::vector<Token>& rpn) {
        std::vector<double> st;
        auto pop = [&]() { double v = st.back(); st.pop_back(); return v; };
        for (const auto& t : rpn) {
            if (t.kind == TokKind::NUMBER) {
                st.push_back(t.number);
            } else if (t.kind == TokKind::OP) {
                if (t.text == "u-") { st.push_back(-pop()); }
                else {
                    double b = pop(), a = pop();
                    if (t.text == "+") st.push_back(a + b);
                    else if (t.text == "-") st.push_back(a - b);
                    else if (t.text == "*") st.push_back(a * b);
                    else if (t.text == "/") st.push_back(a / b);
                    else if (t.text == "^") st.push_back(std::pow(a, b));
                }
            } else if (t.kind == TokKind::FUNC) {
                if (t.text == "sin")       st.push_back(std::sin(pop()));
                else if (t.text == "cos")  st.push_back(std::cos(pop()));
                else if (t.text == "sqrt") st.push_back(std::sqrt(pop()));
                else if (t.text == "max")  { double b = pop(), a = pop(); st.push_back(std::max(a, b)); }
                else if (t.text == "min")  { double b = pop(), a = pop(); st.push_back(std::min(a, b)); }
            }
        }
        return st.back();
    }

    double evaluate(const std::string& expr) {
        return eval_rpn(to_rpn(tokenize(expr)));
    }

} // namespace shunting_yard

int main() {
    using namespace shunting_yard;
    std::cout << "============================================================\n";
    std::cout << "       Dijkstra's Shunting-Yard Infix Expression Evaluator\n";
    std::cout << "============================================================\n\n";

    struct Case { const char* expr; double expected; };
    Case tests[] = {
        {"3 + 4 * 2 / (1 - 5) ^ 2 ^ 3",             3.0 + 4.0 * 2.0 / 65536.0},
        {"2 ^ 3 ^ 2",                               512.0},     // right-associativity of ^
        {"(2 ^ 3) ^ 2",                             64.0},
        {"-3 ^ 2 + (-3) ^ 2",                       0.0},       // -(3^2) + 9 = 0
        {"sqrt(3^2 + 4^2) + max(10, 2 * 7)",        19.0},
        {"sin(pi / 6) * 2 + cos(pi / 3) * 2",       2.0},
        {"100 - 20 - 5 - 3",                        72.0},      // left-associativity of -
        {"--5 * -(-2 + 3)",                         -5.0}
    };

    bool ok = true;
    for (const auto& tc : tests) {
        double got = evaluate(tc.expr);
        double err = std::fabs(got - tc.expected);
        if (err > 1e-11) ok = false;
        std::cout << std::left << std::setw(36) << tc.expr << " = "
                  << std::fixed << std::setprecision(8) << got << "\n";
    }

    std::cout << "\nPrecedence, right/left associativity, unary & function checks: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
