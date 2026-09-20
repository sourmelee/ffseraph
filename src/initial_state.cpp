#include "seraph.h"

namespace seraph {
InitialTables initialTables(const Bytes& boot) {
    return {levelRows(boot),jobDefinitions(boot),equipmentRecords(boot),passiveRecords(boot),
        commandCategoryMasks(boot),magicCategories(boot),magicLinks(boot)};
}
InitialSnapshot initialSnapshot(const StartingCharacter& character,const StartingKnowledge& knowledge,
    const InitialTables& tables,const std::array<std::uint8_t,16>& sharedAbilities,
    const std::array<std::uint8_t,32>& sharedMagic) {
    if(character.level<1 || character.level>99 || character.level>tables.levels.size() || character.job>=tables.jobs.size())
        throw Unsupported("Initial snapshot level/job requires unreconstructed normalization");
    const auto& job=tables.jobs[character.job];
    InitialSnapshot result; result.slots.capacity=job.baseSlotCount;
    // ReadStartData inserts raw slot IDs before applying the extra learned section.
    for(auto id:character.abilities)
        if(!addAbilitySlot(result.slots,id,tables.passives) && id>0) result.rejectedAbilities.push_back(id);
    result.innate=innateJobAbilities(job,tables.passives,sharedAbilities,knowledge.abilityBits);
    result.knownMagic=resolvedMagicKnowledge(tables.categories,tables.links,sharedMagic,knowledge.magicBits);
    PassiveSources sources; sources.jobFlags=job.flags; sources.jobAbilities=result.innate;
    sources.equipment=character.equipment; sources.learnedMagic=result.knownMagic;
    for(unsigned i=0;i<result.slots.capacity;++i) sources.equippedAbilities.push_back(result.slots.cells[i]);
    PassiveContext context{tables.commands,sharedAbilities,knowledge.abilityBits};
    result.effects=collectPassives(sources,tables.passives,tables.items,tables.categories,context);
    result.base=initialBaseStats(tables.levels[character.level-1],job.growth,character.attributes);
    try {
        // SetMemberEquipStatus replaces five base stats from game-wide state under bit 3.
        if(result.effects.flags12c&8) throw Unsupported("Passive stat replacement requires game-wide stat values");
        auto stats=passiveStatBonuses(result.base,result.effects.selected,tables.passives);
        result.partialStats=directEquipmentStats(stats,character.equipment,tables.items);
    } catch(const Unsupported& e) { result.numericBoundary=e.what(); }
    // Still lacks other equipment/modifier processing and final caps. Never create Actor here.
    return result;
}
}
