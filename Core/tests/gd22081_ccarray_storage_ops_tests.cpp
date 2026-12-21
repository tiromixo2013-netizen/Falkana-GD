#include "Gd22081CCArrayStorageOps.h"
#include <cassert>
#include <cstdint>
using namespace falkana::gd22081::cocos_abi;
using namespace falkana::gd22081::cocos_abi::ccarray;
namespace {
struct TestObject { CCObjectPrefix abi{}; std::uint32_t deleted{0}; };
void deletingDestructor(void* p) { ++reinterpret_cast<TestObject*>(p)->deleted; }
using Destructor=void(*)(void*);
Destructor vtable[3]={nullptr,nullptr,deletingDestructor};
void init(TestObject& o) { o.abi.vtableAddressPoint=reinterpret_cast<std::uintptr_t>(vtable); o.abi.referenceCount=1; o.abi.autoreleasePoolCount=0; }
}
int main() {
 TestObject a,b,c,d; init(a);init(b);init(c);init(d);
 Storage* s=create(0); assert(s && s->count==0 && s->capacity==1 && s->childIndex==-1);
 assert(appendObject(s,&a.abi)&&appendObject(s,&b.abi)); assert(s->count==2 && a.abi.referenceCount==2);
 assert(insertObjectAtIndex(s,&c.abi,1)); assert(s->count==3);
 assert(reinterpret_cast<Object**>(s->objects)[1]==&c.abi && indexOfObject(s,&b.abi)==2 && containsObject(s,&a.abi));
 assert(swapObjectsAtIndexes(s,0,2)); assert(removeObject(s,&c.abi,true)); assert(c.abi.referenceCount==1);
 assert(fastRemoveObjectAtIndex(s,0)); assert(b.abi.referenceCount==1);
 assert(removeObjectAtIndex(s,0,false)); assert(s->count==0);
 assert(appendObject(s,&a.abi)); removeAllObjects(s); assert(s->count==0 && a.abi.referenceCount==2);
 destroy(s); assert(s==nullptr);
 Storage* child=create(4); assert(child);
 assert(appendObjectChild(child,&a.abi)&&appendObjectChild(child,&b.abi)&&appendObjectChild(child,&c.abi));
 assert(objectChildIndex(&a.abi)==0 && objectChildIndex(&b.abi)==1 && objectChildIndex(&c.abi)==2);
 assert(removeObjectAtIndexChild(child,1,true)); assert(b.abi.referenceCount==1 && objectChildIndex(&b.abi)==-1 && child->childIndex==3);
 updateChildIndexes(child); assert(child->childIndex==-1 && objectChildIndex(&c.abi)==1);
 removeAllObjects(child); destroy(child); assert(child==nullptr);
 Storage* fast=create(2); assert(fast && appendObjectChild(fast,&a.abi)&&appendObjectChild(fast,&b.abi));
 assert(fastRemoveObjectAtIndexChild(fast,0)); assert(fast->count==1 && objectChildIndex(&b.abi)==0); destroy(fast);
 Storage* last=create(1); assert(last && appendObjectChild(last,&d.abi));
 assert(fastRemoveObjectAtIndexChild(last,0)); assert(last->count==0 && reinterpret_cast<Object**>(last->objects)[0]==nullptr);
 assert(objectChildIndex(&d.abi)==-1 && d.abi.referenceCount==1); destroy(last);
}
