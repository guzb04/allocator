#ifndef SINGLE_TYPE_ALLOCATOR_
#define SINGLE_TYPE_ALLOCATOR_

#include <iterator>
#include <sys/mman.h>
#include <system_error>
#include <unistd.h>
#include <vector>
namespace alloc {
template <typename T> class SingleTypeAllocator {
  class backingMemory {
  public:
    backingMemory *prev;
    T *page;
    backingMemory *next;

    backingMemory(backingMemory *prev, T *mem) {
      this->page = mem;
      this->prev = prev;
      if (prev != nullptr) {
        prev->next = this;
      }
    }
  };

private:
  backingMemory firstMem;
  backingMemory lastMem;
  std::vector<bool> usedMemory;
  int firstFree;
  long pageSize = ::sysconf(_SC_PAGESIZE);
  int pageCount;

public:
  SingleTypeAllocator();
  T *alloc();
  void free(T *item);
  void freeNoResize(T *item);
};

template <typename T> SingleTypeAllocator<T>::SingleTypeAllocator() {
  if (pageSize <= 0) {
    throw std::errc::not_enough_memory;
  }

  void *page = ::mmap(nullptr, pageSize, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  T *memory = static_cast<T *>(page);
  this->usedMemory.reserve(sizeof(memory));
  for (auto i: this->usedMemory){
    this->usedMemory[i] = false;
  }
  this->firstMem = new backingMemory(nullptr, memory);
  this->lastMem = this->firstMem;
  this->firstFree = 0;
  this->pageCount = 1;
}

template <typename T> T *SingleTypeAllocator<T>::alloc() {
  if (this->firstFree != -1) {
    int page = this->firstFree / (pageSize / sizeof(T));
    int offset = this->firstFree % (pageSize / sizeof(T));
    backingMemory* tmp = this->firstMem;
    int it = 0;
    while (it < page) {
      tmp = tmp->next;
      it++;
    }
    this->usedMemory[firstFree] = true;

    for (auto nextFree = usedMemory.begin() + firstFree; nextFree != usedMemory.end() ; ++nextFree) {
      if (*nextFree == false) {
        this->firstFree = std::distance(usedMemory.begin(), nextFree);
        break;
      }
      if (nextFree == usedMemory.end()) {
        this->firstFree = -1; //no free space left
      }
    }

    return tmp->page[offset];


  }else{
  }
}


} // namespace alloc

#endif // SINGLE_TYPE_ALLOCATOR_
