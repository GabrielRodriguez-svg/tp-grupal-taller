#include "input.h"

#include <iostream>
#include <string>

Input::Input() {}

bool Input::get_line(std::string& line) { return static_cast<bool>(std::getline(std::cin, line)); }
