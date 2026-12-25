#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "lexer.hpp"
#include "parser.hpp"
#include "genasm.hpp"


// std::string tokensToAsm(const std::vector<Token>& tokens) {
//     std::ostringstream asmCode;
//     asmCode << "global _start\n_start:\n";

//     for (size_t i = 0; i < tokens.size(); i++) {
//         if (tokens[i].type == TokenType::_return) {
//             if (i + 1 < tokens.size() && tokens[i + 1].type == TokenType::arg) {
//                 asmCode << "    mov rax, 60\n"; // syscall number for exit
//                 asmCode << "    mov rdi, " << tokens[i + 1].value << "\n";
//                 asmCode << "    syscall\n";
//                 i++;
//             }
//         }
//     }

//     return asmCode.str();
// }



int main(int argc, char* argv[]) {
    // std::string arg = argv[1];
//     std::ifstream input(argv[1]);
// if (!input.is_open()) {
//     std::cerr << "Error: Could not open file " << argv[1] << std::endl;
//     return EXIT_FAILURE;
// }
    if (argc != 2) {
        std::cerr << "Incorrect usage." << std::endl;
        std::cerr << "Usage: " << argv[0] << " <file>" << std::endl;
        return EXIT_FAILURE;
    }

    // int* vals[10];// Array to hold values for identifiers

    // ArenaAllocator m_allocator(1024 * 1024); // 1 MB arena allocator
    
    // for (int i = 0; i < sizeof(vals) / sizeof(vals[0]); ++i) {
    //     vals[i] = m_allocator.allocate<int>();
    //     *vals[i] = i; // Initialize to zero
    // }
    // for (int i = 0; i < 10; ++i) {
    //     std::cout << "vals[" << i << "] = " << *vals[i] << std::endl;
    // }

    std::string source_file;
    {
        std::stringstream contents_stream;
        std::fstream input(argv[1], std::ios::in);
        contents_stream << input.rdbuf();
        source_file = contents_stream.str();
    }
    Lexer lexer(std::move(source_file));

    std::vector<Token> tokens = lexer.tokenize();

    // for (const auto& token : tokens) {
    //     std::cout << "Token: " << tokenTypeToString(token.type) << ", Line: " << token.line;
    //     if (token.value.has_value()) {
    //         std::cout << ", Value: " << token.value.value();
    //     }
    //     std::cout << std::endl;
    // }

    Parser parser(std::move(tokens));
    std::optional<NodeProg> tree = parser.parse_prog();

    GenAsm gen(tree.value());
    
    std::ofstream outFile("output.asm");
    if (!outFile.is_open()) {
        std::cerr << "Error: Could not open output.asm for writing." << std::endl;
        return EXIT_FAILURE;
    }
    outFile << gen.gen_prog() ;
    outFile.close();
    
    system("nasm -f elf64 output.asm && ld output.o -o output");

    return 0;
};