#ifndef SINGLE_TYPE_ALLOCATOR_
#define SINGLE_TYPE_ALLOCATOR_

#include <ctime>
#include <iostream>
#include <iterator>
#include <sys/mman.h>
#include <sys/types.h>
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
  backingMemory *firstMem;
  backingMemory *lastMem;
  std::vector<bool> usedMemory;
  unsigned int firstFree;
  unsigned long pageSize = ::sysconf(_SC_PAGESIZE);
  unsigned int pageCount;

public:
  SingleTypeAllocator();
  T *alloc();
  void free(T *item);
  int getFirstFree();
};

template <typename T> SingleTypeAllocator<T>::SingleTypeAllocator() {
  if (pageSize <= 0) {
    throw std::errc::not_enough_memory;
  }

  void *page = ::mmap(nullptr, pageSize, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  T *memory = static_cast<T *>(page);
  this->usedMemory.resize(pageSize / sizeof(T));
  for (auto i : this->usedMemory) {
    this->usedMemory.push_back(false);
  }
  this->firstMem = new backingMemory(nullptr, memory);
  this->lastMem = this->firstMem;
  this->firstFree = 0;
  this->pageCount = 1;
}

template <typename T> T *SingleTypeAllocator<T>::alloc() {
  if (this->firstFree != -1) { // still have a free index
    unsigned int page = this->firstFree / (pageSize / sizeof(T));
    unsigned int offset = this->firstFree % (pageSize / sizeof(T));
    backingMemory *tmp = this->firstMem;
    int it = 0;
    while (it < page) {
      tmp = tmp->next;
      it++;
    }
    this->usedMemory[firstFree] = true;

    for (auto nextFree = usedMemory.begin() + firstFree;
         nextFree != usedMemory.end(); ++nextFree) {
      if (*nextFree == false) {
        this->firstFree = std::distance(usedMemory.begin(), nextFree);
        break;
      }
      if (nextFree == usedMemory.end()) {
        this->firstFree = -1; // no free space left
      }
    }

    return &tmp->page[offset];

  } else { // no free index
    void *page = ::mmap(nullptr, pageSize, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    T *memory = static_cast<T *>(page);
    this->pageCount++;
    this->usedMemory.resize(pageCount * (pageSize / sizeof(T)));
    for (int i = (pageCount - 1) * (pageSize / sizeof(T));
         i < pageCount * (pageSize / sizeof(T)); i++) {
      this->usedMemory[i] = false;
    }
    backingMemory *newmem = new backingMemory(this->lastMem, memory);
    this->lastMem = newmem;
    this->firstFree = (pageCount - 1) * pageSize / sizeof(T) + 1;

    backingMemory *tmp = this->firstMem;
    int it = 0;
    while (it < pageCount) {
      tmp = tmp->next;
      it++;
    }
    return &tmp->page[0];
  }
}

template <typename T> void SingleTypeAllocator<T>::free(T *item) {
  unsigned int i = 0;
  backingMemory *tmp = this->firstMem;

  while (i < pageCount) {
    if (tmp != lastMem) {
      if (item >= tmp->page && item <= tmp->next->page) {
        break;
      }
    }else{
      if (item >= tmp->page && item <= tmp->page + pageSize){
        break;
      }
    }
    i++;
  }
  if (i != pageCount) {
    unsigned int page = (i) * pageSize / sizeof(T);
    unsigned int offset = (item - tmp->page) / sizeof(T);
    this->usedMemory[page + offset] = false;
    if (page + offset < firstFree) {
      firstFree = page + offset;
    }
  }
}

template <typename T> int SingleTypeAllocator<T>::getFirstFree() {
  return this->firstFree;
}

} // namespace alloc

#endif // SINGLE_TYPE_ALLOCATOR_
