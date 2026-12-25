# RAM CODE Grammar (Current Implementation)

This grammar describes the syntax currently recognized by the lexer and parser. Function arguments and parameters are separated by whitespace; commas are not supported. A function call is both a statement and an expression.

## Notation

- `{ item }` means zero or more repetitions.
- `[ item ]` means optional.
- `|` means either alternative.
- `IDENT`, `INTEGER`, and `OP` are token classes produced by the lexer.
- `NEWLINE`, `INDENT`, and `DEDENT` are the line and indentation tokens produced by the lexer.

## Grammar

```ebnf
program          = { statement } EOF ;

statement        = exit_statement
                 | variable_statement
                 | assignment_statement
                 | function_definition
                 | function_call line_end
                 | NEWLINE ;

exit_statement   = "pushpak" "(" [ expression ] ")" line_end ;

variable_statement
                 = "patra" IDENT "=" expression NEWLINE ;

assignment_statement
                 = IDENT "=" expression NEWLINE ;

function_definition
                 = "karya" IDENT "(" [ parameter_list ] ")" ":" NEWLINE
                   INDENT { function_body_statement } "ret" expression NEWLINE DEDENT ;

function_body_statement
                 = exit_statement
                 | variable_statement
                 | assignment_statement
                 | function_call line_end
                 | NEWLINE ;

parameter_list   = IDENT { IDENT } ;

function_call    = IDENT "(" [ argument_list ] ")" ;

argument_list    = expression { expression } ;

expression       = term { binary_operator term } ;

term             = INTEGER
                 | IDENT
                 | function_call
                 | "(" expression ")" ;

binary_operator  = "+" | "-" | "*" | "/" ;
line_end         = NEWLINE | EOF ;
```

## Expression precedence

Multiplication and division bind more tightly than addition and subtraction. Operators at the same precedence associate left to right. Parentheses can override the default grouping.

```text
a + b * c       means       a + (b * c)
(a + b) * c     means       (a + b) * c
```

There are no unary operators yet. Function calls return an integer expression value, so they can be used in assignments and arithmetic expressions.

## Example

```text
karya add(a b) :
    x = a + b
    ret x

patra total = add(4 5) * 2
pushpak(total)
```

## Current boundaries

- Indentation uses groups of four spaces. The lexer currently handles a one-level indent or dedent change at a time.
- Calls and parameters use whitespace separators; commas are not tokenized.
- Function calls are supported as expressions, but there are no types, comparisons, conditions, or other control-flow constructs yet.
