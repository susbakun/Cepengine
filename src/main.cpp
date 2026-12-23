#include "engine.hpp"

#include <iostream>

int main() {
  try {
    Engine engine;
    engine.run();
  } catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return EXIT_FAILURE;
  }
}
