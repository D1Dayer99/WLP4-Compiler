#include <iostream>
#include <string>
#include <cctype>
#include <map>

enum class TokenKind {
    ID, NUM,
    LPAREN, RPAREN, LBRACE, RBRACE,
    RETURN, IF, ELSE, WHILE,
    PRINTLN, PUTCHAR, GETCHAR, WAIN,
    BECOMES, INT, EQ, NE, LT, GT, LE, GE,
    PLUS, MINUS, STAR, SLASH, PCT,
    COMMA, SEMI, NEW, DELETE, LBRACK, RBRACK, AMP, NULL_TOK,
    END_OF_FILE, ERROR
};

const std::string tokenKindToString(TokenKind kind) {
    switch (kind) {
        case TokenKind::ID: return "ID";
        case TokenKind::NUM: return "NUM";
        case TokenKind::LPAREN: return "LPAREN";
        case TokenKind::RPAREN: return "RPAREN";
        case TokenKind::LBRACE: return "LBRACE";
        case TokenKind::RBRACE: return "RBRACE";
        case TokenKind::RETURN: return "RETURN";
        case TokenKind::IF: return "IF";
        case TokenKind::ELSE: return "ELSE";
        case TokenKind::WHILE: return "WHILE";
        case TokenKind::PRINTLN: return "PRINTLN";
        case TokenKind::PUTCHAR: return "PUTCHAR";
        case TokenKind::GETCHAR: return "GETCHAR";
        case TokenKind::WAIN: return "WAIN";
        case TokenKind::BECOMES: return "BECOMES";
        case TokenKind::INT: return "INT";
        case TokenKind::EQ: return "EQ";
        case TokenKind::NE: return "NE";
        case TokenKind::LT: return "LT";
        case TokenKind::GT: return "GT";
        case TokenKind::LE: return "LE";
        case TokenKind::GE: return "GE";
        case TokenKind::PLUS: return "PLUS";
        case TokenKind::MINUS: return "MINUS";
        case TokenKind::STAR: return "STAR";
        case TokenKind::SLASH: return "SLASH";
        case TokenKind::PCT: return "PCT";
        case TokenKind::COMMA: return "COMMA";
        case TokenKind::SEMI: return "SEMI";
        case TokenKind::NEW: return "NEW";
        case TokenKind::DELETE: return "DELETE";
        case TokenKind::LBRACK: return "LBRACK";
        case TokenKind::RBRACK: return "RBRACK";
        case TokenKind::AMP: return "AMP";
        case TokenKind::NULL_TOK: return "NULL";
        case TokenKind::END_OF_FILE: return "END_OF_FILE";
        case TokenKind::ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

class Scanner {
private:
    const std::string input;
    size_t pos;

    char peek(size_t offset = 0) const {
        // peak ahead offset characters from curr pos
        size_t p = pos + offset;
        return (p < input.size() ? input[p] : '\0');
    }

    void skipWhitespaceAndComments() {
        while (pos < input.size()) {
            if (std::isspace(peek())) {
                pos++;
            } else if (peek() == '/' && peek(1) == '/') {
                pos += 2;
                while (pos < input.size() && peek() != '\n') {
                    pos++;
                }
            } else {
                break; // stop at first non-whitespace, non-comment character
            }
        }
    }

public:
    Scanner(const std::string &input) : input(input), pos(0) {}
    std::pair<TokenKind, std::string> nextToken();
};

std::pair<TokenKind, std::string> Scanner::nextToken() {
    skipWhitespaceAndComments();
    if (pos >= input.size()) {
        return {TokenKind::END_OF_FILE, ""};
    }

    char c = peek();

    // ID or Keyword
    if (std::isalpha(c)) {
        size_t start = pos;
        pos++;
        while (std::isalnum(peek())) {
            pos++;
        }
        std::string lex = input.substr(start, pos - start);

        const std::map<std::string, TokenKind> keywords = {
            {"int", TokenKind::INT},
            {"wain", TokenKind::WAIN},
            {"return", TokenKind::RETURN},
            {"if", TokenKind::IF},
            {"else", TokenKind::ELSE},
            {"while", TokenKind::WHILE},
            {"println", TokenKind::PRINTLN},
            {"putchar", TokenKind::PUTCHAR},
            {"getchar", TokenKind::GETCHAR},
            {"new", TokenKind::NEW},
            {"delete", TokenKind::DELETE},
            {"NULL", TokenKind::NULL_TOK}
        };
        auto it = keywords.find(lex);
        if (it != keywords.end()) {
            return {it->second, lex};
        } else {
            return {TokenKind::ID, lex};
        }
    }

    // Number
    if (std::isdigit(c)) {
        if (c == '0' && std::isdigit(peek(1))) {
            pos++;
            return {TokenKind::NUM, "0"}; // leading zero case
        }
        size_t start = pos;
        pos++;
        while (std::isdigit(peek())) {
            pos++;
        }
        std::string lex = input.substr(start, pos - start);

        long long val = std::stoll(lex);
        if (val > 2147483647 || val < -2147483648) {
            std::cerr << "ERROR: Numeric literal out of range" << std::endl;
            std::exit(1);
        }
        return {TokenKind::NUM, lex};
    }

    // Two-char Binary Operators
    if (c == '=' && peek(1) == '=') {
        pos += 2;
        return {TokenKind::EQ, "=="};
    }
    if (c == '!' && peek(1) == '=') {
        pos += 2;
        return {TokenKind::NE, "!="};
    }
    if (c == '<' && peek(1) == '=') {
        pos += 2;
        return {TokenKind::LE, "<="};
    }
    if (c == '>' && peek(1) == '=') {
        pos += 2;
        return {TokenKind::GE, ">="};
    }

    // One-char tokens
    switch (c) {
        case '=': pos++; return {TokenKind::BECOMES, "="};
        case '<': pos++; return {TokenKind::LT, "<"};
        case '>': pos++; return {TokenKind::GT, ">"};
        case '+': pos++; return {TokenKind::PLUS, "+"};
        case '-': pos++; return {TokenKind::MINUS, "-"};
        case '*': pos++; return {TokenKind::STAR, "*"};
        case '/': pos++; return {TokenKind::SLASH, "/"};
        case '%': pos++; return {TokenKind::PCT, "%"};
        case '(': pos++; return {TokenKind::LPAREN, "("};
        case ')': pos++; return {TokenKind::RPAREN, ")"};
        case '{': pos++; return {TokenKind::LBRACE, "{"};
        case '}': pos++; return {TokenKind::RBRACE, "}"};
        case '[': pos++; return {TokenKind::LBRACK, "["};
        case ']': pos++; return {TokenKind::RBRACK, "]"};
        case ',': pos++; return {TokenKind::COMMA, ","};
        case ';': pos++; return {TokenKind::SEMI, ";"};
        case '&': pos++; return {TokenKind::AMP, "&"};
        default:
            return {TokenKind::ERROR, std::string(1, c)};
    }
}

int main() {
    std::string input;
    char ch;
    while (std::cin.get(ch)) {
        input += ch;
    }

    Scanner scanner(input);
    while (true) {
        auto p = scanner.nextToken();
        TokenKind kind = p.first;
        std::string lexeme = p.second;
        if (kind == TokenKind::END_OF_FILE) {
            break;
        }
        std::cout << tokenKindToString(kind) << " " << lexeme << std::endl;
        if (kind == TokenKind::ERROR) {
            std::cerr << "ERROR: Lexer error" << std::endl;
            return 1;
        }
    }
}

