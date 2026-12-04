#include <iostream>

namespace {

const int EXPECTED_ARGUMENT_COUNT = 4;  // program name + three input files

void print_usage(const char* program_name) {
  std::cerr << "Usage: " << program_name
            << " <processes.txt> <files.txt> <reference_strings.txt>\n";
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc != EXPECTED_ARGUMENT_COUNT) {
    print_usage(argv[0]);
    return 1;
  }

  return 0;
}
