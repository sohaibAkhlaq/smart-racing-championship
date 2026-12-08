#include "screens/Application.hpp"
#include <iostream>

int main() {
    try {
        src::Application app;
        app.run();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal Error: " << ex.what() << std::endl;
        return 1;
    }
    return 0;
}
