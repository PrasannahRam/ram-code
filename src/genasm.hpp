#pragma once

#include <algorithm>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "parser.hpp"

class GenAsm {
public:
    explicit GenAsm(NodeProg prog)
        : m_prog(std::move(prog)) {}

    void gen_term(const NodeTerm* term)
    {
        struct TermVisitor {
            GenAsm& gen;

            void operator()(const NodeTermIntLit* term_int_lit) const
            {
                gen.out() << "    mov rax, " << term_int_lit->int_lit.value.value() << "\n";
                gen.push("rax");
            }

            void operator()(const NodeTermIdent* term_ident) const
            {
                const std::string& name = term_ident->ident.value.value();
                const auto identifier = std::ranges::find_if(
                    std::as_const(gen.m_vars),
                    [&](const Var& var) { return var.name == name; });

                if (identifier == gen.m_vars.cend()) {
                    std::cerr << "Undeclared identifier: " << name << std::endl;
                    std::exit(EXIT_FAILURE);
                }

                gen.out() << "    mov r8, " << gen.variable_offset(*identifier) << "\n";
                gen.out() << "    add r8, rsp\n";
                gen.push("[r8]");
            }

            void operator()(const NodeTermParen* term_paren) const
            {
                gen.gen_expr(term_paren->expr);
            }

            void operator()(const NodeFuncCall* func_call) const
            {
                gen.gen_func_call(func_call, true);
            }
        };

        std::visit(TermVisitor{*this}, term->var);
    }

    void gen_bin_expr(const NodeBinExpr* bin_expr)
    {
        struct BinExprVisitor {
            GenAsm& gen;

            void operator()(const NodeBinExprAdd* add) const
            {
                gen.gen_expr(add->lhs);
                gen.gen_expr(add->rhs);
                gen.pop("rbx");
                gen.pop("rax");
                gen.out() << "    add rax, rbx\n";
                gen.push("rax");
            }

            void operator()(const NodeBinExprMulti* multi) const
            {
                gen.gen_expr(multi->lhs);
                gen.gen_expr(multi->rhs);
                gen.pop("rbx");
                gen.pop("rax");
                gen.out() << "    imul rax, rbx\n";
                gen.push("rax");
            }

            void operator()(const NodeBinExprSub* sub) const
            {
                gen.gen_expr(sub->lhs);
                gen.gen_expr(sub->rhs);
                gen.pop("rbx");
                gen.pop("rax");
                gen.out() << "    sub rax, rbx\n";
                gen.push("rax");
            }

            void operator()(const NodeBinExprDiv* div) const
            {
                gen.gen_expr(div->lhs);
                gen.gen_expr(div->rhs);
                gen.pop("rbx");
                gen.pop("rax");
                gen.out() << "    cqo\n";
                gen.out() << "    idiv rbx\n";
                gen.push("rax");
            }
        };

        std::visit(BinExprVisitor{*this}, bin_expr->var);
    }

    void gen_expr(const NodeExpr* expr)
    {
        struct ExprVisitor {
            GenAsm& gen;

            void operator()(const NodeTerm* term) const
            {
                gen.gen_term(term);
            }

            void operator()(const NodeBinExpr* bin_expr) const
            {
                gen.gen_bin_expr(bin_expr);
            }
        };

        std::visit(ExprVisitor{*this}, expr->var);
    }

    void gen_stmt(const NodeStmt* stmt)
    {
        struct StmtVisitor {
            GenAsm& gen;

            void operator()(const NodeStmtExit* stmt_exit) const
            {
                gen.gen_expr(&stmt_exit->expr);
                gen.out() << "    ;; exit\n";
                gen.out() << "    mov rax, 60\n";
                gen.pop("rdi");
                gen.out() << "    syscall\n";
            }

            void operator()(const NodeStmtLet* stmt_let) const
            {
                gen.out() << "    ;; variable " << stmt_let->ident.value.value() << "\n";
                gen.gen_expr(&stmt_let->expr);

                const auto identifier = std::ranges::find_if(
                    std::as_const(gen.m_vars),
                    [&](const Var& var) { return var.name == stmt_let->ident.value.value(); });

                if (identifier == gen.m_vars.cend()) {
                    // The expression result is already on the stack. Keep that slot
                    // as the variable's storage for the rest of this scope.
                    gen.m_vars.push_back({
                        .name = stmt_let->ident.value.value(),
                        .stack_loc = gen.m_stack_size
                    });
                    return;
                }

                // Resolve the destination before popping the expression result,
                // because the pop changes rsp.
                gen.out() << "    mov r8, " << gen.variable_offset(*identifier) << "\n";
                gen.out() << "    add r8, rsp\n";
                gen.pop("rax");
                gen.out() << "    mov [r8], rax\n";
            }

            void operator()(const NodeStmtEnd*) const {}
            void operator()(const NodeStmtLine*) const {}

            void operator()(const NodeFunc*) const
            {
                // Function bodies are emitted in a separate pass after _start.
            }

            void operator()(const NodeFuncCall* func_call) const
            {
                gen.gen_func_call(func_call, false);
            }
        };

        std::visit(StmtVisitor{*this}, stmt->var);
    }

    [[nodiscard]] std::string gen_prog()
    {
        collect_functions();

        out() << "global _start\n_start:\n";
        for (const NodeStmt* stmt : m_prog.stmts) {
            gen_stmt(stmt);
        }
        out() << "    mov rax, 60\n";
        out() << "    mov rdi, 0\n";
        out() << "    syscall\n";

        // Generate each function into its own string, indexed by the matching
        // name/label in m_functions, then append the stored assembly.
        for (FunctionCode& function : m_functions) {
            std::stringstream function_output;
            std::stringstream* previous_output = m_active_output;
            m_active_output = &function_output;

            generate_function(*function.definition);
            function.assembly = function_output.str();

            m_active_output = previous_output;
        }

        for (const FunctionCode& function : m_functions) {
            out() << function.assembly;
        }
        return m_main_output.str();
    }

private:
    struct Var {
        std::string name;
        size_t stack_loc = 0;
        bool is_parameter = false;
        size_t param_index = 0;
    };

    struct FunctionCode {
        std::string name;
        std::string label;
        std::string assembly;
        size_t arity = 0;
        const NodeFunc* definition = nullptr;
    };

    NodeProg m_prog;
    std::stringstream m_main_output;
    std::stringstream* m_active_output = &m_main_output;
    std::vector<FunctionCode> m_functions;
    std::vector<Var> m_vars;
    size_t m_stack_size = 0;

    std::stringstream& out()
    {
        return *m_active_output;
    }

    const FunctionCode* find_function(const std::string& name) const
    {
        const auto function = std::ranges::find_if(
            m_functions, [&](const FunctionCode& item) { return item.name == name; });
        return function == m_functions.cend() ? nullptr : &*function;
    }

    void collect_functions()
    {
        for (const NodeStmt* stmt : m_prog.stmts) {
            if (const auto* function = std::get_if<NodeFunc*>(&stmt->var)) {
                const std::string name = (*function)->ident.value.value();
                if (find_function(name) != nullptr) {
                    std::cerr << "Function already defined: " << name << std::endl;
                    std::exit(EXIT_FAILURE);
                }
                m_functions.push_back({
                    .name = name,
                    .label = "ram_fn_" + name,
                    .arity = (*function)->args.size(),
                    .definition = *function
                });
            }
        }
    }

    size_t variable_offset(const Var& var) const
    {
        if (var.is_parameter) {
            // At function entry: [rsp] is the return address and arguments
            // follow in declaration order. Local pushes move them farther away.
            return (m_stack_size + var.param_index + 1) * 8;
        }
        return (m_stack_size - var.stack_loc) * 8;
    }

    void gen_func_call(const NodeFuncCall* func_call, bool keep_result)
    {
        const FunctionCode* function = find_function(func_call->ident.value.value());
        if (function == nullptr) {
            std::cerr << "Unknown function: " << func_call->ident.value.value() << std::endl;
            std::exit(EXIT_FAILURE);
        }
        if (func_call->args.size() != function->arity) {
            std::cerr << "Function '" << function->name << "' expects " << function->arity
                      << " argument(s), got " << func_call->args.size() << std::endl;
            std::exit(EXIT_FAILURE);
        }

        // Push in reverse so arg 0 is nearest to the return address in
        // the callee's stack frame.
        for (auto arg = func_call->args.rbegin(); arg != func_call->args.rend(); ++arg) {
            gen_expr(*arg);
        }

        out() << "    call " << function->label << "\n";
        if (!func_call->args.empty()) {
            out() << "    add rsp, " << func_call->args.size() * 8 << "\n";
            m_stack_size -= func_call->args.size();
        }
        if (keep_result) {
            push("rax");
        }
    }

    void generate_function(const NodeFunc& function)
    {
        const std::vector<Var> saved_vars = std::move(m_vars);
        const size_t saved_stack_size = m_stack_size;
        m_vars.clear();
        m_stack_size = 0;

        const FunctionCode* info = find_function(function.ident.value.value());
        out() << info->label << ":\n";
        out() << "    ;; function " << info->name << "\n";

        for (size_t i = 0; i < function.args.size(); ++i) {
            const std::string name = function.args[i].value.value();
            const auto duplicate = std::ranges::find_if(
                std::as_const(m_vars), [&](const Var& var) { return var.name == name; });
            if (duplicate != m_vars.cend()) {
                std::cerr << "Duplicate parameter '" << name << "' in function '"
                          << info->name << "'" << std::endl;
                std::exit(EXIT_FAILURE);
            }
            m_vars.push_back({.name = name, .is_parameter = true, .param_index = i});
        }

        for (const NodeStmt* stmt : function.progs->stmts) {
            gen_stmt(stmt);
        }

        gen_expr(function.ret_val);
        pop("rax");
        if (m_stack_size != 0) {
            out() << "    add rsp, " << m_stack_size * 8 << "\n";
            m_stack_size = 0;
        }
        out() << "    ret\n";

        m_vars = saved_vars;
        m_stack_size = saved_stack_size;
    }

    void push(const std::string& reg)
    {
        out() << "    push " << reg << "\n";
        ++m_stack_size;
    }

    void pop(const std::string& reg)
    {
        out() << "    pop " << reg << "\n";
        --m_stack_size;
    }
};
