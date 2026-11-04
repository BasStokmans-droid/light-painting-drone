#include <iostream>

#include "lpd/version.hpp"

int main() {
    std::cout << "Light Painting Drone simulator v" << lpd::version() << '\n';
    return 0;
}
