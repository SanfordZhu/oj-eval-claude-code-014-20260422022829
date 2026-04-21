#include <iostream>
#include <type_traits>
int main() {
    std::cout << "sizeof(__int128): " << sizeof(__int128) << std::endl;
    std::cout << "Is integral: " << std::is_integral<__int128>::value << std::endl;
    return 0;
}
