#include "Gd22081CCArrayAbi.h"
#include <cassert>
#include <cstddef>
#include <cstdint>
using namespace falkana::gd22081::cocos_abi;
int main() {
 static_assert(sizeof(void*)==8); static_assert(sizeof(CCObjectPrefix)==0x38);
 static_assert(sizeof(CCArrayAbi)==0x40); static_assert(offsetof(CCArrayAbi,arrayStorage)==0x38);
 static_assert(sizeof(CCArrayStorageAbi)==0x18); static_assert(offsetof(CCArrayStorageAbi,childIndex)==0x08);
 static_assert(offsetof(CCArrayStorageAbi,reserved0c)==0x0c); static_assert(offsetof(CCArrayStorageAbi,objects)==0x10);
 CCArrayStorageAbi s{}; s.count=3; s.capacity=8; s.childIndex=-1; s.reserved0c=0;
 assert(s.count==3 && s.capacity==8 && s.childIndex==-1 && s.reserved0c==0);
}
