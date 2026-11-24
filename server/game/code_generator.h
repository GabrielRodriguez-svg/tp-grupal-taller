#ifndef __CODE_GENERATOR_H__
#define __CODE_GENERATOR_H__

#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "../../common/constants.h"

class CodeGenerator {
private:
    std::mt19937 gen = std::mt19937(std::random_device{}());
    std::unordered_set<std::string> used_codes;
    uint8_t code_length = 5;

public:
    CodeGenerator();

    // al guardar información del server, se guardar que codigos fueron usados
    explicit CodeGenerator(std::unordered_set<std::string>&& used_codes);

    std::string generate();

    bool is_valid(const std::string& code) const;

    // pre-condicion: el code debe ser válido (caracteres y longitud válidos)
    void release(const std::string& code);
};

#endif  // __CODE_GENERATOR_H__
