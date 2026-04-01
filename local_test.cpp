#include src.hpp
#include <iostream>

int usedBlocks = 0;
int usedSpace = 0;
int maxUsedSpace = 0;

int* getNewBlock(int n) {
    if (n <= 0) return nullptr;
    usedBlocks += n;
    return new int[n * 4096 / sizeof(int)];
}

void freeBlock(const int* block, int n) {
    if (block == nullptr || n <= 0) return;
    delete[] const_cast<int*>(block);
}

int* allocate_proxy(Allocator& allocator, int n) {
    usedSpace += n;
    if (usedSpace > maxUsedSpace) maxUsedSpace = usedSpace;
    return allocator.allocate(n);
}

void deallocate_proxy(Allocator& allocator, int* pointer, int n) {
    usedSpace -= n;
    allocator.deallocate(pointer, n);
}

bool check(Allocator&) {
    return (usedBlocks - 1) * 4096 / sizeof(int) / 2 < maxUsedSpace;
}

int main(){
    Allocator allocator;
    int* a = allocate_proxy(allocator, 100);
    for (int i=0;i<100;++i) a[i]=i;
    int* b = allocate_proxy(allocator, 40960 / (int)sizeof(int));
    for (int i=0;i<40960 / (int)sizeof(int); ++i) b[i]=i;
    deallocate_proxy(allocator, b, 40960 / (int)sizeof(int));
    b = allocate_proxy(allocator, 4096 / (int)sizeof(int));
    for (int i=0;i<4096/(int)sizeof(int);++i) b[i]=i;
    deallocate_proxy(allocator, b, 4096 / (int)sizeof(int));
    b = allocate_proxy(allocator, 4096 / (int)sizeof(int));
    for (int i=0;i<4096/(int)sizeof(int);++i) b[i]=i;
    for (int i=0;i<100;++i){ if (a[i]!=i){ std::cout<<Error:
