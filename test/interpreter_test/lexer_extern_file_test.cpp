#include "interpreter/lexer.h"

int main() {
    Lexer lex(ROOT_DIR "test/interpreter_test/lex_test_code.lnt");
    lex.tokenize();
    lex.logger();

    return 0;
}