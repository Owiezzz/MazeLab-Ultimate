#pragma once
#include <vector>
namespace mazelab {
// 按原顺序返回全部匹配项，保留相同指标的不同记录。
template<class T, class Predicate>
std::vector<T> sequentialSearch(const std::vector<T>& rows, Predicate match) {
    std::vector<T> found;
    for (const auto& row : rows)
        if (match(row)) found.push_back(row);
    return found;
}
}
