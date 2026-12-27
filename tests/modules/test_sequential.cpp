#include "experiment/sequential.hpp"
#include "../structures/check.hpp"
int main() {
    auto result = mazelab::sequentialSearch<int>({4,2,4,1},[](int n){return n > 1;});
    CHECK(result == std::vector<int>({4,2,4}));
}
