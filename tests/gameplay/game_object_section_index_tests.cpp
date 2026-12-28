#include "falkana/gameplay/game_object_section_index.hpp"
#include <cassert>
#include <vector>
using namespace falkana::gameplay;
int main(){
 GameObjectSectionIndex x; const SectionCoordinate a{2,63},b{2,64};
 assert(x.add({1,a,false,false,false})); assert(x.add({2,a,false,true,false}));
 assert(x.add({3,a,true,false,false})); assert(x.add({4,b,false,false,true}));
 assert(!x.add({1,a,false,false,false}));
 const SectionCoordinate orderCell{9, 9};
 assert(x.add({0x80000001U, orderCell, false, false, false}));
 assert(x.add({7U, orderCell, false, false, false}));
 assert(x.sortSecondarySection(orderCell, SecondarySectionFamily::NonEffect));
 assert((x.nonEffect(orderCell)==std::vector<SectionObjectId>{7U,0x80000001U}));
 assert((x.primary(a)==std::vector<SectionObjectId>{1,2,3}));
 assert((x.nonEffect(a)==std::vector<SectionObjectId>{1}));
 assert((x.collisionBlocks(a)==std::vector<SectionObjectId>{3}));
 assert((x.globalNonEffect()==std::vector<SectionObjectId>{4}));
 assert(x.isNonEffectSectionDirty(a));
 assert(x.relocate(1,b));
 // removeObjectFromSection uses swap-with-last, so moving object 1 replaces slot 0 with 3.
 assert((x.primary(a)==std::vector<SectionObjectId>{3,2}));
 assert((x.nonEffect(a)==std::vector<SectionObjectId>{}));
 assert((x.primary(b)==std::vector<SectionObjectId>{4,1}));
 assert((x.nonEffect(b)==std::vector<SectionObjectId>{1}));
 assert(x.isNonEffectSectionDirty(b));
 assert(x.sortSecondarySection(b,SecondarySectionFamily::NonEffect));
 assert((x.nonEffect(b)==std::vector<SectionObjectId>{1}));
 assert(x.remove(1));
 assert((x.primary(a)==std::vector<SectionObjectId>{3,2}));
 assert(x.nonEffect(a).empty());
 auto m=x.membership(3); assert(m&&m->primaryOrdinal==0U&&m->secondaryOrdinal&&*m->secondaryOrdinal==0U);
 x.clearNonEffectSectionDirty(a); assert(!x.isNonEffectSectionDirty(a));
 assert(x.remove(4)&&x.globalNonEffect().empty());
 assert(x.remove(3)&&x.collisionBlocks(a).empty());
 // Remove the two high-bit ordering fixtures from their independent section.
 assert(x.remove(7U));
 assert(x.remove(0x80000001U));
 assert(x.remove(2)&&x.primary(a).empty()&&x.objectCount()==0U);
 assert(!x.remove(99)); return 0;
}
