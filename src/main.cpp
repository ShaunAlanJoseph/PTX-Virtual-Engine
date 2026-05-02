#include "Tokenizer.hpp"

#include <fstream>
#include <iostream>

int main(int argc, char *argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <filename>" << std::endl;
    return 1;
  }

  std::ifstream file(argv[1]);
  if (!file) {
    std::cerr << "Error: Could not open file: " << argv[1] << std::endl;
    return 1;
  }

  std::string src = std::string((std::istreambuf_iterator<char>(file)),
                                std::istreambuf_iterator<char>());

  Tokenizer tokenizer(src);
  tokenizer.tokenize();
  return 0;
}
