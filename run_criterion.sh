#-- kod vygenerovany AI
#Prompt: napis testy pro parser (rekurzivni sestup) vcetne vyrazu ktere jsou reseny pomoci PSA. vyuzij knihovnu criterion. vetsinu testu pis jako blackbox.
#!/bin/bash
# Spusteni Criterion testu parseru:  ./run_criterion.sh [prepinace Criterionu]
# Rozlozeni: src/  include/  tests/  (tests je na stejne urovni jako src a include)
# scanner.c se NESLINKUJE: get_next_token dodava tests/test_lexer.c.
set -e
cd "$(dirname "$0")"
SRC="src/ll.c src/psa.c src/stack.c src/ast.c src/parser.c"
TESTS="tests/test_lexer.c tests/test_helpers.c tests/test_blackbox.c tests/test_whitebox.c"
gcc -std=gnu2x -g -Wall -Wextra -Wno-unused-parameter -fsanitize=address,undefined \
    -Iinclude -Isrc -Itests $SRC $TESTS -lcriterion -o tests/test_runner
./tests/test_runner "$@"
