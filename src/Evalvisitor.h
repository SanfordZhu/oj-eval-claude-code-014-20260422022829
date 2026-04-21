#pragma once
#ifndef PYTHON_INTERPRETER_EVALVISITOR_H
#define PYTHON_INTERPRETER_EVALVISITOR_H

#include "Python3ParserBaseVisitor.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <any>
#include <memory>
#include <iostream>
#include <cstdint>
#include <algorithm>
#include <stdexcept>

// Forward declarations - these are already defined in Python3Parser.h

// Simple BigInt class for arbitrary precision integers
class BigInt {
private:
    std::string value; // Store as string for simplicity
    bool negative;

    // Helper methods
    static std::string addStrings(const std::string& a, const std::string& b);
    static std::string subtractStrings(const std::string& a, const std::string& b);
    static std::string multiplyStrings(const std::string& a, const std::string& b);
    static std::pair<std::string, std::string> divideStrings(const std::string& a, const std::string& b);
    static bool lessThan(const std::string& a, const std::string& b);
    static bool equals(const std::string& a, const std::string& b);

public:
    BigInt();
    BigInt(const std::string& str);
    BigInt(int64_t val);

    // Arithmetic operations
    BigInt operator+(const BigInt& other) const;
    BigInt operator-(const BigInt& other) const;
    BigInt operator*(const BigInt& other) const;
    BigInt operator/(const BigInt& other) const;
    BigInt operator%(const BigInt& other) const;

    // Comparison operators
    bool operator<(const BigInt& other) const;
    bool operator<=(const BigInt& other) const;
    bool operator>(const BigInt& other) const;
    bool operator>=(const BigInt& other) const;
    bool operator==(const BigInt& other) const;
    bool operator!=(const BigInt& other) const;

    // Unary operators
    BigInt operator-() const;

    // Conversion
    std::string toString() const;
    int64_t toInt64() const;
    double toDouble() const;

    // Check if zero
    bool isZero() const;
};

// Value types
struct Value {
    enum Type { NONE, BOOL, INT, FLOAT, STR, TUPLE };
    Type type;

    // Union would be better but std::any is easier
    std::any data;

    Value() : type(NONE) {}
    Value(bool b) : type(BOOL), data(b) {}
    Value(const BigInt& i) : type(INT), data(i) {}
    Value(double f) : type(FLOAT), data(f) {}
    Value(const std::string& s) : type(STR), data(s) {}
    Value(const std::vector<Value>& t) : type(TUPLE), data(t) {}

    // Helper methods
    std::string toString() const;
    bool toBool() const;
    BigInt toInt() const;
    double toFloat() const;
};

// Scope for variables
class Scope {
public:
    std::unordered_map<std::string, Value> variables;
    Scope* parent = nullptr;

    Value* get(const std::string& name);
    void set(const std::string& name, const Value& value);
    bool exists(const std::string& name) const;
};

// Function definition
struct Function {
    Python3Parser::ParametersContext* params;
    Python3Parser::SuiteContext* body;
    Scope* closure; // For capturing outer scope variables
};

class EvalVisitor : public Python3ParserBaseVisitor {
private:
    // Runtime state
    Scope* currentScope;
    std::unordered_map<std::string, Function> functions;

    // Control flow
    bool shouldBreak = false;
    bool shouldContinue = false;
    bool shouldReturn = false;
    Value returnValue;

    // Helper methods
    Value evaluateArithmetic(const Value& lhs, const Value& rhs, const std::string& op);
    Value evaluateComparison(const Value& lhs, const Value& rhs, const std::string& op);
    Value evaluateLogical(const Value& lhs, const Value& rhs, const std::string& op);
    Value evaluateUnary(const Value& val, const std::string& op);

    // Built-in functions
    Value builtinPrint(const std::vector<Value>& args);
    Value builtinInt(const std::vector<Value>& args);
    Value builtinFloat(const std::vector<Value>& args);
    Value builtinStr(const std::vector<Value>& args);
    Value builtinBool(const std::vector<Value>& args);

public:
    EvalVisitor();
    ~EvalVisitor();

    // Override all visitor methods
    std::any visitFile_input(Python3Parser::File_inputContext *ctx) override;
    std::any visitFuncdef(Python3Parser::FuncdefContext *ctx) override;
    std::any visitParameters(Python3Parser::ParametersContext *ctx) override;
    std::any visitTypedargslist(Python3Parser::TypedargslistContext *ctx) override;
    std::any visitTfpdef(Python3Parser::TfpdefContext *ctx) override;
    std::any visitStmt(Python3Parser::StmtContext *ctx) override;
    std::any visitSimple_stmt(Python3Parser::Simple_stmtContext *ctx) override;
    std::any visitSmall_stmt(Python3Parser::Small_stmtContext *ctx) override;
    std::any visitExpr_stmt(Python3Parser::Expr_stmtContext *ctx) override;
    std::any visitAugassign(Python3Parser::AugassignContext *ctx) override;
    std::any visitFlow_stmt(Python3Parser::Flow_stmtContext *ctx) override;
    std::any visitBreak_stmt(Python3Parser::Break_stmtContext *ctx) override;
    std::any visitContinue_stmt(Python3Parser::Continue_stmtContext *ctx) override;
    std::any visitReturn_stmt(Python3Parser::Return_stmtContext *ctx) override;
    std::any visitCompound_stmt(Python3Parser::Compound_stmtContext *ctx) override;
    std::any visitIf_stmt(Python3Parser::If_stmtContext *ctx) override;
    std::any visitWhile_stmt(Python3Parser::While_stmtContext *ctx) override;
    std::any visitSuite(Python3Parser::SuiteContext *ctx) override;
    std::any visitTest(Python3Parser::TestContext *ctx) override;
    std::any visitOr_test(Python3Parser::Or_testContext *ctx) override;
    std::any visitAnd_test(Python3Parser::And_testContext *ctx) override;
    std::any visitNot_test(Python3Parser::Not_testContext *ctx) override;
    std::any visitComparison(Python3Parser::ComparisonContext *ctx) override;
    std::any visitComp_op(Python3Parser::Comp_opContext *ctx) override;
    std::any visitArith_expr(Python3Parser::Arith_exprContext *ctx) override;
    std::any visitAddorsub_op(Python3Parser::Addorsub_opContext *ctx) override;
    std::any visitTerm(Python3Parser::TermContext *ctx) override;
    std::any visitMuldivmod_op(Python3Parser::Muldivmod_opContext *ctx) override;
    std::any visitFactor(Python3Parser::FactorContext *ctx) override;
    std::any visitAtom_expr(Python3Parser::Atom_exprContext *ctx) override;
    std::any visitTrailer(Python3Parser::TrailerContext *ctx) override;
    std::any visitAtom(Python3Parser::AtomContext *ctx) override;
    std::any visitFormat_string(Python3Parser::Format_stringContext *ctx) override;
    std::any visitTestlist(Python3Parser::TestlistContext *ctx) override;
    std::any visitArglist(Python3Parser::ArglistContext *ctx) override;
    std::any visitArgument(Python3Parser::ArgumentContext *ctx) override;
};

#endif//PYTHON_INTERPRETER_EVALVISITOR_H
