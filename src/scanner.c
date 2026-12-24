#include "tree_sitter/parser.h"

#include <stdlib.h>
#include <string.h>
#include <wctype.h>

// Tracks .RECIPEPREFIX: the character it names starts every following recipe line.

enum TokenType {
    CUSTOM_RECIPEPREFIX,
    RECIPEPREFIX_VALUE,
    RECIPEPREFIX_RESET,
    SHELL_DOLLARS,
    ERROR_SENTINEL,
};

typedef struct {
    int32_t prefix; // 0 while the default tab is in effect; the grammar lexes that itself
} Scanner;

void *tree_sitter_make_external_scanner_create(void) { return calloc(1, sizeof(Scanner)); }

void tree_sitter_make_external_scanner_destroy(void *payload) { free(payload); }

unsigned tree_sitter_make_external_scanner_serialize(void *payload, char *buffer) {
    const Scanner *scanner = payload;
    memcpy(buffer, &scanner->prefix, sizeof(scanner->prefix));
    return sizeof(scanner->prefix);
}

void tree_sitter_make_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
    Scanner *scanner = payload;
    scanner->prefix = 0;
    if (length == sizeof(scanner->prefix)) {
        memcpy(&scanner->prefix, buffer, sizeof(scanner->prefix));
    }
}

static bool ends_value(const TSLexer *lexer) {
    return lexer->eof(lexer) || lexer->lookahead == '\r' || lexer->lookahead == '\n' || lexer->lookahead == '#';
}

static bool scan_value(Scanner *scanner, TSLexer *lexer, const bool *valid_symbols) {
    while (lexer->lookahead == ' ' || lexer->lookahead == '\t') {
        lexer->advance(lexer, true);
    }

    if (ends_value(lexer)) {
        // An empty value restores the tab.
        if (!valid_symbols[RECIPEPREFIX_RESET]) {
            return false;
        }
        scanner->prefix = 0;
        lexer->result_symbol = RECIPEPREFIX_RESET;
        return true;
    }

    // A value built from variables cannot be evaluated here; leave it to the grammar.
    if (lexer->lookahead == '$' || !valid_symbols[RECIPEPREFIX_VALUE]) {
        return false;
    }

    scanner->prefix = lexer->lookahead;
    while (!ends_value(lexer)) {
        lexer->advance(lexer, false);
    }
    lexer->result_symbol = RECIPEPREFIX_VALUE;
    return true;
}

static bool scan_prefix(const Scanner *scanner, TSLexer *lexer) {
    while (lexer->lookahead != scanner->prefix && iswspace(lexer->lookahead)) {
        lexer->advance(lexer, true);
    }

    if (lexer->lookahead != scanner->prefix || lexer->get_column(lexer) != 0) {
        return false;
    }

    lexer->advance(lexer, false);
    lexer->result_symbol = CUSTOM_RECIPEPREFIX;
    return true;
}

// Words that make `$$(word ...)` a function call written for a later `eval`.
static bool is_function_name(const char *word) {
    static const char *const names[] = {
        "abspath", "addprefix", "addsuffix", "and", "basename", "call", "dir", "error", "eval", "file",
        "filter", "filter-out", "findstring", "firstword", "flavor", "foreach", "if", "info", "join",
        "lastword", "let", "notdir", "or", "origin", "patsubst", "realpath", "shell", "sort", "strip",
        "subst", "suffix", "value", "warning", "wildcard", "word", "wordlist", "words",
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (strcmp(word, names[i]) == 0) {
            return true;
        }
    }
    return false;
}

// `$$` is a literal dollar, not a variable reference, when what follows is shell syntax:
// `$$((` arithmetic, `$$(cmd args)` substitution, or `$$)` and `$$"`.
static bool scan_shell_dollars(TSLexer *lexer) {
    while (lexer->lookahead == ' ' || lexer->lookahead == '\t') {
        lexer->advance(lexer, true);
    }
    for (int i = 0; i < 2; i++) {
        if (lexer->lookahead != '$') {
            return false;
        }
        lexer->advance(lexer, false);
    }
    lexer->mark_end(lexer);
    lexer->result_symbol = SHELL_DOLLARS;

    if (lexer->lookahead == ')' || lexer->lookahead == '"' || lexer->lookahead == '\'') {
        return true;
    }
    if (lexer->lookahead != '(') {
        return false;
    }
    lexer->advance(lexer, false);
    if (lexer->lookahead == '(') {
        return true;
    }

    // `$$($(tool) args)`: a command named by a variable.
    if (lexer->lookahead == '$') {
        lexer->advance(lexer, false);
        if (lexer->lookahead != '(') {
            return false;
        }
        int depth = 0;
        do {
            if (lexer->eof(lexer) || lexer->lookahead == '\n') {
                return false;
            }
            depth += lexer->lookahead == '(' ? 1 : lexer->lookahead == ')' ? -1 : 0;
            lexer->advance(lexer, false);
        } while (depth > 0);
        return lexer->lookahead == ' ' || lexer->lookahead == '\t';
    }

    // A command is a first word followed by a blank; a variable name has none.
    char word[16];
    size_t length = 0;
    while (!lexer->eof(lexer) && !iswspace(lexer->lookahead) && lexer->lookahead != ')' &&
           lexer->lookahead != '(' && lexer->lookahead != '$' && lexer->lookahead != ':') {
        if (length + 1 < sizeof(word)) {
            word[length++] = lexer->lookahead < 128 ? (char)lexer->lookahead : '?';
        }
        lexer->advance(lexer, false);
    }
    word[length] = '\0';

    return length > 0 && (lexer->lookahead == ' ' || lexer->lookahead == '\t') && !is_function_name(word);
}

bool tree_sitter_make_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    Scanner *scanner = payload;

    if (valid_symbols[ERROR_SENTINEL]) {
        return false;
    }

    if (valid_symbols[RECIPEPREFIX_VALUE] || valid_symbols[RECIPEPREFIX_RESET]) {
        return scan_value(scanner, lexer, valid_symbols);
    }

    if (valid_symbols[CUSTOM_RECIPEPREFIX] && scanner->prefix != 0) {
        return scan_prefix(scanner, lexer);
    }

    return valid_symbols[SHELL_DOLLARS] && scan_shell_dollars(lexer);
}
