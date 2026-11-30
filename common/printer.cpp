#include "printer.h"

#include <iostream>
#include <ostream>
#include <string>

Printer::Printer() {}

void Printer::stdout(const std::string& line) { std::cout << line << std::endl; }

void Printer::stderr(const std::string& line) { std::cerr << line << std::endl; }
