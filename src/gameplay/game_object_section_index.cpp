#include "falkana/gameplay/game_object_section_index.hpp"
#include <algorithm>
namespace falkana::gameplay {
const std::vector<SectionObjectId>& GameObjectSectionIndex::emptyVector() noexcept { static const std::vector<SectionObjectId> v; return v; }
void GameObjectSectionIndex::swapRemove(std::vector<SectionObjectId>& v,std::size_t i) noexcept { if(i>=v.size()) return; if(i+1U!=v.size()) v[i]=v.back(); v.pop_back(); }
void GameObjectSectionIndex::markDirty(SectionCoordinate s) noexcept { if(s.middle<0) return; const auto m=static_cast<std::uint32_t>(s.middle); dirty_[s.outer][m>>6U]|=(std::uint64_t{1}<<(m&63U)); }
void GameObjectSectionIndex::repairMoved(SectionObjectId id,SecondarySectionFamily f,bool global,std::size_t ordinal) noexcept {
 auto it=memberships_.find(id); if(it==memberships_.end()) return;
 if(f==SecondarySectionFamily::None) it->second.indices.primaryOrdinal=ordinal;
 else { it->second.indices.secondaryOrdinal=ordinal; it->second.indices.secondaryFamily=f; it->second.indices.secondaryIsGlobal=global; }
}
bool GameObjectSectionIndex::add(const SectionInsertion& in) {
 if(memberships_.find(in.object)!=memberships_.end()) return false;
 auto& p=primary_[in.section]; Record r{}; r.section=in.section; r.indices.primaryOrdinal=p.size(); p.push_back(in.object);
 auto f=in.collisionBlock?SecondarySectionFamily::CollisionBlock:(in.decoration?SecondarySectionFamily::None:SecondarySectionFamily::NonEffect);
 if(f!=SecondarySectionFamily::None) {
  std::vector<SectionObjectId>* s=nullptr;
  if(f==SecondarySectionFamily::CollisionBlock) s=in.globalSecondary?&globalCollisionBlocks_:&collisionBlocks_[in.section];
  else s=in.globalSecondary?&globalNonEffect_:&nonEffect_[in.section];
  r.indices.secondaryOrdinal=s->size(); r.indices.secondaryFamily=f; r.indices.secondaryIsGlobal=in.globalSecondary; s->push_back(in.object);
  if(f==SecondarySectionFamily::NonEffect&&!in.globalSecondary) markDirty(in.section);
 }
 memberships_.emplace(in.object,r); return true;
}
bool GameObjectSectionIndex::relocate(SectionObjectId id, SectionCoordinate next) {
 auto it=memberships_.find(id); if(it==memberships_.end()) return false;
 if(it->second.section==next) return true;
 const auto& m=it->second.indices;
 const SectionInsertion insertion{id,next,m.secondaryFamily==SecondarySectionFamily::CollisionBlock,
     m.secondaryFamily==SecondarySectionFamily::None,m.secondaryIsGlobal};
 if(!remove(id)) return false;
 return add(insertion);
}
bool GameObjectSectionIndex::sortSecondarySection(SectionCoordinate section, SecondarySectionFamily family) {
 if(family==SecondarySectionFamily::None) return false;
 auto bucketIt = family==SecondarySectionFamily::NonEffect ? nonEffect_.find(section) : collisionBlocks_.find(section);
 if(family==SecondarySectionFamily::NonEffect && bucketIt==nonEffect_.end()) return false;
 if(family==SecondarySectionFamily::CollisionBlock && bucketIt==collisionBlocks_.end()) return false;
 auto& bucket = bucketIt->second;
 std::sort(bucket.begin(),bucket.end());
 for(std::size_t i=0;i<bucket.size();++i) repairMoved(bucket[i],family,false,i);
 if(family==SecondarySectionFamily::NonEffect) clearNonEffectSectionDirty(section);
 return true;
}
std::size_t GameObjectSectionIndex::sortAllSecondarySections() {
 std::size_t sortedBuckets=0;
 for(auto it=nonEffect_.begin();it!=nonEffect_.end();++it) {
  auto& bucket=it->second;
  std::sort(bucket.begin(),bucket.end());
  for(std::size_t i=0;i<bucket.size();++i) repairMoved(bucket[i],SecondarySectionFamily::NonEffect,false,i);
  clearNonEffectSectionDirty(it->first);
  ++sortedBuckets;
 }
 for(auto it=collisionBlocks_.begin();it!=collisionBlocks_.end();++it) {
  auto& bucket=it->second;
  std::sort(bucket.begin(),bucket.end());
  for(std::size_t i=0;i<bucket.size();++i) repairMoved(bucket[i],SecondarySectionFamily::CollisionBlock,false,i);
  ++sortedBuckets;
 }
 return sortedBuckets;
}
bool GameObjectSectionIndex::remove(SectionObjectId id) {
 auto it=memberships_.find(id); if(it==memberships_.end()) return false;
 const Record r=it->second;
 auto p=primary_.find(r.section);
 if(p!=primary_.end()&&r.indices.primaryOrdinal<p->second.size()&&p->second[r.indices.primaryOrdinal]==id) {
  const auto moved=p->second.back(); swapRemove(p->second,r.indices.primaryOrdinal);
  if(moved!=id) repairMoved(moved,SecondarySectionFamily::None,false,r.indices.primaryOrdinal);
 }
 const auto f=r.indices.secondaryFamily;
 if(f!=SecondarySectionFamily::None&&r.indices.secondaryOrdinal) {
  std::vector<SectionObjectId>* s=nullptr;
  if(f==SecondarySectionFamily::CollisionBlock) {
   if(r.indices.secondaryIsGlobal) s=&globalCollisionBlocks_; else { auto q=collisionBlocks_.find(r.section); if(q!=collisionBlocks_.end()) s=&q->second; }
  } else if(r.indices.secondaryIsGlobal) s=&globalNonEffect_;
  else { auto q=nonEffect_.find(r.section); if(q!=nonEffect_.end()) s=&q->second; }
  if(s&&*r.indices.secondaryOrdinal<s->size()&&(*s)[*r.indices.secondaryOrdinal]==id) {
   const auto moved=s->back(); swapRemove(*s,*r.indices.secondaryOrdinal);
   if(moved!=id) repairMoved(moved,f,r.indices.secondaryIsGlobal,*r.indices.secondaryOrdinal);
  }
  if(f==SecondarySectionFamily::NonEffect&&!r.indices.secondaryIsGlobal) markDirty(r.section);
 }
 memberships_.erase(it); return true;
}
const std::vector<SectionObjectId>& GameObjectSectionIndex::primary(SectionCoordinate s) const noexcept { auto i=primary_.find(s); return i==primary_.end()?emptyVector():i->second; }
const std::vector<SectionObjectId>& GameObjectSectionIndex::nonEffect(SectionCoordinate s) const noexcept { auto i=nonEffect_.find(s); return i==nonEffect_.end()?emptyVector():i->second; }
const std::vector<SectionObjectId>& GameObjectSectionIndex::collisionBlocks(SectionCoordinate s) const noexcept { auto i=collisionBlocks_.find(s); return i==collisionBlocks_.end()?emptyVector():i->second; }
const std::vector<SectionObjectId>& GameObjectSectionIndex::globalNonEffect() const noexcept { return globalNonEffect_; }
const std::vector<SectionObjectId>& GameObjectSectionIndex::globalCollisionBlocks() const noexcept { return globalCollisionBlocks_; }
std::optional<SectionMembership> GameObjectSectionIndex::membership(SectionObjectId id) const noexcept { auto i=memberships_.find(id); if(i==memberships_.end()) return std::nullopt; return i->second.indices; }
bool GameObjectSectionIndex::isNonEffectSectionDirty(SectionCoordinate s) const noexcept {
 if(s.middle<0) return false; auto o=dirty_.find(s.outer); if(o==dirty_.end()) return false;
 const auto m=static_cast<std::uint32_t>(s.middle); auto w=o->second.find(m>>6U);
 return w!=o->second.end()&&(w->second&(std::uint64_t{1}<<(m&63U)))!=0U;
}
void GameObjectSectionIndex::clearNonEffectSectionDirty(SectionCoordinate s) noexcept {
 if(s.middle<0) return; auto o=dirty_.find(s.outer); if(o==dirty_.end()) return;
 const auto m=static_cast<std::uint32_t>(s.middle); auto w=o->second.find(m>>6U); if(w==o->second.end()) return;
 w->second&=~(std::uint64_t{1}<<(m&63U)); if(w->second==0U) o->second.erase(w); if(o->second.empty()) dirty_.erase(o);
}
} // namespace falkana::gameplay
