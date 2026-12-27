#include "experiment/bubble.hpp"
#include "../structures/check.hpp"
int main() {
    std::vector<int> data;
    for (int i=0;i<1000;++i) data.push_back(i*7%10);
    mazelab::bubbleSort(data,[](int a,int b){return a>b;});
    for (int i=0;i<1000;++i) CHECK(data[i]==9-i/100);
}
