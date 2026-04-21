#include "hk/mem/BssHeap.h"
#include <new>

extern "C" {
__attribute__((weak, visibility("hidden")))
void* malloc(std::size_t size) {
    return hk::mem::sMainHeap.allocate(size);
}
__attribute__((weak, visibility("hidden")))
void* aligned_alloc(std::size_t alignment, std::size_t size) {
    return hk::mem::sMainHeap.allocate(size, alignment);
}
__attribute__((weak, visibility("hidden")))
void* realloc(void* ptr, std::size_t size) {
    return hk::mem::sMainHeap.reallocate(ptr, size);
}
__attribute__((weak, visibility("hidden")))
void free(void* ptr) {
    hk::mem::sMainHeap.free(ptr);
}
__attribute__((visibility("hidden")))
void* calloc(std::size_t nmemb, std::size_t size) {
    void* ptr = malloc(nmemb * size);
    __builtin_memset(ptr, 0, nmemb * size);
    return ptr;
}
}
__attribute__((visibility("hidden")))
void* operator new(std::size_t size) {
    return malloc(size);
}
__attribute__((visibility("hidden")))
void* operator new(std::size_t size, const std::nothrow_t& t) noexcept {
    return malloc(size);
}
__attribute__((visibility("hidden")))
void* operator new[](std::size_t size) {
    return malloc(size);
}
__attribute__((visibility("hidden")))
void* operator new[](std::size_t size, const std::nothrow_t& t) noexcept {
    return malloc(size);
}
__attribute__((visibility("hidden")))
void operator delete(void* ptr) {
    return free(ptr);
}
__attribute__((visibility("hidden")))
void operator delete(void* ptr, const std::nothrow_t& t) {
    return free(ptr);
}
__attribute__((visibility("hidden")))
void operator delete(void* ptr, std::size_t size) {
    return free(ptr);
}
__attribute__((visibility("hidden")))
void operator delete[](void* ptr) {
    return free(ptr);
}
__attribute__((visibility("hidden")))
void operator delete[](void* ptr, const std::nothrow_t& t) {
    return free(ptr);
}
__attribute__((visibility("hidden")))
void operator delete[](void* ptr, std::size_t size) {
    return free(ptr);
}
