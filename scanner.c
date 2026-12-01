#include "common.h"
#include "scanner.h"

// You know it's not AI because AI would never write a scanner this garbage /j
typedef struct {
    const char* start; // Points to start of current lexeme
    const char* current; 
    int line; // For reporting errors n stuff
} Scanner;

Scanner scanner;

void initScanner(const char* source) { // const so we can only read and don't do weird stuff
    scanner.start = source;
    scanner.current = source;
}

// Moves onto the next character and returns the current one
static char advance() {
    scanner.current++;
    // printf("we advanced\n");
    return scanner.current[-1];
}

// Shows the next character without advancing
static char peek() {
    return *scanner.current;
}

static Token makeToken(TokenType type) {
    Token token;
    token.type = type;
    token.start = scanner.current;
    token.length = scanner.current - token.start;
    printf("token namde\n");

    advance();

    // Advance past closing quote in string tokens
    if (type == TOKEN_STRING) {
        advance();
    }

    // Advance to the end of line on comments
    if (type == TOKEN_REM) {
        while (peek() != '\n') advance();
    }

    return token;
}

// Tells us if a char is whitespace or not
static bool isWhitespace(char car) {
    return car == ' ' || car == '\t' || 
           car == '\r';
}

// Scans a string literal and returns its token. Should be called in the " case.
static Token string() {

    // NOTE some chars at the end of strings disappear 
    // Consume the opening quote
    advance();

    // Make sure the quote isn't a part of the lexeme
    scanner.start = scanner.current;

    // Consume characters until we hit the closing quote
    while (peek() != '"') {
        advance();
    }

    // We don't advance past the closing quote here because we don't want it to be part of the lexeme

    // mahybe add support for escape sequences later
    return makeToken(TOKEN_STRING);
}

// Returns true if the keyword is found and it doesn't continue, returns false 
static bool findKeyword(const char* lexeme, int len) {
    // Advance from the character we switched on
    advance();

    // iterate thru char* to see if it matches. if it continues, it an identifier
    for (int i = 1; i < len; i++) {
        if (peek() == lexeme[i]) {
            advance();
        } else {
            // Move the pointer back to the start of the lexeme if we didn't match the right keyword
            scanner.current -= i;
            return false;
        }
    }

    // Whitespace signifies the end of this token, so it doesn't continue and it is what we think it is
    if (isWhitespace(peek()) || peek() == '\0' || peek() == '\n') { // 2nd condition ensures token at the end of a file isnt mistakenly marked as an identifier
        return true;
    }

    // Means its an identifier
    return false;

    // how to return right token?
       // return true or false and then 
        // if true return the right token in scan()  
        // if false move onto next keyword check or return TOKEN_IDENTIFIER in scan()
}

// Newlines are NOT whitespace in BASIC. Newlines end statements in BASIC.
static void skipWhitespace() {
    while (isWhitespace(peek())) {
        advance();
    }
}

static bool isAlpha(char car) {
    printf("Run isAlpha\n");
    return (car >= 'a' && car <= 'z') ||
           (car >= 'A' && car <= 'Z') ||
           car == '_';
}

static bool isDigit(char car) {
    return car >= '0' && car <= '9';
}

// Used to scan a number token
static Token number() {
    while (isDigit(peek())) advance();

    if (peek() == '.') {
        advance();

        while (isDigit(peek())) advance();
    }

    // Go back to the last character of the number, so we don't accidentally capture the character after the last character.
    scanner.current--;

    return makeToken(TOKEN_NUMBER);
}

static Token identifier() {
    printf("start identifier\n");
    while (isAlpha(peek()) || isDigit(peek())) { // I think that's everything BASIC identifiers can have? Maybe @?
        advance();
    }

    // Go back to the last character of the identifier, so we don't accidentally capture the character after the last character.
    scanner.current--;

    printf("end identifier\n");
    return makeToken(TOKEN_IDENTIFIER);
}

Token scan() { 
    printf("scan started\n");
    skipWhitespace();
    printf("whitespace skipped\n");

    // Set the start of the scanner to the start of the next lexeme. Should be done after we skipWhitespace so we don't include whitespace in our lexeme.
    scanner.start = scanner.current;
    printf("start = current\n");

    // if (isAlpha(peek())) return matchKeyword(); // Identifiers can't start with numbers in BASIC
    if (isDigit(peek())) return number();
    switch (peek()) {
        // Keywords/identifiers first!
        case 'D': {
            if (findKeyword("DEF", 3)) { return makeToken(TOKEN_DEF); }

            return identifier();
        }
        case 'E': {
            if (findKeyword("END", 3)) { return makeToken(TOKEN_END); }

            return identifier();
        }
        case 'F': {
            if (findKeyword("FOR", 3)) { return makeToken(TOKEN_FOR); }

            return identifier();
        }
        case 'G': {
            if (findKeyword("GOTO", 4)) { return makeToken(TOKEN_GOTO); }

            return identifier();
        }
        case 'I': {
            if (findKeyword("IF", 2)) { return makeToken(TOKEN_IF); }
            
            return identifier();
        }
        case 'L': {
            if (findKeyword("LET", 3)) { return makeToken(TOKEN_LET); }

            return identifier();
        }
        case 'N': {
            if (findKeyword("NEXT", 4)) { return makeToken(TOKEN_NEXT); }
        
            return identifier();
        }
        case 'P': {
            if (findKeyword("PRINT", 5)) { return makeToken(TOKEN_PRINT); }

            return identifier();
        }
        case 'T': {
            if (findKeyword("THEN", 4)) { return makeToken(TOKEN_THEN); }

            identifier();
            return makeToken(TOKEN_THEN);
        }
        case 'R': {
            if (findKeyword("RETURN", 6)) { return makeToken(TOKEN_RETURN); }

            if (findKeyword("REM", 3)) { return makeToken(TOKEN_REM); }

            return identifier();
        }

        // Literals
        case '"': return string();

        // Operators and brackets
        case '<': {
            // Using findKeyword for non-keywords... genius.
            if (findKeyword("<=", 2)) { return makeToken(TOKEN_LESS_EQUALS); }
            
            return makeToken(TOKEN_LESS);
        }
        case '>': {
            if (findKeyword(">=", 2)) { return makeToken(TOKEN_GREATER_EQUALS); }

            return makeToken(TOKEN_GREATER);
        }
        case '=': return makeToken(TOKEN_EQUALS);
        case '+': return makeToken(TOKEN_PLUS);
        case '-': return makeToken(TOKEN_MINUS);
        case '*': return makeToken(TOKEN_STAR);
        case '/': return makeToken(TOKEN_SLASH);
        case '^': return makeToken(TOKEN_CARET);
        case '(': return makeToken(TOKEN_LEFT_PAREN); 
        case ')': return makeToken(TOKEN_RIGHT_PAREN);
        case ';': return makeToken(TOKEN_SEMICOLON);

        // Fun stuff
        case '\n': return makeToken(TOKEN_NEWLINE);
        case '\0': return makeToken(TOKEN_EOF);
        
        // Other identifiers
        default: {
            if (isAlpha(peek())) {
                return identifier();
            }
        }
    }
}