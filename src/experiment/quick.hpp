#pragma once
#include <vector>
namespace mazelab {
// 三路划分跳过重复键，递归短区间以限制栈深。
template<class T,class Less>
void quickSort(std::vector<T>& rows,Less less) {
    auto range = [&](auto& self,std::size_t begin,std::size_t end) -> void {
        while (end-begin>1) {
            auto pivot=rows[begin+(end-begin)/2];
            auto left=begin,right=end,i=begin;
            while (i<right) {
                if (less(rows[i],pivot)) std::swap(rows[left++],rows[i++]);
                else if (less(pivot,rows[i])) std::swap(rows[i],rows[--right]);
                else ++i;
            }
            if (left-begin<end-right) {
                self(self,begin,left);
                begin=right;
            } else {
                self(self,right,end);
                end=left;
            }
        }
    };
    range(range,0,rows.size());
}
}
