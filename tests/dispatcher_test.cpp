#include <sstream>
#include <string>
#include <vector>

#include "dispatcher.hpp"
#include "test_framework.hpp"

using std::string;
using std::vector;

namespace {

const string EMPTY_DISK = "10\n0\n";
const string NO_REFERENCES = "";

string run_simulation(const string& processes, const string& file_system,
                      const string& reference_strings) {
  std::istringstream processes_input(processes);
  std::istringstream file_system_input(file_system);
  std::istringstream reference_strings_input(reference_strings);

  SimulationInput input;
  input.processes = parse_processes(processes_input);
  input.file_system = parse_file_system(file_system_input);
  input.reference_strings = parse_reference_strings(reference_strings_input);

  std::ostringstream output;
  Dispatcher(input, output).run();
  return output.str();
}

bool contains(const string& text, const string& fragment) {
  return text.find(fragment) != string::npos;
}

// The pid of each executed instruction, in order: "0 1 1 0" means P0, P1, P1, P0.
string execution_order(const string& output) {
  string order;
  std::istringstream lines(output);
  string line;
  while (std::getline(lines, line)) {
    const std::size_t marker = line.find(" instruction ");
    if (line.empty() || line[0] != 'P' || marker == string::npos) {
      continue;
    }
    if (!order.empty()) {
      order += " ";
    }
    order += line.substr(1, marker - 1);
  }
  return order;
}

const string SPEC_EXAMPLE_OUTPUT = R"(dispatcher =>
    PID: 0
    frames: 4
    priority: 0
    time: 3
    printers: 0
    scanners: 0
    modems: 0
    drives: 0

process 0 =>
P0 STARTED
P0 instruction 1
P0 instruction 2
P0 instruction 3
P0 return SIGINT

dispatcher =>
    PID: 1
    frames: 8
    priority: 0
    time: 2
    printers: 0
    scanners: 0
    modems: 0
    drives: 0

process 1 =>
P1 STARTED
P1 instruction 1
P1 instruction 2
P1 return SIGINT

Sistema de arquivos =>
Operação 1 => Falha
O processo 0 não pode criar o arquivo A (falta de espaço).

Operação 2 => Sucesso
O processo 0 deletou o arquivo X.

Operação 3 => Falha
O processo 2 não existe.

Operação 4 => Sucesso
O processo 0 criou o arquivo D (blocos 0, 1 e 2).

Operação 5 => Sucesso
O processo 1 criou o arquivo E (blocos 8 e 9).

Mapa de ocupação do disco:
D D D Y 0 Z Z Z E E

Número de Faltas de Páginas por processo:
P0 = 7 faltas de páginas
P1 = 15 faltas de páginas
)";

}  // namespace

// Differs from the output printed in the spec only in operation 5, where the spec contradicts
// its own input (see docs/decisoes.md, O02).
TEST(spec_example_produces_the_expected_output) {
  const string output = run_simulation(
      "2, 0, 3, 4, 0, 0, 0, 0\n"
      "8, 0, 2, 8, 0, 0, 0, 0\n",
      "10\n3\nX, 0, 2\nY, 3, 1\nZ, 5, 3\n"
      "0, 0, A, 5\n0, 1, X\n2, 0, B, 2\n0, 0, D, 3\n1, 0, E, 2\n",
      "1,2,3,4,1,2,5,1,2,3,4,5\n"
      "7,0,1,2,0,3,0,4,2,3,0,3,1,0,2,8,9,10,11,12,9,7,8,3,0,1,15\n");
  CHECK_EQ(output, SPEC_EXAMPLE_OUTPUT);
}

TEST(user_processes_alternate_after_each_quantum) {
  const string output = run_simulation(
      "0, 1, 2, 1, 0, 0, 0, 0\n"
      "0, 1, 2, 1, 0, 0, 0, 0\n",
      EMPTY_DISK, NO_REFERENCES);
  CHECK_EQ(execution_order(output), string("0 1 0 1"));
}

TEST(preempted_process_gets_a_new_header_but_starts_only_once) {
  const string output = run_simulation(
      "0, 1, 2, 1, 0, 0, 0, 0\n"
      "0, 1, 2, 1, 0, 0, 0, 0\n",
      EMPTY_DISK, NO_REFERENCES);
  CHECK(contains(output, "process 0 =>\nP0 STARTED\nP0 instruction 1\n\n"));
  CHECK(contains(output, "process 0 =>\nP0 instruction 2\nP0 return SIGINT\n"));
}

TEST(real_time_arrival_takes_the_cpu_and_keeps_it_until_done) {
  const string output = run_simulation(
      "0, 1, 3, 1, 0, 0, 0, 0\n"
      "1, 0, 2, 1, 0, 0, 0, 0\n",
      EMPTY_DISK, NO_REFERENCES);
  CHECK_EQ(execution_order(output), string("0 1 1 0 0"));
}

TEST(higher_priority_user_process_runs_first) {
  const string output = run_simulation(
      "0, 3, 1, 1, 0, 0, 0, 0\n"
      "0, 1, 1, 1, 0, 0, 0, 0\n",
      EMPTY_DISK, NO_REFERENCES);
  CHECK_EQ(execution_order(output), string("1 0"));
}

TEST(process_waits_for_a_busy_device) {
  // Both need printer 1, so P1 is admitted only after P0 finishes instead of alternating.
  const string output = run_simulation(
      "0, 1, 2, 1, 1, 0, 0, 0\n"
      "0, 1, 1, 1, 1, 0, 0, 0\n",
      EMPTY_DISK, NO_REFERENCES);
  CHECK_EQ(execution_order(output), string("0 0 1"));
}

TEST(processes_using_different_printers_do_not_wait) {
  const string output = run_simulation(
      "0, 1, 2, 1, 1, 0, 0, 0\n"
      "0, 1, 1, 1, 2, 0, 0, 0\n",
      EMPTY_DISK, NO_REFERENCES);
  CHECK_EQ(execution_order(output), string("0 1 0"));
}

TEST(process_waits_for_memory_frames) {
  // 8 + 8 frames exceed the 12 user frames.
  const string output = run_simulation(
      "0, 1, 2, 8, 0, 0, 0, 0\n"
      "0, 1, 1, 8, 0, 0, 0, 0\n",
      EMPTY_DISK, NO_REFERENCES);
  CHECK_EQ(execution_order(output), string("0 0 1"));
}

TEST(waiting_process_does_not_block_a_later_one_that_fits) {
  // P1 waits for P0's frames, but P2 is real-time and uses the other partition.
  const string output = run_simulation(
      "0, 1, 2, 8, 0, 0, 0, 0\n"
      "0, 1, 1, 8, 0, 0, 0, 0\n"
      "0, 0, 1, 8, 0, 0, 0, 0\n",
      EMPTY_DISK, NO_REFERENCES);
  CHECK_EQ(execution_order(output), string("2 0 0 1"));
}

TEST(process_that_can_never_fit_in_memory_is_rejected) {
  const string output = run_simulation(
      "0, 0, 1, 9, 0, 0, 0, 0\n"
      "0, 1, 1, 13, 0, 0, 0, 0\n"
      "0, 1, 1, 1, 0, 0, 0, 0\n",
      "10\n0\n0, 0, A, 2\n", NO_REFERENCES);

  CHECK(contains(output, "P0 rejected"));
  CHECK(contains(output, "P1 rejected"));
  CHECK_EQ(execution_order(output), string("2"));
  CHECK(contains(output, "O processo 0 foi rejeitado e não executou."));
  CHECK(!contains(output, "P0 = "));
  CHECK(contains(output, "P2 = 0 faltas de páginas"));
}

TEST(process_requesting_a_missing_device_is_rejected) {
  const string output = run_simulation("0, 1, 1, 1, 0, 2, 0, 0\n", EMPTY_DISK, NO_REFERENCES);
  CHECK(contains(output, "P0 rejected: it requests a device that does not exist"));
  CHECK_EQ(execution_order(output), string(""));
}

TEST(real_time_process_runs_even_if_it_lists_devices) {
  const string output = run_simulation(
      "0, 0, 2, 1, 1, 1, 1, 1\n"
      "0, 1, 1, 1, 1, 0, 0, 0\n",
      EMPTY_DISK, NO_REFERENCES);
  // P1 gets printer 1 right away because the real-time process holds no device.
  CHECK_EQ(execution_order(output), string("0 0 1"));
  CHECK(!contains(output, "rejected"));
}

TEST(page_faults_do_not_depend_on_scheduling) {
  const string output = run_simulation(
      "0, 1, 3, 4, 0, 0, 0, 0\n"
      "0, 1, 3, 4, 0, 0, 0, 0\n",
      EMPTY_DISK,
      "1,2,3,4,1,2,5,1,2,3,4,5\n"
      "1,2,3,4,1,2,5,1,2,3,4,5\n");
  CHECK(contains(output, "P0 = 7 faltas de páginas"));
  CHECK(contains(output, "P1 = 7 faltas de páginas"));
}

TEST(process_without_a_reference_string_has_no_faults) {
  const string output = run_simulation("0, 0, 1, 1, 0, 0, 0, 0\n", EMPTY_DISK, NO_REFERENCES);
  CHECK(contains(output, "P0 = 0 faltas de páginas"));
}

TEST(single_page_fault_is_written_in_the_singular) {
  const string output = run_simulation("0, 0, 1, 2, 0, 0, 0, 0\n", EMPTY_DISK, "1,2\n");
  CHECK(contains(output, "P0 = 1 falta de página\n"));
}

TEST(long_idle_gap_before_an_arrival_is_skipped) {
  const string output =
      run_simulation("2000000000, 0, 1, 1, 0, 0, 0, 0\n", EMPTY_DISK, NO_REFERENCES);
  CHECK_EQ(execution_order(output), string("0"));
}

TEST(user_process_cannot_delete_a_file_it_did_not_create) {
  const string output = run_simulation(
      "0, 1, 1, 1, 0, 0, 0, 0\n"
      "0, 1, 1, 1, 0, 0, 0, 0\n",
      "10\n1\nX, 0, 2\n"
      "0, 0, A, 1\n1, 1, A\n1, 1, X\n0, 1, A\n",
      NO_REFERENCES);

  CHECK(contains(output, "Operação 2 => Falha\n"
                         "O processo 1 não pode deletar o arquivo A porque não foi criado por ele."));
  CHECK(contains(output, "Operação 3 => Falha\n"));
  CHECK(contains(output, "Operação 4 => Sucesso\nO processo 0 deletou o arquivo A."));
  CHECK(contains(output, "X X 0 0 0 0 0 0 0 0\n"));
}

TEST(no_processes_still_prints_the_file_system_report) {
  const string output = run_simulation("", "3\n1\nX, 1, 1\n", NO_REFERENCES);
  CHECK(contains(output, "Sistema de arquivos =>\n"));
  CHECK(contains(output, "0 X 0\n"));
}

int main() {
  return test::run_all_tests();
}
