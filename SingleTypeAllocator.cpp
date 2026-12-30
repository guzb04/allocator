#include "SingleTypeAllocator.hpp"
#include <utility>
#include <vector>
namespace alloc {
  template <typename T>
    class SingleTypeAllocator{
      private:
        std::vector<std::pair<T, bool>> MemArray;
      public:
        SingleTypeAllocator(){
        }
    }

}

