#include <iostream>

int main() {
#ifdef __EMSCRIPTEN__
    std::cout << "Hello from KF Chess, running as WebAssembly!\n";
#else
    std::cout << "Hello from KF Chess, running natively!\n";
#endif
    return 0;
}
