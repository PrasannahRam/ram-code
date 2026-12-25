#pragma once
#include <optional>
#include <string>
#include <vector>
#include <iostream>
#include "arena-allocator.hpp"

enum class TokenType {
    exit,
    ident,
    int_lit,
    open_paren,
    close_paren,
    space,
    tab,
    eq,
    let,
    eof,
    eol,
    plus,
    mult,
    minus,
    div,
    _if_,
    scope_begin,
    scope_end,
    func,
    colon,
    ret
};

//for testing purposes, to print the token type as a string
std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::int_lit:     return "int_lit";
        case TokenType::open_paren:  return "open_paren";
        case TokenType::close_paren: return "close_paren";
        case TokenType::exit:        return "exit";
        case TokenType::ident:       return "ident";
        case TokenType::space:       return "space";
        case TokenType::tab:         return "tab";
        case TokenType::eq:          return "eq";
        case TokenType::let:         return "let";
        case TokenType::eof:         return "eof";
        case TokenType::eol:         return "eol";
        case TokenType::plus:        return "plus";
        case TokenType::mult:        return "mult";
        case TokenType::minus:       return "minus";
        case TokenType::div:         return "div";
        case TokenType::_if_:         return "_if_";
        case TokenType::scope_begin: return "scope_begin";
        case TokenType::scope_end:   return "scope_end";
        case TokenType::func:        return "func";
        case TokenType::colon:       return "colon";
        case TokenType::ret:         return "ret";

        default:                     return "unknown";
    }
}

struct Token {
    TokenType type;
    int line;
    std::optional<std::string> value {};
};

class Lexer {
public:
    explicit Lexer(std::string src)
        : m_src(std::move(src)){

        }

    void check_indentation(std::vector<Token>& tokens, int line_count) {
        int current_indentation = 0;
        int whitespace_count = 0;
        while (peek().has_value() && peek().value() == ' ') {
            consume();
            whitespace_count++;
            if (whitespace_count!=0 && whitespace_count%4 == 0){
                current_indentation++;
            } 
        }
        if (whitespace_count!=0 && whitespace_count%4 != 0){
            std::cerr<<"Indentation error in line:"<<line_count<<std::endl;
            exit(EXIT_FAILURE);
        }

        
        
        if (current_indentation - indentation_level == 1) {
                tokens.push_back({ TokenType::scope_begin, line_count,std::to_string(current_indentation) });
                indentation_level = current_indentation;
        } else if (current_indentation - indentation_level == -1) {
                tokens.push_back({ TokenType::scope_end, line_count,std::to_string(current_indentation) });
                indentation_level = current_indentation;
        }
        else if (current_indentation == indentation_level && whitespace_count%4 == 0){
            // Do nothing, same indentation level
        } 
        // else {
        //     std::cerr<<"Indetations error in line:"<<line_count<<std::endl;
        //     exit(EXIT_FAILURE);
        // }
        
        
    }

    std::vector<Token> tokenize(){
        std::vector<Token> tokens;
        std::string buf;
        int line_count = 1;
        while (peek().has_value()) {
            if (std::isalpha(peek().value())) {
                buf.push_back(consume());
                while (peek().has_value() && std::isalnum(peek().value())) {        // consume until a non alphabric or a non number comes
                    buf.push_back(consume());
                }
                if (buf == "pushpak") {
                    tokens.push_back({ TokenType::exit, line_count });
                    buf.clear();
                }else if (buf == "karya") {
                    tokens.push_back({ TokenType::func, line_count });
                    buf.clear();
                }else if (buf == "patra") {
                    tokens.push_back({ TokenType::let, line_count });
                    buf.clear();
                }
                // else if (buf == "yadi") {
                //     tokens.push_back({ TokenType::_if_, line_count });
                //     buf.clear();
                // }
                else if (buf == "ret") {
                    tokens.push_back({ TokenType::ret, line_count });
                    buf.clear();
                }
                else {
                    tokens.push_back({ TokenType::ident, line_count, buf });
                    buf.clear();
                }
            }
            else if (std::isdigit(peek().value())) {
                buf.push_back(consume());
                while (peek().has_value() && std::isdigit(peek().value())) {
                    buf.push_back(consume());
                }
                tokens.push_back({ TokenType::int_lit, line_count, buf });
                buf.clear();
            }
            else if (peek().value() == '(') {
                consume();
                tokens.push_back({ TokenType::open_paren, line_count });
            }
            else if (peek().value() == ')') {
                consume();
                tokens.push_back({ TokenType::close_paren, line_count });
            }
            else if (peek().value() == '\n') {
                consume();
                tokens.push_back({ TokenType::eol, line_count });
                line_count++;

                check_indentation(tokens, line_count);
            }
            
            else if(peek().value() == '\t'){
                consume();
                tokens.push_back({ TokenType::tab, line_count, "\t" });
            }

            else if(peek().value() == ' '){
                consume();
                // tokens.push_back({ TokenType::space, line_count, " " });
            }
            else if(peek().value() == '='){
                consume();
                tokens.push_back({ TokenType::eq, line_count, "=" });
            }else if (peek().value() == '+') {
                consume();
                tokens.push_back({ TokenType::plus, line_count });
            }
            else if (peek().value() == '*') {
                consume();
                tokens.push_back({ TokenType::mult, line_count });
            }
            else if (peek().value() == '-') {
                consume();
                tokens.push_back({ TokenType::minus, line_count });
            }
            else if (peek().value() == '/') {
                consume();
                tokens.push_back({ TokenType::div, line_count });
            }
            else if (peek().value() == ':') {
                consume();
                tokens.push_back({ TokenType::colon, line_count });
            }
            else {
                std::cerr << "Unexpected character: " << peek().value() << " at line: " << line_count << std::endl;
                exit(EXIT_FAILURE);
            }
        }
        tokens.push_back({ TokenType::eof, line_count });
        return tokens;

    }

private:
    [[nodiscard]] std::optional<char> peek(const size_t offset = 0) const
    {
        // if (m_index  == m_src.length()) {
        //     return {};
        // }
        if (m_index + offset >= m_src.length()) {
            return {};
        }
        return m_src.at(m_index + offset);
    }

    char consume()
    {
        return m_src.at(m_index++);
    }
    const std::string m_src;
    size_t m_index = 0;
    int indentation_level = 0;
};