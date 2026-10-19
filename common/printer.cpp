#include "printer.h"

Printer::Printer() {}

void Printer::print_stdout(const std::string& line) { std::cout << line << std::endl; }

void Printer::print_stderr(const std::string& line) { std::cerr << line << std::endl; }
