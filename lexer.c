#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Token Types
typedef enum {
    TOKEN_KEYWORD,
    TOKEN_IDENTIFIER,
    TOKEN_NUMBER_INT,
    TOKEN_NUMBER_FLOAT,
    TOKEN_STRING,
    TOKEN_OPERATOR,
    TOKEN_DELIMITER,
    TOKEN_EOF,
    TOKEN_ERROR
} TokenType;

// Token Structure
typedef struct {
    TokenType type;
    char *lexeme;
    int line;
    int col;
} Token;

// Token List Structure (Dynamic Array)
typedef struct {
    Token *tokens;
    size_t count;
    size_t capacity;
} TokenList;

// Function Prototypes
void init_token_list(TokenList *list);
void add_token(TokenList *list, Token token);
void free_token_list(TokenList *list);
const char* get_token_type_name(TokenType type);
TokenList tokenize(const char *source);
void print_token(Token token);
char* read_file(const char *filename);

// Helper Functions
int is_whitespace(char c);
void skip_whitespace(const char **cursor, int *line, int *col);
int skip_comment(const char **cursor, int *line, int *col);
int is_keyword(const char *str);

Token read_identifier_or_keyword(const char **cursor, int *line, int *col);
Token read_number(const char **cursor, int *line, int *col);
Token read_string(const char **cursor, int *line, int *col);
Token read_operator_or_delimiter(const char **cursor, int *line, int *col);

// Main Function
int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <source_file>\n", argv[0]);
        return 1;
    }

    char *source = read_file(argv[1]);
    if (!source) {
        fprintf(stderr, "Error: Could not read file %s\n", argv[1]);
        return 1;
    }

    TokenList tokens = tokenize(source);

    for (size_t i = 0; i < tokens.count; i++) {
        print_token(tokens.tokens[i]);
    }

    free_token_list(&tokens);
    free(source);

    return 0;
}

// Token List Implementation
void init_token_list(TokenList *list) {
    list->tokens = NULL;
    list->count = 0;
    list->capacity = 0;
}

void add_token(TokenList *list, Token token) {
    if (list->count >= list->capacity) {
        size_t new_capacity = (list->capacity == 0) ? 10 : list->capacity * 2;
        Token *new_tokens = realloc(list->tokens, new_capacity * sizeof(Token));
        if (!new_tokens) {
            fprintf(stderr, "Memory allocation failed\n");
            exit(1);
        }
        list->tokens = new_tokens;
        list->capacity = new_capacity;
    }
    list->tokens[list->count++] = token;
}

void free_token_list(TokenList *list) {
    for (size_t i = 0; i < list->count; i++) {
        free(list->tokens[i].lexeme);
    }
    free(list->tokens);
    list->tokens = NULL;
    list->count = 0;
    list->capacity = 0;
}

const char* get_token_type_name(TokenType type) {
    switch (type) {
        case TOKEN_KEYWORD: return "KEYWORD";
        case TOKEN_IDENTIFIER: return "IDENTIFIER";
        case TOKEN_NUMBER_INT: return "NUMBER_INT";
        case TOKEN_NUMBER_FLOAT: return "NUMBER_FLOAT";
        case TOKEN_STRING: return "STRING";
        case TOKEN_OPERATOR: return "OPERATOR";
        case TOKEN_DELIMITER: return "DELIMITER";
        case TOKEN_EOF: return "EOF";
        case TOKEN_ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

void print_token(Token token) {
    printf("<%s, \"%s\", %d, %d>\n", get_token_type_name(token.type), token.lexeme, token.line, token.col);
}

char* read_file(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long length = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *buffer = malloc(length + 1);
    if (!buffer) {
        fclose(f);
        return NULL;
    }

    size_t read_len = fread(buffer, 1, length, f);
    buffer[read_len] = '\0';
    fclose(f);
    return buffer;
}

// Helper Implementations
int is_whitespace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

void skip_whitespace(const char **cursor, int *line, int *col) {
    while (is_whitespace(**cursor)) {
        if (**cursor == '\n') {
            (*line)++;
            *col = 1;
        } else {
            (*col)++;
        }
        (*cursor)++;
    }
}

// Skips comments (both single-line and multi-line)
// Returns 1 if a comment was skipped, 0 otherwise
int skip_comment(const char **cursor, int *line, int *col) {
    if (**cursor == '/' && *(*cursor + 1) == '/') {
        // Single-line comment
        while (**cursor != '\n' && **cursor != '\0') {
            (*cursor)++;
            (*col)++;
        }
        return 1;
    } else if (**cursor == '/' && *(*cursor + 1) == '*') {
        // Multi-line comment
        (*cursor) += 2;
        *col += 2;
        while (**cursor != '\0') {
            if (**cursor == '*' && *(*cursor + 1) == '/') {
                (*cursor) += 2;
                *col += 2;
                return 1;
            }
            if (**cursor == '\n') {
                (*line)++;
                *col = 1;
            } else {
                (*col)++;
            }
            (*cursor)++;
        }
        return 1;
    }
    return 0;
}

int is_keyword(const char *str) {
    const char *keywords[] = {
        "programa", "inicio", "fim", "inteiro", "flutuante", "se", "entao", "senao", "fimse",
        "para", "de", "ate", "passo", "faca", "fimpara", "enquanto", "fimenquanto",
        "e", "ou", "nao", "leia", "escreva", "escreval", "procedimento", "retorna", "vazio", "div",
        NULL
    };
    for (int i = 0; keywords[i] != NULL; i++) {
        if (strcmp(str, keywords[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

Token read_identifier_or_keyword(const char **cursor, int *line, int *col) {
    const char *start = *cursor;
    int length = 0;
    int start_col = *col;

    while (isalnum(**cursor) || **cursor == '_') {
        (*cursor)++;
        (*col)++;
        length++;
    }

    char *lexeme = malloc(length + 1);
    strncpy(lexeme, start, length);
    lexeme[length] = '\0';

    Token token;
    token.line = *line;
    token.col = start_col;
    token.lexeme = lexeme;

    if (is_keyword(lexeme)) {
        token.type = TOKEN_KEYWORD;
    } else {
        token.type = TOKEN_IDENTIFIER;
    }
    return token;
}

Token read_number(const char **cursor, int *line, int *col) {
    const char *start = *cursor;
    int length = 0;
    int start_col = *col;
    int is_float = 0;

    // Read initial digits
    while (isdigit(**cursor)) {
        (*cursor)++;
        (*col)++;
        length++;
    }

    // Check for decimal point
    if (**cursor == '.') {
        is_float = 1;
        (*cursor)++;
        (*col)++;
        length++;
        while (isdigit(**cursor)) {
            (*cursor)++;
            (*col)++;
            length++;
        }
    }

    // Check for scientific notation
    if (**cursor == 'e' || **cursor == 'E') {
        is_float = 1;
        (*cursor)++;
        (*col)++;
        length++;
        if (**cursor == '+' || **cursor == '-') {
            (*cursor)++;
            (*col)++;
            length++;
        }
        while (isdigit(**cursor)) {
            (*cursor)++;
            (*col)++;
            length++;
        }
    }

    char *lexeme = malloc(length + 1);
    strncpy(lexeme, start, length);
    lexeme[length] = '\0';

    Token token;
    token.line = *line;
    token.col = start_col;
    token.lexeme = lexeme;
    token.type = is_float ? TOKEN_NUMBER_FLOAT : TOKEN_NUMBER_INT;

    return token;
}

Token read_string(const char **cursor, int *line, int *col) {
    const char *start = *cursor;
    int start_line = *line;
    int start_col = *col;

    (*cursor)++; // skip "
    (*col)++;

    int closed = 0;
    int error = 0;

    while (**cursor != '\0') {
        if (**cursor == '"') {
            closed = 1;
            (*cursor)++;
            (*col)++;
            break;
        }
        if (**cursor == '\n') {
            error = 1;
            break; // Stop at newline
        }
        if (**cursor == '\\') {
            (*cursor)++;
            (*col)++;
            if (**cursor != '\0') {
                (*cursor)++;
                (*col)++;
            }
        } else {
            (*cursor)++;
            (*col)++;
        }
    }

    int length = *cursor - start;
    char *lexeme = malloc(length + 1);
    strncpy(lexeme, start, length);
    lexeme[length] = '\0';

    Token token;
    token.line = start_line;
    token.col = start_col;
    token.lexeme = lexeme;

    if (error || !closed) {
        token.type = TOKEN_ERROR;
        // Print error to stderr as requested
        fprintf(stderr, "Error: Unclosed string at line %d, col %d\n", start_line, start_col);
    } else {
        token.type = TOKEN_STRING;
    }

    return token;
}

Token read_operator_or_delimiter(const char **cursor, int *line, int *col) {
    const char *start = *cursor;
    int start_col = *col;

    // Check for 2-char operators
    // ==, !=, <=, >=
    // Also possibly // or /* handled by skip_comment already?
    // skip_comment is called before this.
    // But division / is an operator.

    char c = **cursor;
    char next = *(*cursor + 1);

    int len = 1;
    TokenType type = TOKEN_OPERATOR; // Default

    if ((c == '=' && next == '=') ||
        (c == '!' && next == '=') ||
        (c == '<' && next == '=') ||
        (c == '>' && next == '=')) {
        len = 2;
        type = TOKEN_OPERATOR;
    } else if (strchr("+-*/=<>", c)) {
        len = 1;
        type = TOKEN_OPERATOR;
    } else if (strchr("(){}[],;:", c)) {
        len = 1;
        type = TOKEN_DELIMITER;
    } else {
        // Unknown char
        type = TOKEN_ERROR;
    }

    (*cursor) += len;
    (*col) += len;

    char *lexeme = malloc(len + 1);
    strncpy(lexeme, start, len);
    lexeme[len] = '\0';

    Token token;
    token.line = *line;
    token.col = start_col;
    token.lexeme = lexeme;
    token.type = type;

    if (type == TOKEN_ERROR) {
        fprintf(stderr, "Error: Unexpected character '%c' at line %d, col %d\n", c, *line, start_col);
    }

    return token;
}


TokenList tokenize(const char *source) {
    TokenList list;
    init_token_list(&list);

    const char *cursor = source;
    int line = 1;
    int col = 1;

    while (*cursor != '\0') {
        skip_whitespace(&cursor, &line, &col);
        if (*cursor == '\0') break;

        // Check for comments
        if (skip_comment(&cursor, &line, &col)) {
            continue;
        }

        // Re-check EOF after comment skip
        if (*cursor == '\0') break;

        Token token;

        if (isalpha(*cursor) || *cursor == '_') {
            token = read_identifier_or_keyword(&cursor, &line, &col);
        } else if (isdigit(*cursor)) {
            token = read_number(&cursor, &line, &col);
        } else if (*cursor == '"') {
            token = read_string(&cursor, &line, &col);
        } else {
            token = read_operator_or_delimiter(&cursor, &line, &col);
        }

        add_token(&list, token);
    }

    return list;
}
