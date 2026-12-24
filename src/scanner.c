#include "tree_sitter/parser.h"

#include <stdlib.h>
#include <string.h>
#include <wctype.h>

// Tracks .RECIPEPREFIX: the character it names starts every following recipe line.

enum TokenType {
    CUSTOM_RECIPEPREFIX,
    RECIPEPREFIX_VALUE,
    RECIPEPREFIX_RESET,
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

bool tree_sitter_make_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    Scanner *scanner = payload;

    if (valid_symbols[ERROR_SENTINEL]) {
        return false;
    }

    if (valid_symbols[RECIPEPREFIX_VALUE] || valid_symbols[RECIPEPREFIX_RESET]) {
        return scan_value(scanner, lexer, valid_symbols);
    }

    return valid_symbols[CUSTOM_RECIPEPREFIX] && scanner->prefix != 0 && scan_prefix(scanner, lexer);
}
