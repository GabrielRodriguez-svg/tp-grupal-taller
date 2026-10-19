#include "input.h"

Input::Input() {}

bool Input::get_line(std::string& line) { return static_cast<bool>(std::getline(std::cin, line)); }
