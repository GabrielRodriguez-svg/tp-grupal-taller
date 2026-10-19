
#include <cstdlib>
#include <exception>
#include <iostream>

#include "app.h"

int main() try {

    App app;
    app.run();

    return EXIT_SUCCESS;
} catch (const std::exception& e) {
    std::cerr << e.what() << std::endl;
    return EXIT_FAILURE;
} catch (...) {
    std::cerr << "unexpected error as ocurred!" << std::endl;
    return EXIT_FAILURE;
}
