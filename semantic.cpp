#include "lex.h"

#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

class Generator {
public:
    std::string generate(const ProgramNode& program) {
        out_ << ".intel_syntax noprefix\n";
        out_ << ".global " << program.function.name << "\n";
        out_ << program.function.name << ":\n";
        out_ << "  push rbp\n";
        out_ << "  mov rbp, rsp\n";
        collectLocals(program.function.body);
        stackSize_ = static_cast<int>(locals_.size()) * 8;
        if (stackSize_ > 0) out_ << "  sub rsp, " << stackSize_ << "\n";
        emitStatements(program.function.body);
        out_ << returnLabel_ << ":\n";
        out_ << "  mov rsp, rbp\n";
        out_ << "  pop rbp\n";
        out_ << "  ret\n";
        out_ << ".section .note.GNU-stack,\"\",@progbits\n";
        return out_.str();
    }

private:
    void collectLocals(const std::vector<std::unique_ptr<StmtNode>>& statements) {
        for (const auto& stmt : statements) {
            if (stmt->kind == "var") {
                if (locals_.count(stmt->name)) throw std::runtime_error("duplicate variable: " + stmt->name);
                locals_[stmt->name] = static_cast<int>(locals_.size() + 1) * 8;
            }
            collectLocals(stmt->thenBody);
            collectLocals(stmt->elseBody);
        }
    }

    void emitStatements(const std::vector<std::unique_ptr<StmtNode>>& statements) {
        for (const auto& stmt : statements) emitStatement(*stmt);
    }

    void emitStatement(const StmtNode& stmt) {
        if (stmt.kind == "var") {
            if (stmt.expr) {
                emitExpr(*stmt.expr);
                store(stmt.name);
            }
            return;
        }
        if (stmt.kind == "assign") {
            emitExpr(*stmt.expr);
            store(stmt.name);
            return;
        }
        if (stmt.kind == "return") {
            emitExpr(*stmt.expr);
            out_ << "  jmp " << returnLabel_ << "\n";
            return;
        }
        if (stmt.kind == "if") {
            std::string elseLabel = nextLabel(".Lelse");
            std::string endLabel = nextLabel(".Lendif");
            emitExpr(*stmt.condition);
            out_ << "  cmp rax, 0\n";
            out_ << "  je " << elseLabel << "\n";
            emitStatements(stmt.thenBody);
            out_ << "  jmp " << endLabel << "\n";
            out_ << elseLabel << ":\n";
            emitStatements(stmt.elseBody);
            out_ << endLabel << ":\n";
            return;
        }
        if (stmt.kind == "while") {
            std::string beginLabel = nextLabel(".Lwhile");
            std::string endLabel = nextLabel(".Lendwhile");
            out_ << beginLabel << ":\n";
            emitExpr(*stmt.condition);
            out_ << "  cmp rax, 0\n";
            out_ << "  je " << endLabel << "\n";
            emitStatements(stmt.thenBody);
            out_ << "  jmp " << beginLabel << "\n";
            out_ << endLabel << ":\n";
            return;
        }
        throw std::runtime_error("unknown statement kind: " + stmt.kind);
    }

    void emitExpr(const ExprNode& expr) {
        if (expr.kind == "number") {
            out_ << "  mov rax, " << expr.value << "\n";
            return;
        }
        if (expr.kind == "variable") {
            load(expr.value);
            return;
        }
        emitExpr(*expr.left);
        out_ << "  push rax\n";
        emitExpr(*expr.right);
        out_ << "  mov rdi, rax\n";
        out_ << "  pop rax\n";
        if (expr.value == "+") out_ << "  add rax, rdi\n";
        else if (expr.value == "-") out_ << "  sub rax, rdi\n";
        else if (expr.value == "*") out_ << "  imul rax, rdi\n";
        else if (expr.value == "/") { out_ << "  cqo\n"; out_ << "  idiv rdi\n"; }
        else if (expr.value == "%") { out_ << "  cqo\n"; out_ << "  idiv rdi\n"; out_ << "  mov rax, rdx\n"; }
        else emitComparison(expr.value);
    }

    void emitComparison(const std::string& op) {
        out_ << "  cmp rax, rdi\n";
        if (op == "==") out_ << "  sete al\n";
        else if (op == "!=") out_ << "  setne al\n";
        else if (op == "<") out_ << "  setl al\n";
        else if (op == "<=") out_ << "  setle al\n";
        else if (op == ">") out_ << "  setg al\n";
        else if (op == ">=") out_ << "  setge al\n";
        else throw std::runtime_error("unknown operator: " + op);
        out_ << "  movzx rax, al\n";
    }

    void load(const std::string& name) {
        out_ << "  mov rax, QWORD PTR [rbp-" << offset(name) << "]\n";
    }
    void store(const std::string& name) {
        out_ << "  mov QWORD PTR [rbp-" << offset(name) << "], rax\n";
    }
    int offset(const std::string& name) const {
        auto it = locals_.find(name);
        if (it == locals_.end()) throw std::runtime_error("undeclared variable: " + name);
        return it->second;
    }
    std::string nextLabel(const std::string& base) { return base + std::to_string(labelId_++); }

    std::ostringstream out_;
    std::map<std::string, int> locals_;
    int stackSize_ = 0;
    int labelId_ = 0;
    const std::string returnLabel_ = ".Lreturn";
};

std::string generateAssembly(const ProgramNode& program) {
    return Generator().generate(program);
}

CompileResult compileSource(const std::string& source) {
    CompileResult result;
    result.tokens = lexSource(source);
    ProgramNode program = parseMiniC(result.tokens);
    result.astDump = dumpAst(program);
    result.assembly = generateAssembly(program);
    return result;
}
