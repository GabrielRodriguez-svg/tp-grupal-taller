#include "code_generator.h"

CodeGenerator::CodeGenerator() {}

CodeGenerator::CodeGenerator(std::unordered_set<std::string>&& used_codes):
        used_codes(std::move(used_codes)) {}

std::string CodeGenerator::generate() {
    std::uniform_int_distribution<size_t> dist(0, ALPHABET.size() - 1);

    std::string code;
    code.resize(code_length);

    for (int i = 0; i < code_length; i++) {
        code[i] += ALPHABET[dist(gen)];
    }

    return code;
}

bool CodeGenerator::is_valid(const std::string& code) const {
    if (code.size() != code_length) {
        return false;
    }

    for (int i = 0; i < code_length; i++) {

        auto actual_char = code[i];
        if (ALPHABET.find(actual_char) == std::string::npos) {
            return false;
        }
    }

    return true;
}
