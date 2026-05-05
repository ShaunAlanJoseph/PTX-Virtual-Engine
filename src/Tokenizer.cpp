#include "Tokenizer.hpp"

#include <cctype>
#include <cstddef>
#include <iostream>

const char *token_type_name(Token_Type type) {
  return TOKEN_TYPE_NAMES[static_cast<size_t>(type)];
}

std::string_view Tokenizer::view(size_t start, size_t length) {
  return std::string_view(src.data() + start, length);
}

std::string_view Tokenizer::sfx(size_t start) {
  return view(start, pos - start);
}

char Tokenizer::peek(size_t offset) {
  if (pos + offset >= src.size())
    return '\0';
  return src[pos + offset];
}

void Tokenizer::advance(size_t count) { pos += count; }

Token Tokenizer::retreat_and_error(size_t start) {
  pos = start;
  return ERROR_TOKEN;
}

void Tokenizer::skip_whitespace_and_comments() {
  while (pos < src.size()) {
    char c = peek();
    if (std::isspace(c)) {
      advance();
    } else if (c == '/' && peek(1) == '/') {
      while (peek() != '\n' && peek() != '\0')
        advance();
    } else {
      break;
    }
  }
}

Token Tokenizer::next_string() {
  size_t start = pos;
  if (peek() != '"')
    return retreat_and_error(start);
  advance();
  while (peek() != '"' && peek() != '\0')
    advance();
  if (peek() != '"')
    return retreat_and_error(start);
  advance();
  return {Token_Type::STRING, sfx(start)};
}

Token Tokenizer::next_register_count() {
  size_t start = pos;
  if (peek() != '<')
    return retreat_and_error(start);
  advance();
  if (!std::isdigit(peek()))
    return retreat_and_error(start);
  do {
    advance();
  } while (std::isdigit(peek()));
  if (peek() != '>')
    return retreat_and_error(start);
  advance();
  return {Token_Type::REGISTER_COUNT, sfx(start)};
}

Token Tokenizer::next_float32() {
  size_t start = pos;
  if (peek() != '0' || peek(1) != 'f' && peek(1) != 'F')
    return retreat_and_error(start);
  advance(2);
  for (size_t i = 0; i < 8; ++i) {
    char c = peek(i);
    if (!std::isxdigit(c))
      return retreat_and_error(start);
  }
  advance(8);
  return {Token_Type::FLOAT32, sfx(start)};
}

Token Tokenizer::next_float64() {
  size_t start = pos;
  if (peek() != '0' || peek(1) != 'd' && peek(1) != 'D')
    return retreat_and_error(start);
  advance(2);
  for (size_t i = 0; i < 16; ++i) {
    char c = peek(i);
    if (!std::isxdigit(c))
      return retreat_and_error(start);
  }
  advance(8);
  return {Token_Type::FLOAT32, sfx(start)};
}

Token Tokenizer::next_hexadecimal() {
  size_t start = pos;
  if (peek() != '0' || peek(1) != 'x' && peek(1) != 'X')
    return retreat_and_error(start);
  advance(2);
  if (!std::isxdigit(peek()))
    return retreat_and_error(start);
  do {
    advance();
  } while (std::isxdigit(peek()));
  if (peek() == 'U')
    advance();
  return {Token_Type::HEXADECIMAL, sfx(start)};
}

Token Tokenizer::next_octal() {
  size_t start = pos;
  if (peek() != '0')
    return retreat_and_error(start);
  advance();
  if (peek() < '0' || peek() > '7')
    return retreat_and_error(start);
  do {
    advance();
  } while (peek() >= '0' && peek() <= '7');
  if (peek() == 'U')
    advance();
  return {Token_Type::OCTAL, sfx(start)};
}

Token Tokenizer::next_binary() {
  size_t start = pos;
  if (peek() != '0' || peek(1) != 'b' && peek(1) != 'B')
    return retreat_and_error(start);
  advance(2);
  if (peek() != '0' && peek() != '1')
    return retreat_and_error(start);
  do {
    advance();
  } while (peek() == '0' || peek() == '1');
  if (peek() == 'U')
    advance();
  return {Token_Type::BINARY, sfx(start)};
}

Token Tokenizer::next_decimal() {
  size_t start = pos;
  if (!std::isdigit(peek()) || peek() == '0')
    return retreat_and_error(start);
  do {
    advance();
  } while (std::isdigit(peek()));
  if (peek() == 'U')
    advance();
  return {Token_Type::DECIMAL, sfx(start)};
}

Token Tokenizer::next_version() {
  size_t start = pos;
  if (peek() != '.' || peek(1) != 'v' || peek(2) != 'e' || peek(3) != 'r' ||
      peek(4) != 's' || peek(5) != 'i' || peek(6) != 'o' || peek(7) != 'n')
    return retreat_and_error(start);
  advance(8);
  while (std::isspace(peek()))
    advance();
  if (!std::isdigit(peek()))
    return retreat_and_error(start);
  do {
    advance();
  } while (std::isdigit(peek()));
  if (peek() != '.')
    return retreat_and_error(start);
  advance();
  if (!std::isdigit(peek()))
    return retreat_and_error(start);
  do {
    advance();
  } while (std::isdigit(peek()));
  return {Token_Type::DIR_VERSION, sfx(start)};
}

Tokenizer::Tokenizer(const std::string &source) : src(source), pos(0) {}

Token Tokenizer::next_token() {
  skip_whitespace_and_comments();
  if (pos >= src.size())
    return {Token_Type::END_OF_FILE, ""};

  char c = peek();
  size_t start = pos;

  // punctuation
  switch (c) {
  case ',':
    advance();
    return {Token_Type::COMMA, sfx(start)};
  case ';':
    advance();
    return {Token_Type::SEMICOLON, sfx(start)};
  case ':':
    advance();
    return {Token_Type::COLON, sfx(start)};
  case '{':
    advance();
    return {Token_Type::LEFT_BRACE, sfx(start)};
  case '}':
    advance();
    return {Token_Type::RIGHT_BRACE, sfx(start)};
  case '(':
    advance();
    return {Token_Type::LEFT_PAREN, sfx(start)};
  case ')':
    advance();
    return {Token_Type::RIGHT_PAREN, sfx(start)};
  case '[':
    advance();
    return {Token_Type::LEFT_BRACKET, sfx(start)};
  case ']':
    advance();
    return {Token_Type::RIGHT_BRACKET, sfx(start)};
  case '@':
    advance();
    return {Token_Type::AT, sfx(start)};
  case '!':
    advance();
    return {Token_Type::BANG, sfx(start)};
  case '"':
    return next_string();
  case '<':
    return next_register_count();
  }

  // float
  if (c == '0' && (peek(1) == 'f' || peek(1) == 'F'))
    return next_float32();
  if (c == '0' && (peek(1) == 'd' || peek(1) == 'D'))
    return next_float64();

  // integer
  if (c == '0' && (peek(1) == 'x' || peek(1) == 'X'))
    return next_hexadecimal();
  if (c == '0' && (peek(1) == 'b' || peek(1) == 'B'))
    return next_binary();
  if (c == '0')
    return next_octal();
  if (std::isdigit(c))
    return next_decimal();

  // version
  if (peek() == '.' && peek(1) == 'v' && peek(2) == 'e' && peek(3) == 'r' &&
      peek(4) == 's' && peek(5) == 'i' && peek(6) == 'o' && peek(7) == 'n')
    return next_version();

  // identifier or directive or instruction
  if (std::isalpha(c) || c == '_' || c == '.' || c == '%' || c == '$') {
    advance();
    while (std::isalnum(peek()) || peek() == '_' || peek() == '$')
      advance();
    std::string_view raw = sfx(start);

    auto it = KEYWORDS.find(raw);
    if (it != KEYWORDS.end())
      return {it->second, raw};

    return {Token_Type::IDENTIFIER, raw};
  }

  return retreat_and_error(start);
}

std::vector<Token> Tokenizer::tokenize() {
  std::vector<Token> tokens;

  bool error = false;

  while (true) {
    Token token = next_token();
    if (token.type == Token_Type::END_OF_FILE)
      break;
    if (token.type == Token_Type::ERROR) {
      error = true;
      break;
    }
    tokens.push_back(token);
  }

  for (Token &token : tokens)
    std::cout << token_type_name(token.type) << ": " << token.raw << std::endl;

  if (error) {
    size_t start = pos;
    while (peek() != '\0')
      advance();
    std::cerr << "Error: Invalid token: " << sfx(start) << std::endl;
    return {};
  }

  return tokens;
}
