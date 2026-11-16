#include <cstdlib>
#include <exception>
#include <iostream>

#include "client.h"

int main(int argc, char* argv[]) {
    try {
        Client client;
        return client.run(argc, argv);
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    } catch (...) {
        std::cerr << "Unexpected error has occurred!" << std::endl;
        return EXIT_FAILURE;
    }
}
