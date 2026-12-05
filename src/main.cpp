#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include "dispatcher.hpp"
#include "input_parser.hpp"

using std::string;

namespace {

const int EXPECTED_ARGUMENT_COUNT = 4;  // program name + three input files

void print_usage(const char* program_name) {
  std::cerr << "Usage: " << program_name
            << " <processes.txt> <files.txt> <reference_strings.txt>\n";
}

// Opens the file and runs the given parser on it, adding the file name to any error.
template <typename Parser>
auto parse_file(const string& path, Parser parse) {
  std::ifstream file(path);
  if (!file) {
    throw std::runtime_error("cannot open '" + path + "'");
  }
  try {
    return parse(file);
  } catch (const ParseError& error) {
    throw std::runtime_error(path + ": " + error.what());
  }
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc != EXPECTED_ARGUMENT_COUNT) {
    print_usage(argv[0]);
    return 1;
  }

  try {
    SimulationInput input;
    input.processes = parse_file(argv[1], parse_processes);
    input.file_system = parse_file(argv[2], parse_file_system);
    input.reference_strings = parse_file(argv[3], parse_reference_strings);

    Dispatcher(input, std::cout).run();
  } catch (const std::exception& error) {
    std::cerr << "Error: " << error.what() << "\n";
    return 1;
  }
  return 0;
}
