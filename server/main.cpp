#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

#include "./net/server.h"

static constexpr int EXPECTED_ARGUMENTS = 2;
static constexpr int IDX_PROGRAM = 0;
static constexpr int IDX_SERVICE = 1;

int main(const int argc, const char* argv[]) try {

    if (argc != EXPECTED_ARGUMENTS) {
        std::cerr << "Bad program call"
                  << " " << argv[IDX_PROGRAM] << " "
                  << "<servicename>" << std::endl;
        return EXIT_FAILURE;
    }

    std::string servname(argv[IDX_SERVICE]);

    Server server(servname);
    server.run();

    return EXIT_SUCCESS;
} catch (const std::exception& e) {
    std::cerr << e.what() << std::endl;
    return EXIT_FAILURE;
} catch (...) {
    std::cerr << "unexpected error as ocurred!" << std::endl;
    return EXIT_FAILURE;
}
