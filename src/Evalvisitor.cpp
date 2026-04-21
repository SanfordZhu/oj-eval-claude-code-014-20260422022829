#include "Evalvisitor.h"
#include "Python3Parser.h"
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <cctype>

using namespace antlr4;

// BigInt implementation
BigInt::BigInt() : value("0"), negative(false) {}

BigInt::BigInt(const std::string& str) {
    if (str.empty()) {
        value = "0";
        negative = false;
    } else if (str[0] == '-') {
        value = str.substr(1);
        negative = true;
    } else {
        value = str;
        negative = false;
    }
    // Remove leading zeros
    size_t pos = value.find_first_not_of('0');
    if (pos == std::string::npos) {
        value = "0";
        negative = false;
    } else {
        value = value.substr(pos);
    }
}

BigInt::BigInt(int64_t val) {
    if (val < 0) {
        negative = true;
        value = std::to_string(-val);
    } else {
        negative = false;
        value = std::to_string(val);
    }
}

std::string BigInt::addStrings(const std::string& a, const std::string& b) {
    std::string result;
    int carry = 0;
    int i = a.size() - 1;
    int j = b.size() - 1;

    while (i >= 0 || j >= 0 || carry) {
        int sum = carry;
        if (i >= 0) sum += a[i--] - '0';
        if (j >= 0) sum += b[j--] - '0';
        result.push_back((sum % 10) + '0');
        carry = sum / 10;
    }

    std::reverse(result.begin(), result.end());
    return result;
}

std::string BigInt::subtractStrings(const std::string& a, const std::string& b) {
    // Assume a >= b
    std::string result;
    int borrow = 0;
    int i = a.size() - 1;
    int j = b.size() - 1;

    while (i >= 0) {
        int diff = (a[i--] - '0') - borrow;
        if (j >= 0) diff -= (b[j--] - '0');

        if (diff < 0) {
            diff += 10;
            borrow = 1;
        } else {
            borrow = 0;
        }
        result.push_back(diff + '0');
    }

    // Remove trailing zeros
    while (result.size() > 1 && result.back() == '0') {
        result.pop_back();
    }

    std::reverse(result.begin(), result.end());
    return result;
}

bool BigInt::lessThan(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return a.size() < b.size();
    return a < b;
}

bool BigInt::equals(const std::string& a, const std::string& b) {
    return a == b;
}

std::string BigInt::multiplyStrings(const std::string& a, const std::string& b) {
    if (a == "0" || b == "0") return "0";

    int n = a.size(), m = b.size();
    std::vector<int> res(n + m, 0);

    for (int i = n - 1; i >= 0; i--) {
        for (int j = m - 1; j >= 0; j--) {
            int mul = (a[i] - '0') * (b[j] - '0');
            int sum = mul + res[i + j + 1];
            res[i + j + 1] = sum % 10;
            res[i + j] += sum / 10;
        }
    }

    std::string result;
    for (int num : res) {
        if (!(result.empty() && num == 0)) {
            result.push_back(num + '0');
        }
    }

    return result.empty() ? "0" : result;
}

std::pair<std::string, std::string> BigInt::divideStrings(const std::string& a, const std::string& b) {
    if (b == "0") throw std::runtime_error("division by zero");
    if (lessThan(a, b)) return {"0", a};

    std::string quotient;
    std::string remainder = "0";

    for (char digit : a) {
        remainder.push_back(digit);
        // Remove leading zeros
        size_t pos = remainder.find_first_not_of('0');
        if (pos == std::string::npos) {
            remainder = "0";
        } else {
            remainder = remainder.substr(pos);
        }

        int count = 0;
        while (!lessThan(remainder, b)) {
            remainder = subtractStrings(remainder, b);
            count++;
        }

        quotient.push_back(count + '0');
    }

    // Remove leading zeros from quotient
    size_t pos = quotient.find_first_not_of('0');
    if (pos == std::string::npos) {
        quotient = "0";
    } else {
        quotient = quotient.substr(pos);
    }

    return {quotient, remainder};
}

BigInt BigInt::operator+(const BigInt& other) const {
    if (negative == other.negative) {
        // Same sign, add
        BigInt result;
        result.value = addStrings(value, other.value);
        result.negative = negative;
        return result;
    } else {
        // Different signs, subtract
        if (lessThan(value, other.value)) {
            BigInt result;
            result.value = subtractStrings(other.value, value);
            result.negative = other.negative;
            return result;
        } else {
            BigInt result;
            result.value = subtractStrings(value, other.value);
            result.negative = negative;
            return result;
        }
    }
}

BigInt BigInt::operator-(const BigInt& other) const {
    return *this + (-other);
}

BigInt BigInt::operator*(const BigInt& other) const {
    BigInt result;
    result.value = multiplyStrings(value, other.value);
    result.negative = negative != other.negative;
    if (result.value == "0") result.negative = false;
    return result;
}

BigInt BigInt::operator/(const BigInt& other) const {
    auto [quotient, remainder] = divideStrings(value, other.value);
    BigInt result;
    result.value = quotient;
    result.negative = negative != other.negative;
    if (result.value == "0") result.negative = false;
    return result;
}

BigInt BigInt::operator%(const BigInt& other) const {
    auto [quotient, remainder] = divideStrings(value, other.value);
    BigInt result;
    result.value = remainder;
    result.negative = negative;
    if (result.value == "0") result.negative = false;
    return result;
}

bool BigInt::operator<(const BigInt& other) const {
    if (negative != other.negative) return negative;
    if (negative) {
        return lessThan(other.value, value);
    } else {
        return lessThan(value, other.value);
    }
}

bool BigInt::operator<=(const BigInt& other) const {
    return *this < other || *this == other;
}

bool BigInt::operator>(const BigInt& other) const {
    return !(*this <= other);
}

bool BigInt::operator>=(const BigInt& other) const {
    return !(*this < other);
}

bool BigInt::operator==(const BigInt& other) const {
    return negative == other.negative && equals(value, other.value);
}

bool BigInt::operator!=(const BigInt& other) const {
    return !(*this == other);
}

BigInt BigInt::operator-() const {
    BigInt result = *this;
    if (value != "0") {
        result.negative = !negative;
    }
    return result;
}

std::string BigInt::toString() const {
    return negative ? "-" + value : value;
}

int64_t BigInt::toInt64() const {
    try {
        return std::stoll(toString());
    } catch (...) {
        return 0;
    }
}

double BigInt::toDouble() const {
    try {
        return std::stod(toString());
    } catch (...) {
        return 0.0;
    }
}

bool BigInt::isZero() const {
    return value == "0";
}

// Value methods implementation
std::string Value::toString() const {
    switch (type) {
        case NONE: return "None";
        case BOOL: return std::any_cast<bool>(data) ? "True" : "False";
        case INT: return std::any_cast<BigInt>(data).toString();
        case FLOAT: {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(6) << std::any_cast<double>(data);
            return oss.str();
        }
        case STR: return std::any_cast<std::string>(data);
        case TUPLE: {
            const auto& tuple = std::any_cast<std::vector<Value>>(data);
            std::string result = "(";
            for (size_t i = 0; i < tuple.size(); ++i) {
                result += tuple[i].toString();
                if (i != tuple.size() - 1) result += ", ";
            }
            if (tuple.size() == 1) result += ",";
            result += ")";
            return result;
        }
        default: return "";
    }
}

bool Value::toBool() const {
    switch (type) {
        case NONE: return false;
        case BOOL: return std::any_cast<bool>(data);
        case INT: return !std::any_cast<BigInt>(data).isZero();
        case FLOAT: return std::any_cast<double>(data) != 0.0;
        case STR: return !std::any_cast<std::string>(data).empty();
        case TUPLE: return !std::any_cast<std::vector<Value>>(data).empty();
        default: return false;
    }
}

BigInt Value::toInt() const {
    switch (type) {
        case BOOL: return BigInt(std::any_cast<bool>(data) ? 1 : 0);
        case INT: return std::any_cast<BigInt>(data);
        case FLOAT: return BigInt(static_cast<int64_t>(std::any_cast<double>(data)));
        case STR: {
            try {
                return BigInt(std::any_cast<std::string>(data));
            } catch (...) {
                return BigInt(0);
            }
        }
        default: return BigInt(0);
    }
}

double Value::toFloat() const {
    switch (type) {
        case BOOL: return std::any_cast<bool>(data) ? 1.0 : 0.0;
        case INT: return std::any_cast<BigInt>(data).toDouble();
        case FLOAT: return std::any_cast<double>(data);
        case STR: {
            try {
                return std::stod(std::any_cast<std::string>(data));
            } catch (...) {
                return 0.0;
            }
        }
        default: return 0.0;
    }
}

// Scope methods
Value* Scope::get(const std::string& name) {
    auto it = variables.find(name);
    if (it != variables.end()) return &it->second;
    if (parent) return parent->get(name);
    return nullptr;
}

void Scope::set(const std::string& name, const Value& value) {
    variables[name] = value;
}

bool Scope::exists(const std::string& name) const {
    if (variables.find(name) != variables.end()) return true;
    if (parent) return parent->exists(name);
    return false;
}

// EvalVisitor implementation
EvalVisitor::EvalVisitor() {
    currentScope = new Scope();
}

EvalVisitor::~EvalVisitor() {
    // Clean up scopes
    while (currentScope) {
        Scope* parent = currentScope->parent;
        delete currentScope;
        currentScope = parent;
    }
}

// Helper methods implementation
Value EvalVisitor::evaluateArithmetic(const Value& lhs, const Value& rhs, const std::string& op) {
    // Handle string operations first
    if (lhs.type == Value::STR && rhs.type == Value::STR && op == "+") {
        return Value(std::any_cast<std::string>(lhs.data) + std::any_cast<std::string>(rhs.data));
    }
    if (lhs.type == Value::STR && rhs.type == Value::INT && op == "*") {
        std::string s = std::any_cast<std::string>(lhs.data);
        BigInt count = std::any_cast<BigInt>(rhs.data);
        if (count < BigInt(0)) count = BigInt(0);
        std::string result;
        // Simple implementation for small counts
        int64_t countInt = count.toInt64();
        if (countInt > 1000) countInt = 1000; // Limit to avoid excessive memory
        for (int64_t i = 0; i < countInt; ++i) {
            result += s;
        }
        return Value(result);
    }
    if (lhs.type == Value::INT && rhs.type == Value::STR && op == "*") {
        BigInt count = std::any_cast<BigInt>(lhs.data);
        std::string s = std::any_cast<std::string>(rhs.data);
        if (count < BigInt(0)) count = BigInt(0);
        std::string result;
        // Simple implementation for small counts
        int64_t countInt = count.toInt64();
        if (countInt > 1000) countInt = 1000; // Limit to avoid excessive memory
        for (int64_t i = 0; i < countInt; ++i) {
            result += s;
        }
        return Value(result);
    }

    // Handle numeric operations
    // Convert to appropriate type
    if (lhs.type == Value::FLOAT || rhs.type == Value::FLOAT) {
        double l = lhs.toFloat();
        double r = rhs.toFloat();
        if (op == "+") return Value(l + r);
        if (op == "-") return Value(l - r);
        if (op == "*") return Value(l * r);
        if (op == "/") return Value(l / r);
        if (op == "//") return Value(floor(l / r));
        if (op == "%") {
            double result = l - floor(l / r) * r;
            return Value(result);
        }
    } else {
        // Both are integers (or can be converted to integers)
        BigInt l = lhs.toInt();
        BigInt r = rhs.toInt();
        if (op == "+") return Value(l + r);
        if (op == "-") return Value(l - r);
        if (op == "*") return Value(l * r);
        if (op == "/") return Value(l.toDouble() / r.toDouble());
        if (op == "//") {
            if (r.isZero()) throw std::runtime_error("division by zero");
            BigInt result = l / r;
            // Python uses floor division
            if ((l < BigInt(0)) != (r < BigInt(0)) && (l % r) != BigInt(0)) {
                result = result - BigInt(1);
            }
            return Value(result);
        }
        if (op == "%") {
            if (r.isZero()) throw std::runtime_error("division by zero");
            BigInt quotient = l / r;
            if ((l < BigInt(0)) != (r < BigInt(0)) && (l % r) != BigInt(0)) {
                quotient = quotient - BigInt(1);
            }
            BigInt result = l - quotient * r;
            return Value(result);
        }
    }

    throw std::runtime_error("Unsupported arithmetic operation");
}

Value EvalVisitor::evaluateComparison(const Value& lhs, const Value& rhs, const std::string& op) {
    // Handle string comparisons
    if (lhs.type == Value::STR && rhs.type == Value::STR) {
        std::string l = std::any_cast<std::string>(lhs.data);
        std::string r = std::any_cast<std::string>(rhs.data);
        if (op == "<") return Value(l < r);
        if (op == ">") return Value(l > r);
        if (op == "<=") return Value(l <= r);
        if (op == ">=") return Value(l >= r);
        if (op == "==") return Value(l == r);
        if (op == "!=") return Value(l != r);
    }

    // Handle numeric comparisons
    if (lhs.type == Value::FLOAT || rhs.type == Value::FLOAT) {
        double l = lhs.toFloat();
        double r = rhs.toFloat();
        if (op == "<") return Value(l < r);
        if (op == ">") return Value(l > r);
        if (op == "<=") return Value(l <= r);
        if (op == ">=") return Value(l >= r);
        if (op == "==") return Value(l == r);
        if (op == "!=") return Value(l != r);
    } else {
        BigInt l = lhs.toInt();
        BigInt r = rhs.toInt();
        if (op == "<") return Value(l < r);
        if (op == ">") return Value(l > r);
        if (op == "<=") return Value(l <= r);
        if (op == ">=") return Value(l >= r);
        if (op == "==") return Value(l == r);
        if (op == "!=") return Value(l != r);
    }

    // For == and != with different types that can't be compared
    if (op == "==") return Value(false);
    if (op == "!=") return Value(true);

    throw std::runtime_error("Unsupported comparison operation");
}

Value EvalVisitor::evaluateLogical(const Value& lhs, const Value& rhs, const std::string& op) {
    bool l = lhs.toBool();
    if (op == "and") return Value(l && rhs.toBool());
    if (op == "or") return Value(l || rhs.toBool());
    throw std::runtime_error("Unsupported logical operation");
}

Value EvalVisitor::evaluateUnary(const Value& val, const std::string& op) {
    if (op == "+") {
        if (val.type == Value::INT) return val;
        if (val.type == Value::FLOAT) return val;
        throw std::runtime_error("Unsupported unary + operation");
    }
    if (op == "-") {
        if (val.type == Value::INT) {
            BigInt i = std::any_cast<BigInt>(val.data);
            return Value(-i);
        }
        if (val.type == Value::FLOAT) {
            double f = std::any_cast<double>(val.data);
            return Value(-f);
        }
        throw std::runtime_error("Unsupported unary - operation");
    }
    if (op == "not") {
        return Value(!val.toBool());
    }
    throw std::runtime_error("Unsupported unary operation");
}

// Built-in functions
Value EvalVisitor::builtinPrint(const std::vector<Value>& args) {
    for (size_t i = 0; i < args.size(); ++i) {
        std::cout << args[i].toString();
        if (i != args.size() - 1) std::cout << " ";
    }
    std::cout << std::endl;
    return Value(); // None
}

Value EvalVisitor::builtinInt(const std::vector<Value>& args) {
    if (args.size() != 1) throw std::runtime_error("int() takes exactly one argument");
    return Value(args[0].toInt());
}

Value EvalVisitor::builtinFloat(const std::vector<Value>& args) {
    if (args.size() != 1) throw std::runtime_error("float() takes exactly one argument");
    return Value(args[0].toFloat());
}

Value EvalVisitor::builtinStr(const std::vector<Value>& args) {
    if (args.size() != 1) throw std::runtime_error("str() takes exactly one argument");
    return Value(args[0].toString());
}

Value EvalVisitor::builtinBool(const std::vector<Value>& args) {
    if (args.size() != 1) throw std::runtime_error("bool() takes exactly one argument");
    return Value(args[0].toBool());
}

// Visitor methods - start with the most basic ones
std::any EvalVisitor::visitFile_input(Python3Parser::File_inputContext *ctx) {
    // Visit all statements
    for (auto stmt : ctx->stmt()) {
        visit(stmt);
    }
    return std::any();
}

std::any EvalVisitor::visitStmt(Python3Parser::StmtContext *ctx) {
    if (ctx->simple_stmt()) return visit(ctx->simple_stmt());
    if (ctx->compound_stmt()) return visit(ctx->compound_stmt());
    return std::any();
}

std::any EvalVisitor::visitSimple_stmt(Python3Parser::Simple_stmtContext *ctx) {
    return visit(ctx->small_stmt());
}

std::any EvalVisitor::visitSmall_stmt(Python3Parser::Small_stmtContext *ctx) {
    if (ctx->expr_stmt()) return visit(ctx->expr_stmt());
    if (ctx->flow_stmt()) return visit(ctx->flow_stmt());
    return std::any();
}

std::any EvalVisitor::visitAtom(Python3Parser::AtomContext *ctx) {
    // Handle NAME (variable or function name)
    if (ctx->NAME()) {
        std::string name = ctx->NAME()->getText();
        // Return the name as a plain string (not Value)
        return std::any(name);
    }

    // Handle NUMBER
    if (ctx->NUMBER()) {
        std::string numStr = ctx->NUMBER()->getText();
        // Check if it's a float
        if (numStr.find('.') != std::string::npos) {
            return std::any(Value(std::stod(numStr)));
        } else {
            return std::any(Value(BigInt(numStr)));
        }
    }

    // Handle STRING
    if (!ctx->STRING().empty()) {
        std::string str;
        for (auto strToken : ctx->STRING()) {
            std::string tokenText = strToken->getText();
            // Remove quotes
            if (tokenText.size() >= 2) {
                str += tokenText.substr(1, tokenText.size() - 2);
            }
        }
        return std::any(Value(str));
    }

    // Handle constants
    if (ctx->NONE()) return std::any(Value());
    if (ctx->TRUE()) return std::any(Value(true));
    if (ctx->FALSE()) return std::any(Value(false));

    // Handle parenthesized expression
    if (ctx->OPEN_PAREN()) {
        return visit(ctx->test());
    }

    // Handle format string
    if (ctx->format_string()) {
        return visit(ctx->format_string());
    }

    return std::any();
}

std::any EvalVisitor::visitFactor(Python3Parser::FactorContext *ctx) {
    if (ctx->atom_expr()) {
        return visit(ctx->atom_expr());
    } else if (ctx->factor()) {
        // Unary operator: '+' or '-'
        // Get the operator from the first child
        auto children = ctx->children;
        if (children.size() >= 2) {
            std::string op = children[0]->getText();
            auto val = std::any_cast<Value>(visit(ctx->factor()));
            return std::any(evaluateUnary(val, op));
        }
    }
    return std::any();
}

std::any EvalVisitor::visitAtom_expr(Python3Parser::Atom_exprContext *ctx) {
    auto atomResult = visit(ctx->atom());
    if (ctx->trailer()) {
        // Function call
        return visit(ctx->trailer());
    }

    // Check what type atom returned
    // It could be a std::string (variable name) or a Value (literal)
    if (atomResult.type() == typeid(std::string)) {
        // Variable name, look it up
        std::string name = std::any_cast<std::string>(atomResult);
        Value* val = currentScope->get(name);
        if (val) return std::any(*val);
        throw std::runtime_error("Name '" + name + "' is not defined");
    } else if (atomResult.type() == typeid(Value)) {
        // Literal value, return as-is
        return atomResult;
    }

    // Should not reach here
    return std::any();
}

std::any EvalVisitor::visitTerm(Python3Parser::TermContext *ctx) {
    // Handle multiplication/division/mod operations
    auto factors = ctx->factor();
    auto ops = ctx->muldivmod_op();

    if (factors.empty()) return std::any();

    Value result = std::any_cast<Value>(visit(factors[0]));

    for (size_t i = 1; i < factors.size(); ++i) {
        Value rhs = std::any_cast<Value>(visit(factors[i]));
        std::string op = ops[i-1]->getText();
        result = evaluateArithmetic(result, rhs, op);
    }

    return std::any(result);
}

std::any EvalVisitor::visitArith_expr(Python3Parser::Arith_exprContext *ctx) {
    // Handle addition/subtraction operations
    auto terms = ctx->term();
    auto ops = ctx->addorsub_op();

    if (terms.empty()) return std::any();

    Value result = std::any_cast<Value>(visit(terms[0]));

    for (size_t i = 1; i < terms.size(); ++i) {
        Value rhs = std::any_cast<Value>(visit(terms[i]));
        std::string op = ops[i-1]->getText();
        result = evaluateArithmetic(result, rhs, op);
    }

    return std::any(result);
}

std::any EvalVisitor::visitComparison(Python3Parser::ComparisonContext *ctx) {
    auto arithExprs = ctx->arith_expr();
    auto compOps = ctx->comp_op();

    if (arithExprs.empty()) return std::any();

    Value result = std::any_cast<Value>(visit(arithExprs[0]));

    // Handle chained comparisons
    if (compOps.empty()) {
        // No comparison operators, just return the arithmetic expression value
        return std::any(result);
    }

    // Handle chained comparisons
    for (size_t i = 1; i < arithExprs.size(); ++i) {
        Value rhs = std::any_cast<Value>(visit(arithExprs[i]));
        std::string op = compOps[i-1]->getText();

        // For chained comparisons, we need to check all comparisons are true
        // a < b < c becomes a < b and b < c
        Value comparison = evaluateComparison(result, rhs, op);
        if (!comparison.toBool()) {
            return std::any(Value(false));
        }
        result = rhs; // For next comparison in chain
    }

    return std::any(Value(true));
}

std::any EvalVisitor::visitNot_test(Python3Parser::Not_testContext *ctx) {
    if (ctx->NOT()) {
        Value val = std::any_cast<Value>(visit(ctx->not_test()));
        return std::any(evaluateUnary(val, "not"));
    }
    return visit(ctx->comparison());
}

std::any EvalVisitor::visitAnd_test(Python3Parser::And_testContext *ctx) {
    auto notTests = ctx->not_test();
    if (notTests.empty()) return std::any();

    Value result = std::any_cast<Value>(visit(notTests[0]));

    for (size_t i = 1; i < notTests.size(); ++i) {
        // Short-circuit evaluation for AND
        if (!result.toBool()) {
            return std::any(Value(false));
        }
        Value rhs = std::any_cast<Value>(visit(notTests[i]));
        result = evaluateLogical(result, rhs, "and");
    }

    return std::any(result);
}

std::any EvalVisitor::visitOr_test(Python3Parser::Or_testContext *ctx) {
    auto andTests = ctx->and_test();
    if (andTests.empty()) return std::any();

    Value result = std::any_cast<Value>(visit(andTests[0]));

    for (size_t i = 1; i < andTests.size(); ++i) {
        // Short-circuit evaluation for OR
        if (result.toBool()) {
            return std::any(Value(true));
        }
        Value rhs = std::any_cast<Value>(visit(andTests[i]));
        result = evaluateLogical(result, rhs, "or");
    }

    return std::any(result);
}

std::any EvalVisitor::visitTest(Python3Parser::TestContext *ctx) {
    return visit(ctx->or_test());
}

std::any EvalVisitor::visitTestlist(Python3Parser::TestlistContext *ctx) {
    auto tests = ctx->test();
    if (tests.empty()) return std::any();

    if (tests.size() == 1) {
        return visit(tests[0]);
    }

    // Multiple values -> tuple
    std::vector<Value> tupleValues;
    for (auto test : tests) {
        tupleValues.push_back(std::any_cast<Value>(visit(test)));
    }
    return std::any(Value(tupleValues));
}

std::any EvalVisitor::visitExpr_stmt(Python3Parser::Expr_stmtContext *ctx) {
    auto testlists = ctx->testlist();
    if (testlists.empty()) return std::any();

    // Handle augmented assignment
    if (ctx->augassign()) {
        auto augassign = ctx->augassign();
        std::string op = augassign->getText();
        // Remove the '=' from op like '+=' -> '+'
        op = op.substr(0, op.size() - 1);

        // Get the target (should be a single variable)
        auto target = testlists[0];
        // For now, assume it's a simple variable name
        // TODO: Handle more complex targets

        // Get the value
        Value rhs = std::any_cast<Value>(visit(testlists[1]));

        // Get current value
        // This is simplified - need to handle NAME context properly
        if (target->test().size() == 1 && target->test(0)->or_test()->and_test().size() == 1 &&
            target->test(0)->or_test()->and_test(0)->not_test().size() == 1 &&
            target->test(0)->or_test()->and_test(0)->not_test(0)->comparison() &&
            target->test(0)->or_test()->and_test(0)->not_test(0)->comparison()->arith_expr().size() == 1) {
            // Try to get as atom
            auto atomCtx = target->test(0)->or_test()->and_test(0)->not_test(0)->comparison()->arith_expr(0)->term(0)->factor(0)->atom_expr()->atom();
            if (atomCtx->NAME()) {
                std::string varName = atomCtx->NAME()->getText();
                Value* currentVal = currentScope->get(varName);
                if (!currentVal) {
                    // Variable not defined, treat as 0
                    currentScope->set(varName, Value(BigInt(0)));
                    currentVal = currentScope->get(varName);
                }
                Value newVal = evaluateArithmetic(*currentVal, rhs, op);
                currentScope->set(varName, newVal);
                return std::any(newVal);
            }
        }

        throw std::runtime_error("Unsupported augmented assignment target");
    }

    // Handle chained assignment: a = b = c = value
    // Process from right to left
    Value value = std::any_cast<Value>(visit(testlists.back()));

    // Assign to all targets
    for (int i = testlists.size() - 2; i >= 0; --i) {
        auto target = testlists[i];
        // This is simplified - need to handle tuple unpacking, etc.
        // For now, assume single variable
        if (target->test().size() == 1 && target->test(0)->or_test()->and_test().size() == 1 &&
            target->test(0)->or_test()->and_test(0)->not_test().size() == 1 &&
            target->test(0)->or_test()->and_test(0)->not_test(0)->comparison() &&
            target->test(0)->or_test()->and_test(0)->not_test(0)->comparison()->arith_expr().size() == 1) {
            auto atomCtx = target->test(0)->or_test()->and_test(0)->not_test(0)->comparison()->arith_expr(0)->term(0)->factor(0)->atom_expr()->atom();
            if (atomCtx->NAME()) {
                std::string varName = atomCtx->NAME()->getText();
                currentScope->set(varName, value);
            } else {
                throw std::runtime_error("Unsupported assignment target");
            }
        } else {
            throw std::runtime_error("Unsupported assignment target");
        }
    }

    return std::any(value);
}

std::any EvalVisitor::visitFlow_stmt(Python3Parser::Flow_stmtContext *ctx) {
    if (ctx->break_stmt()) return visit(ctx->break_stmt());
    if (ctx->continue_stmt()) return visit(ctx->continue_stmt());
    if (ctx->return_stmt()) return visit(ctx->return_stmt());
    return std::any();
}

std::any EvalVisitor::visitBreak_stmt(Python3Parser::Break_stmtContext *ctx) {
    shouldBreak = true;
    return std::any();
}

std::any EvalVisitor::visitContinue_stmt(Python3Parser::Continue_stmtContext *ctx) {
    shouldContinue = true;
    return std::any();
}

std::any EvalVisitor::visitReturn_stmt(Python3Parser::Return_stmtContext *ctx) {
    shouldReturn = true;
    if (ctx->testlist()) {
        returnValue = std::any_cast<Value>(visit(ctx->testlist()));
    } else {
        returnValue = Value(); // None
    }
    return std::any();
}

std::any EvalVisitor::visitCompound_stmt(Python3Parser::Compound_stmtContext *ctx) {
    if (ctx->if_stmt()) return visit(ctx->if_stmt());
    if (ctx->while_stmt()) return visit(ctx->while_stmt());
    if (ctx->funcdef()) return visit(ctx->funcdef());
    return std::any();
}

std::any EvalVisitor::visitIf_stmt(Python3Parser::If_stmtContext *ctx) {
    // Handle if
    auto ifTest = ctx->test(0);
    Value ifCondition = std::any_cast<Value>(visit(ifTest));

    if (ifCondition.toBool()) {
        return visit(ctx->suite(0));
    }

    // Handle elifs
    auto elifTests = ctx->test();
    auto elifSuites = ctx->suite();

    for (size_t i = 1; i < elifTests.size(); ++i) {
        Value elifCondition = std::any_cast<Value>(visit(elifTests[i]));
        if (elifCondition.toBool()) {
            return visit(elifSuites[i]);
        }
    }

    // Handle else
    if (ctx->ELSE()) {
        return visit(ctx->suite().back());
    }

    return std::any();
}

std::any EvalVisitor::visitWhile_stmt(Python3Parser::While_stmtContext *ctx) {
    while (true) {
        Value condition = std::any_cast<Value>(visit(ctx->test()));
        if (!condition.toBool()) break;

        visit(ctx->suite());

        if (shouldBreak) {
            shouldBreak = false;
            break;
        }
        if (shouldContinue) {
            shouldContinue = false;
            continue;
        }
        if (shouldReturn) {
            break;
        }
    }
    return std::any();
}

std::any EvalVisitor::visitSuite(Python3Parser::SuiteContext *ctx) {
    if (ctx->simple_stmt()) {
        return visit(ctx->simple_stmt());
    } else {
        // INDENT block
        for (auto stmt : ctx->stmt()) {
            visit(stmt);
            if (shouldBreak || shouldContinue || shouldReturn) {
                break;
            }
        }
    }
    return std::any();
}
std::any EvalVisitor::visitFuncdef(Python3Parser::FuncdefContext *ctx) {
    std::string funcName = ctx->NAME()->getText();

    Function func;
    func.params = ctx->parameters();
    func.body = ctx->suite();
    func.closure = currentScope; // Capture current scope for closures

    functions[funcName] = func;
    return std::any();
}

std::any EvalVisitor::visitParameters(Python3Parser::ParametersContext *ctx) {
    // Just return the context, actual parameter handling is in function call
    return std::any(ctx);
}

std::any EvalVisitor::visitTypedargslist(Python3Parser::TypedargslistContext *ctx) {
    // Return the context
    return std::any(ctx);
}

std::any EvalVisitor::visitTfpdef(Python3Parser::TfpdefContext *ctx) {
    // Return the parameter name
    return std::any(ctx->NAME()->getText());
}

std::any EvalVisitor::visitTrailer(Python3Parser::TrailerContext *ctx) {
    if (!ctx->OPEN_PAREN()) {
        // Not a function call
        return std::any();
    }

    // Handle function call
    // Get function name from parent context
    // This is a simplification - need to get from atom_expr
    auto parent = dynamic_cast<Python3Parser::Atom_exprContext*>(ctx->parent);
    if (!parent || !parent->atom()) {
        throw std::runtime_error("Invalid function call syntax");
    }

    auto atomCtx = parent->atom();
    if (atomCtx->NAME()) {
        std::string funcName = atomCtx->NAME()->getText();

        // Check if it's a built-in function
        if (funcName == "print") {
            std::vector<Value> args;
            if (ctx->arglist()) {
                auto arglistResult = visit(ctx->arglist());
                args = std::any_cast<std::vector<Value>>(arglistResult);
            }
            return std::any(builtinPrint(args));
        } else if (funcName == "int") {
            std::vector<Value> args;
            if (ctx->arglist()) {
                auto arglistResult = visit(ctx->arglist());
                args = std::any_cast<std::vector<Value>>(arglistResult);
            }
            return std::any(builtinInt(args));
        } else if (funcName == "float") {
            std::vector<Value> args;
            if (ctx->arglist()) {
                auto arglistResult = visit(ctx->arglist());
                args = std::any_cast<std::vector<Value>>(arglistResult);
            }
            return std::any(builtinFloat(args));
        } else if (funcName == "str") {
            std::vector<Value> args;
            if (ctx->arglist()) {
                auto arglistResult = visit(ctx->arglist());
                args = std::any_cast<std::vector<Value>>(arglistResult);
            }
            return std::any(builtinStr(args));
        } else if (funcName == "bool") {
            std::vector<Value> args;
            if (ctx->arglist()) {
                auto arglistResult = visit(ctx->arglist());
                args = std::any_cast<std::vector<Value>>(arglistResult);
            }
            return std::any(builtinBool(args));
        }

        // Check if it's a user-defined function
        auto it = functions.find(funcName);
        if (it == functions.end()) {
            throw std::runtime_error("Function '" + funcName + "' is not defined");
        }

        const Function& func = it->second;

        // Create new scope for function
        Scope* newScope = new Scope();
        newScope->parent = func.closure;

        // Save current scope
        Scope* oldScope = currentScope;
        currentScope = newScope;

        // Handle parameters
        if (ctx->arglist()) {
            // Get arguments
            auto arglistResult = visit(ctx->arglist());
            std::vector<Value> args = std::any_cast<std::vector<Value>>(arglistResult);

            // Get parameter definitions
            if (func.params && func.params->typedargslist()) {
                auto paramCtx = func.params->typedargslist();
                auto params = paramCtx->tfpdef();
                auto defaults = paramCtx->test();

                size_t paramCount = params.size();
                size_t defaultCount = defaults.size() / 2; // Each default has a test

                // Set parameters
                for (size_t i = 0; i < paramCount; ++i) {
                    std::string paramName = params[i]->NAME()->getText();
                    if (i < args.size()) {
                        currentScope->set(paramName, args[i]);
                    } else if (i >= paramCount - defaultCount) {
                        // Use default value
                        size_t defaultIndex = i - (paramCount - defaultCount);
                        Value defaultVal = std::any_cast<Value>(visit(defaults[defaultIndex * 2]));
                        currentScope->set(paramName, defaultVal);
                    } else {
                        throw std::runtime_error("Missing required argument for parameter '" + paramName + "'");
                    }
                }
            }
        }

        // Execute function body
        shouldReturn = false;
        visit(func.body);

        // Restore scope
        currentScope = oldScope;
        delete newScope;

        if (shouldReturn) {
            shouldReturn = false;
            return std::any(returnValue);
        }

        return std::any(Value()); // None
    }

    throw std::runtime_error("Invalid function call");
}

std::any EvalVisitor::visitArglist(Python3Parser::ArglistContext *ctx) {
    std::vector<Value> args;
    for (auto arg : ctx->argument()) {
        auto argResult = visit(arg);
        args.push_back(std::any_cast<Value>(argResult));
    }
    return std::any(args);
}

std::any EvalVisitor::visitArgument(Python3Parser::ArgumentContext *ctx) {
    if (ctx->test().size() == 1) {
        // Positional argument
        return visit(ctx->test(0));
    } else if (ctx->test().size() == 2) {
        // Keyword argument: name=value
        // For now, just return the value
        return visit(ctx->test(1));
    }
    return std::any();
}

std::any EvalVisitor::visitFormat_string(Python3Parser::Format_stringContext *ctx) {
    // Handle f-strings
    std::string result;

    // Get all children
    for (size_t i = 0; i < ctx->children.size(); ++i) {
        auto child = ctx->children[i];
        if (antlr4::tree::TerminalNode* terminal = dynamic_cast<antlr4::tree::TerminalNode*>(child)) {
            if (terminal->getSymbol()->getType() == Python3Parser::FORMAT_STRING_LITERAL) {
                std::string text = terminal->getText();
                // Remove escaping for {{ and }}
                size_t pos = 0;
                while ((pos = text.find("{{", pos)) != std::string::npos) {
                    text.replace(pos, 2, "{");
                    pos += 1;
                }
                pos = 0;
                while ((pos = text.find("}}", pos)) != std::string::npos) {
                    text.replace(pos, 2, "}");
                    pos += 1;
                }
                result += text;
            }
        } else if (Python3Parser::TestlistContext* testlist = dynamic_cast<Python3Parser::TestlistContext*>(child)) {
            // Evaluate expression inside {}
            Value exprValue = std::any_cast<Value>(visit(testlist));
            result += exprValue.toString();
        }
    }

    return std::any(Value(result));
}

// Empty implementations for remaining methods
std::any EvalVisitor::visitAugassign(Python3Parser::AugassignContext *ctx) {
    return std::any();
}

std::any EvalVisitor::visitComp_op(Python3Parser::Comp_opContext *ctx) {
    return std::any();
}

std::any EvalVisitor::visitAddorsub_op(Python3Parser::Addorsub_opContext *ctx) {
    return std::any();
}

std::any EvalVisitor::visitMuldivmod_op(Python3Parser::Muldivmod_opContext *ctx) {
    return std::any();
}