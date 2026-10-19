#ifndef __PRINTER_H__
#define __PRINTER_H__

#include <iostream>
#include <string>

class Printer {
public:
    Printer();

    void print_stdout(const std::string& line);

    void print_stderr(const std::string& line);

    Printer(const Printer&) = delete;
    Printer& operator=(const Printer&) = delete;

    Printer(Printer&&) = default;
    Printer& operator=(Printer&&) = default;

    ~Printer() = default;
};

#endif  // __PRINTER_H__
