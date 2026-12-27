#pragma once
#include <vector>
namespace mazelab {
// 每轮固定一个末项，无交换时提前结束。
template<class T,class Less>
void bubbleSort(std::vector<T>& rows,Less less) {
    for (auto end=rows.size();end>1;--end) {
        bool changed=false;
        for (std::size_t i=1;i<end;++i)
            if (less(rows[i],rows[i-1])) {
                std::swap(rows[i],rows[i-1]);
                changed=true;
            }
        if (!changed) break;
    }
}
}
