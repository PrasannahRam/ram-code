#pragma once

#include <algorithm>
#include <utility>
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
                        gen.m_output << "    mov rax, " << term_int_lit->int_lit.value.value() << "\n";
                        gen.push("rax");
                    }
                    void operator()(const NodeTermIdent* term_ident) const
                    {   
                        //get the identifier from the list of variables and get its stack location
                        const auto identifier = std::ranges::find_if(std::as_const(gen.m_vars), [&](const Var& var) {
                        return var.name == term_ident->ident.value.value();
                        });

                        if (identifier == gen.m_vars.cend()) {
                        std::cerr << "Undeclared identifier: " << term_ident->ident.value.value() << std::endl;
                        exit(EXIT_FAILURE);
                        }
                        size_t offset = gen.m_stack_size - identifier->stack_loc;
                        gen.m_output<<"    mov r8,"<<offset*8<<"\n";
                        gen.m_output<<"    add r8,rsp\n";
                        gen.push("[r8]");
                    }
                    void operator()(const NodeTermParen* term_paren) const
                    {
                        gen.gen_expr(term_paren->expr);
                    }
                    
                };
                TermVisitor visitor({ .gen = *this });
                std::visit(visitor, term->var);
            
        };

        void gen_bin_expr(const NodeBinExpr* bin_expr){
            struct BinExprVisitor {
                            GenAsm& gen;

                            void operator()(const NodeBinExprAdd* add) const
                            {
                                gen.gen_expr(add->lhs);
                                gen.gen_expr(add->rhs);
                                gen.pop("rbx");
                                gen.pop("rax");
                                gen.m_output << "    add rax, rbx\n";
                                gen.push("rax");
                            }
                            void operator()(const NodeBinExprMulti* multi) const
                            {
                                gen.gen_expr(multi->lhs);
                                gen.gen_expr(multi->rhs);
                                gen.pop("rbx");
                                gen.pop("rax");
                                gen.m_output << "    imul rax, rbx\n";
                                gen.push("rax");
                            }
                            void operator()(const NodeBinExprSub* sub) const
                            {
                                gen.gen_expr(sub->lhs);
                                gen.gen_expr(sub->rhs);
                                gen.pop("rbx");
                                gen.pop("rax");
                                gen.m_output << "    sub rax, rbx\n";
                                gen.push("rax");
                            }
                            void operator()(const NodeBinExprDiv* div) const
                            {
                                gen.gen_expr(div->lhs);
                                gen.gen_expr(div->rhs);
                                gen.pop("rbx");
                                gen.pop("rax");
                                // Clear the remainder register before division
                                gen.m_output << "    xor rdx, rdx\n";
                                // Perform signed division: rax = rax / rbx, remainder in rdx
                                gen.m_output << "    idiv rbx\n";
                                // Push the quotient (result of division) onto the stack
                                gen.push("rax");
                            }
                            };
                        BinExprVisitor visitor { .gen = *this };
                        std::visit(visitor, bin_expr->var);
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
                ExprVisitor visitor { .gen = *this };
                std::visit(visitor, expr->var);
            }
        void write_mem_loc(int* location, int value) {
                
            }
    void gen_stmt(const NodeStmt* stmt)
    {
        struct StmtVisitor {
            GenAsm& gen;

            void operator()(const NodeStmtExit* stmt_exit) const
            {
                gen.gen_expr(&stmt_exit->expr);
                gen.m_output << "    ;; exit\n";
                gen.m_output << "    mov rax, 60\n";
                gen.pop("rdi");
                gen.m_output << "    syscall\n";
                
            }
            void operator()(const NodeStmtLet* stmt_let) const
            {   
                gen.m_output << "    ;; let\n";
                gen.gen_expr(&stmt_let->expr);
                if (std::ranges::find_if(
                        std::as_const(gen.m_vars),
                        [&](const Var& var) { return var.name == stmt_let->ident.value.value(); })
                    != gen.m_vars.cend()) {

                    
                    const auto identifier = std::ranges::find_if(std::as_const(gen.m_vars), [&](const Var& var) {
                        return var.name == stmt_let->ident.value.value();
                        });

                        size_t offset = gen.m_stack_size - identifier->stack_loc;
                        gen.m_output<<"    mov r8,"<<offset*8<<"\n";
                        gen.m_output<<"    add r8,rsp\n";
                        gen.pop("rax");
                        gen.m_output<<"    mov [r8], rax\n";


                    // std::cerr << "Identifier already used: " << stmt_let->ident.value.value() << std::endl;
                    // exit(EXIT_FAILURE);

                    
                };
                gen.m_vars.push_back({ .name = stmt_let->ident.value.value(), .stack_loc = gen.m_stack_size });

                
            }
            void operator()(const NodeStmtEnd* stmt_end) const
            {
                
            }
            void operator()(const NodeStmtLine* stmt_line) const
            {
                
            }   
            void operator()(const NodeFunc* func) const
            {
                // gen.m_output << "    ;; function call\n";
                // for (const auto& arg : func_call->args) {
                //     gen.gen_expr(arg);
                // }
                // gen.m_output << "    call " << func_call->ident.value.value() << "\n";
            }
            void operator()(const NodeFuncCall* func_call) const
            {
                // gen.m_output << "    ;; function call\n";
                // for (const auto& arg : func_call->args) {
                //     gen.gen_expr(arg);
                // }
                // gen.m_output << "    call " << func_call->ident.value.value() << "\n";
            }
        };
        StmtVisitor visitor({ .gen = *this });
        std::visit(visitor, stmt->var);
    }
    
    [[nodiscard]] std::string gen_prog()
    {
        m_output << "global _start\n_start:\n";

        for (const NodeStmt* stmt : m_prog.stmts) {
            // std::cout<<stmt->var.index()<<std::endl;
            gen_stmt(stmt);
        }
            // std::cout<<m_output.str()<<std::endl;


        m_output << "    mov rax, 60\n";
        m_output << "    mov rdi, 0\n";
        m_output << "    syscall\n";
        return m_output.str();
    }

private:
    NodeProg m_prog;
    std::stringstream m_output;

    struct Var {
        std::string name;
        size_t stack_loc;
    };

    void push(const std::string& reg)
    {
        m_output << "    push " << reg << "\n";
        m_stack_size++;
    }

    void pop(const std::string& reg)
    {
        m_output << "    pop " << reg << "\n";
        m_stack_size--;
    }

    size_t m_stack_size = 0;
    std::vector<Var> m_vars {};
};