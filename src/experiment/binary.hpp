#pragma once
#include <vector>
namespace mazelab {
// 输入按编号升序，区间左闭右开。
template<class T>
const T* binarySearch(const std::vector<T>& rows, long long id) {
    std::size_t lo=0, hi=rows.size();
    while (lo<hi) {
        auto mid=lo+(hi-lo)/2;
        if (rows[mid].id < id) lo=mid+1;
        else hi=mid;
    }
    if (lo<rows.size() && rows[lo].id==id) return &rows[lo];
    return nullptr;
}
}
