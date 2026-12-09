#include "seraph.h"
#include "field_runtime.h"
#include "battle_capabilities.h"
#include "field_resources.h"
#include "story_save.h"
#include <iostream>
#include <iomanip>
#include <limits>
#include <algorithm>

int main(int argc, char** argv) {
    using namespace seraph;
    if(argc==2 && std::string(argv[1])=="--field-capabilities") {
        // Machine-readable event-opcode manifest (FFArchitect intake request).
        std::cout<<fieldCapabilitiesJson(checkpointRuntime)<<"\n";
        return 0;
    }
    if(argc==2 && std::string(argv[1])=="--battle-capabilities") {
        // Battle-script interpreter coverage and admitted bank-1 scripts (FFArchitect).
        std::cout<<battleCapabilitiesJson(checkpointRuntime)<<"\n";
        return 0;
    }
    if (argc<3) {
        std::cout << "FFSeraph " << checkpointRuntime << " - native reconstruction research harness\n"
            "Inspect field records: ffseraph <asset-directory> --inspect-field-map <map-id>\n"
            "Inspect effect resources: ffseraph <asset-directory> --inspect-effect <bank> <entry> <language> [image-directory]\n"
            "Trace opening field events: ffseraph <asset-directory> --trace-field-start [image-directory]\n"
            "Inspect scenario party seeds: ffseraph <asset-directory> --inspect-scenario-start\n"
            "Integrated initial probe: ffseraph <asset-directory> --inspect-initial-state\n"
            "Inspect starting records: ffseraph <asset-directory> --inspect-start-data\n"
            "Event-opcode capability manifest (JSON): ffseraph --field-capabilities\n"
            "Battle-script capability manifest (JSON): ffseraph --battle-capabilities\n"
            "Usage: ffseraph <asset-directory> <formation-id> [--enemy-only-fixture] [--enemy-hp N] [--run-end-sequence]\n"
            "Reads bank 0 form.bin and its bsc.dat mode-100 main entry.\n"
            "The optional fixture loads enemy life stats from boot_data.dat, with no player party.\n"
            "--enemy-hp is an explicit damaged-state test override (single enemy only).\n"
            "--run-end-sequence exercises isolated phase 6; full action scheduler is absent.\n"
            "Exit: 0 frame complete, 2 unsupported, 3 wait, 4 phase transition, 5 cleanup boundary, 1 invalid input.\n";
        return argc==1 ? 0 : 1;
    }
    try {
        if((argc==6 || argc==7) && std::string(argv[2])=="--inspect-effect") {
            auto number=[](const char* input,int maximum) {
                const std::string value=input;std::size_t used=0;const auto n=std::stoll(value,&used);
                if(used!=value.size() || n<0 || n>maximum) throw std::runtime_error("Invalid effect inspection argument");return int(n);
            };
            const std::filesystem::path root=argv[1],images=argc==7 ? argv[6] : argv[1];
            FieldEffectCommand command;command.bank=number(argv[3],255);command.entry=number(argv[4],255);
            const auto language=number(argv[5],5);
            const auto prepared=prepareFieldEffect(command,language,Bytes::load(root/"btlefc_sp.dat"),Bytes::load(root/"btlanm_sp.dat"),
                [&](const EffectImageKey& key){return loadEffectImage(images,key);});
            std::cout<<"NATIVE EFFECT RESOURCE INSPECTION: no playback or live actor/controller allocation\n"
                <<"bank="<<command.bank<<" requested="<<command.entry<<" language="<<language<<" resolved="<<prepared.resolvedEntry
                <<" offset="<<prepared.data.sourceOffset<<" duration_field="<<prepared.data.duration<<" layers="<<prepared.data.layers.size()<<'\n';
            for(std::size_t i=0;i<prepared.data.layers.size();++i) {
                const auto& layer=prepared.data.layers[i];const auto& binding=prepared.bindings[i];
                std::cout<<"layer="<<i<<" category="<<layer.category<<" type="<<layer.type<<" resource="<<layer.bank<<'/'<<layer.entry
                    <<" parent="<<layer.parent<<" tracks="<<layer.tracks.size();
                if(binding.animation) std::cout<<" animation_binding="<<*binding.animation;
                if(binding.image) std::cout<<" image_binding="<<*binding.image;
                std::cout<<'\n';
            }
            for(const auto& a:prepared.animations) std::cout<<"animation="<<a.bank<<'/'<<a.entry<<" sequences="<<a.data.sequences.size()
                <<" frames="<<a.data.frames.size()<<" image_references="<<a.data.imageReferences.size()<<'\n';
            for(const auto& i:prepared.images) std::cout<<"image="<<i.key.bank<<'/'<<i.key.entry<<'/'<<i.key.variant
                <<" pixels="<<i.asset.pixels.width<<'x'<<i.asset.pixels.height<<" file="<<i.asset.source.string()<<'\n';
            std::cout<<"Inspection only. The narration preview connects native playback for opening effects7/72 and7/8.\n";
            return 0;
        }
        if((argc==3 || argc==4) && std::string(argv[2])=="--trace-field-start") {
            const auto root=std::filesystem::path(argv[1]);const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
            const auto scenario=scenarioStarts(Bytes::load(root/"boot_data.dat")).at(0);
            auto banks=scenarioFieldBanks(scenario,0);
            auto loadMap=[&](int id) {
                auto entry=std::find_if(index.begin(),index.end(),[&](const MapPackEntry& e){return e.mapId==id;});
                if(entry==index.end()) throw std::runtime_error("Opening map not found");
                return mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(entry->pack)+".dat")),*entry);
            };
            const auto chunk=loadMap(scenario.map);const auto spawn=fieldMapStart(chunk);
            banks.map=fieldMapReferences(chunk);
            const auto local=fieldEvents(chunk);
            const auto triggers=fieldRangeTriggers(local,banks,int(spawn.layer),spawn.x,spawn.y,false,false);
            const auto constants=Bytes::load(root/"field_constant.dat");
            banks.controlMotion=startingFieldControl(constants);
            auto all=local;auto common=fieldEvents(loadMap(constants.sbe16(0x8d)));all.insert(all.end(),common.begin(),common.end());
            std::cout<<"ORIGINAL OPENING EVENT TRACE: scenario0 map="<<scenario.map<<" page="<<banks.page()
                <<" spawn="<<spawn.layer<<','<<spawn.x<<','<<spawn.y<<" direction="<<spawn.direction<<'\n';
            for(const auto& t:triggers) std::cout<<"range_trigger="<<t.type<<" event="<<t.parameter<<'\n';
            for(std::size_t i=0;i<local.size();++i) if(fieldEventStarts(local,i,banks,triggers,false)) {
                std::cout<<"eligible_local_root="<<local[i].id()<<'\n';
            }
            FieldEventLoop loop(all);FieldSceneServices services(constants);
            services.scriptButtons.emplace();
            services.currentMapBgm=banks.map->values[4];
            const auto imageRoot=argc==4 ? std::filesystem::path(argv[3]) : root;
            const auto starts=startingData(Bytes::load(root/"chara_set.dat"));
            auto resources=startingFieldResources(imageRoot,chunk,local,constants,scenario,starts);
            for(std::size_t i=0;i<resources.characters().size();++i) if(resources.characters()[i].asset) {
                const auto& r=resources.characters()[i];std::cout<<"character_controller="<<44+i<<" image="<<r.image<<" palette="<<r.palette<<" owners="<<r.owners
                    <<" dimensions="<<r.asset->pixels.width<<'x'<<r.asset->pixels.height<<" file="<<r.asset->source.string()<<'\n';
            }
            for(std::size_t i=0;i<2;++i) if(resources.chips()[i]) std::cout<<"chip_controller="<<108+i<<" file="<<resources.chips()[i]->source.string()<<'\n';
            services.palette=std::move(resources.palette);
            FieldDispatch result{FieldOutcome::running,std::nullopt};
            unsigned frame=0;
            for(;frame<1000;++frame) {
                result=loop.tick(banks,fieldRangeTriggers(local,banks,int(spawn.layer),spawn.x,spawn.y,false,false),services);
                for(const auto& p:loop.trace()) if(frame==0 || p.event!=0)
                    std::cout<<"frame="<<frame<<" event="<<p.event<<" block="<<p.block<<" payload_offset="<<p.sourceOffset<<'\n';
                if(result.service) break;
                services.finishFrame();
            }
            std::cout<<"event_passes="<<std::min(frame+1,1000U)<<" (repeated event0 trace entries after frame0 omitted)\n";
            if(services.soundReservation) std::cout<<"BGM reservation="<<services.soundReservation->id<<" (logical reservation; no audio backend)\n";
            std::cout<<"control_event="<<services.controlEventId<<" visible="<<services.controlVisible<<'\n';
            if(result.service) {
                const auto& service=*result.service;std::cout<<"STOP: native field service required, opcode=0x"<<std::hex<<unsigned(service.opcode)<<std::dec<<" arguments=";
                for(std::size_t i=0;i<service.arguments.size();++i) std::cout<<(i ? " " : "")<<service.arguments[i];
                std::cout<<"\nContinuation is retained. No party mutation, warp or encounter has been executed.\n";return 2;
            }
            std::cout<<"STOP: opening trace reached its frame budget; field render/movement loop is not integrated.\n";
            return 3;
        }
        if(argc==4 && std::string(argv[2])=="--inspect-field-map") {
            std::string value=argv[3]; std::size_t used=0; auto id=std::stoll(value,&used);
            if(used!=value.size() || id<0 || id>32767) throw std::runtime_error("Invalid field map ID");
            auto root=std::filesystem::path(argv[1]); auto entries=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
            auto entry=std::find_if(entries.begin(),entries.end(),[&](const MapPackEntry& e) { return e.mapId==id; });
            if(entry==entries.end()) throw std::runtime_error("Map ID absent from scenario0 index");
            auto filename="mpk0_"+std::to_string(entry->pack)+".dat";
            auto chunk=mapPackChunk(Bytes::load(root/filename),*entry);
            auto events=fieldEvents(chunk);
            std::cout << "FIELD RECORD INSPECTION: scenario0 map=" << id << " file=" << filename
                      << " offset=" << entry->offset << " size=" << entry->size << '\n';
            try {
                const auto start=fieldMapStart(chunk);
                std::cout << "dimensions=" << start.width << 'x' << start.height << " map_default_spawn="
                          << start.layer << ',' << start.x << ',' << start.y << " direction=" << start.direction << '\n';
            } catch(const std::exception& e) { std::cout << "Map-prefix boundary: " << e.what() << '\n'; }
            std::cout << "events=" << events.size() << " (raw original command blocks; NOT executed)\n";
            for(const auto& event:events) {
                std::cout << "event=" << event.id()
                          << " type=" << unsigned(event.header[7]) << " boot=" << unsigned(event.header[8])
                          << " offset=" << event.sourceOffset << " blocks=" << event.commands.size() << '\n';
                for(std::size_t i=0;i<event.commands.size();++i) {
                    const auto& command=event.commands[i];
                    std::cout << "  block=" << i << " payload_offset=" << command.sourceOffset << " bytes=";
                    for(auto byte:command.bytes) std::cout << std::hex << std::setw(2) << std::setfill('0') << unsigned(byte);
                    std::cout << std::dec << '\n';
                }
            }
            std::cout << "STOP: appearance conditions, triggers, calls and field scheduling are not executed.\n";
            return 0;
        }
        if(argc==3 && std::string(argv[2])=="--inspect-scenario-start") {
            auto root=std::filesystem::path(argv[1]);
            auto scenarios=scenarioStarts(Bytes::load(root/"boot_data.dat"));
            auto characters=startingData(Bytes::load(root/"chara_set.dat"));
            std::cout << "SCENARIO START PROBE: InitGameData party seeds, BEFORE field events.\n"
                         "Stored party groups are not an established battle roster. Map positions are raw scenario fields.\n";
            for(std::size_t id=0;id<scenarios.size();++id) {
                const auto& start=scenarios[id]; auto party=scenarioInitialParty(start,characters.characters.size());
                std::cout << "scenario=" << id << " offset=" << start.sourceOffset << " active_party=" << party.active
                          << " map=" << start.map << " tile=" << start.tileX << ',' << start.tileY
                          << " before_story=" << start.beforeStory << " groups=";
                for(const auto& group:party.groups) {
                    std::cout << '[';
                    for(std::size_t slot=0;slot<group.size();++slot) std::cout << (slot ? "," : "") << group[slot];
                    std::cout << ']';
                }
                std::cout << '\n';
            }
            std::cout << "STOP: selected field-event chain and formation150 party not yet executed.\n";
            return 0;
        }
        if(argc==3 && std::string(argv[2])=="--inspect-initial-state") {
            auto root=std::filesystem::path(argv[1]);
            auto data=startingData(Bytes::load(root/"chara_set.dat"));
            auto learned=startingKnowledge(data); auto tables=initialTables(Bytes::load(root/"boot_data.dat"));
            std::cout << "INITIAL STATE PROBE: zero mastery/boosts, base capacity, empty shared knowledge.\n"
                         "PARTIAL stats: HP MP STR SPD VIT INT MND; remaining equipment/modifiers/final caps absent.\n";
            bool blocked=false;
            for(std::size_t id=0;id<data.characters.size();++id) {
                std::cout << "id=" << id;
                try {
                    auto state=initialSnapshot(data.characters[id],learned[id],tables,{},{});
                    std::cout << " slots=";
                    for(unsigned i=0;i<state.slots.capacity;++i) std::cout << state.slots.cells[i] << ' ';
                    std::cout << " selected_passives=";
                    for(auto p:state.effects.selected) std::cout << p << ' ';
                    std::cout << " rejected_initial_ids=";
                    for(auto p:state.rejectedAbilities) std::cout << p << ' ';
                    if(state.partialStats) {
                        std::cout << " partial_stats=";
                        for(auto v:*state.partialStats) std::cout << v << ' ';
                    } else { blocked=true; std::cout << " NUMERIC BLOCKED: " << state.numericBoundary; }
                } catch(const Unsupported& e) { blocked=true; std::cout << " BLOCKED: " << e.what(); }
                std::cout << '\n';
            }
            std::cout << "No active party, final player actors or playable battle created.\n";
            return blocked ? 2 : 0;
        }
        if(argc==3 && std::string(argv[2])=="--inspect-start-data") {
            auto data=startingData(Bytes::load(std::filesystem::path(argv[1])/"chara_set.dat"));
            auto knowledge=startingKnowledge(data);
            auto boot=Bytes::load(std::filesystem::path(argv[1])/"boot_data.dat");
            auto levels=levelRows(boot); auto jobs=jobDefinitions(boot);
            auto items=equipmentRecords(boot);
            auto passives=passiveRecords(boot);
            auto categories=magicCategories(boot); auto links=magicLinks(boot);
            std::cout << "Passive definitions decoded: " << passives.size() << " (selection/effects not integrated into these probes)\n";
            std::cout << "Original starting characters: " << data.characters.size() << '\n';
            for(std::size_t i=0;i<data.characters.size();++i) {
                const auto& c=data.characters[i];
                std::cout << "id=" << i << " job=" << unsigned(c.job) << " raw_level=" << unsigned(c.level) << " equipment=";
                for(auto v:c.equipment) std::cout << v << ' ';
                std::cout << "abilities=";
                for(auto v:c.abilities) std::cout << v << ' ';
                std::cout << "learned=";
                for(auto v:knowledge[i].abilityIds) std::cout << v << ' ';
                std::cout << "magic=";
                for(auto v:knowledge[i].magicIds) std::cout << v << ' ';
                auto resolved=resolvedMagicKnowledge(categories,links,{},knowledge[i].magicBits);
                std::cout << "linked_magic_no_shared_probe=";
                for(std::size_t spell=0;spell<resolved.size();++spell)
                    if(resolved[spell] && spell<256 && !(knowledge[i].magicBits[spell/8]&(1U<<(spell&7)))) std::cout << spell << ' ';
                if(c.level<1 || c.level>99 || c.job>=jobs.size())
                    throw Unsupported("Starting character requires level/job normalization");
                auto innate=innateJobAbilities(jobs[c.job],passives,{},knowledge[i].abilityBits);
                std::cout << "innate_no_shared_probe=";
                for(auto ability:innate) std::cout << ability << ' ';
                AbilitySlots slots; slots.capacity=jobs[c.job].baseSlotCount;
                for(auto ability:c.abilities) addAbilitySlot(slots,ability,passives);
                std::cout << "slots_base_capacity_probe=";
                for(unsigned slot=0;slot<slots.capacity;++slot) std::cout << slots.cells[slot] << ' ';
                auto stats=initialBaseStats(levels[c.level-1],jobs[c.job].growth,c.attributes);
                std::cout << "base_before_equipment_zero_mastery=";
                for(auto v:stats) std::cout << v << ' ';
                auto direct=directEquipmentStats(stats,c.equipment,items);
                std::cout << "direct_item_probe=";
                for(auto v:direct) std::cout << v << ' ';
                std::cout << '\n';
            }
            std::cout << "Additional ability section decoded: " << data.abilitySection.data.size()
                      << " bytes. Base stat columns: HP MP STR SPD VIT INT MND.\n"
                         "Probes assume zero mastery/permanent boosts and omit passives. Direct item probe adds only five attribute bonuses, not complete equipment effects.\n";
            return 0;
        }
        std::string input=argv[2]; std::size_t parsed=0; auto id=std::stoul(input,&parsed);
        if (input.empty() || input[0]=='-' || parsed!=input.size() || id>65535)
            throw std::runtime_error("Invalid formation id");
        bool fixture=false, runEnd=false; std::optional<int> hpOverride;
        for(int i=3;i<argc;++i) {
            auto arg=std::string(argv[i]);
            if(arg=="--enemy-only-fixture") fixture=true;
            else if(arg=="--run-end-sequence") runEnd=true;
            else if(arg=="--enemy-hp" && i+1<argc) {
                auto text=std::string(argv[++i]); std::size_t used=0;
                auto hp=std::stol(text,&used);
                if(used!=text.size() || hp<0 || hp>std::numeric_limits<int>::max()) throw std::runtime_error("Invalid HP override");
                hpOverride=int(hp);
            } else throw std::runtime_error("Unknown or incomplete option: " + arg);
        }
        if(hpOverride && !fixture) throw std::runtime_error("--enemy-hp requires --enemy-only-fixture");
        if(runEnd && !fixture) throw std::runtime_error("--run-end-sequence requires --enemy-only-fixture");
        auto root=std::filesystem::path(argv[1]);
        auto f=formation(Bytes::load(root/"form.bin"),0,std::uint32_t(id));
        if (!f.found || f.script<0) throw std::runtime_error("Formation has no battle script");
        auto bytes=Bytes::load(root/"bsc.dat"); auto entry=mainEntry(bytes,0,std::uint32_t(f.script));
        std::cout << "formation=" << id << " script=" << f.script << " auto_off=" << f.autoOff
                  << " record=" << entry.record << " mode100_pc=" << entry.pc << " enemies=";
        State state; state.rosterKnown=fixture;
        if(fixture) {
            state.controlFlags=0; // InitBtl c:62810 clears +0x7dec
            state.partySize=0; // Explicit enemy-only fixture, never a live-party default.
        }
        std::vector<std::optional<Monster>> monsterTable;
        if(fixture) monsterTable=monsters(Bytes::load(root/"boot_data.dat"));
        for (std::size_t i=0;i<f.enemyIds.size();++i) {
            std::cout << f.enemyIds[i] << ' ';
            if (fixture) {
                auto enemy=f.enemyIds[i];
                if(enemy<0 || std::size_t(enemy)>=monsterTable.size() || !monsterTable[enemy])
                    throw std::runtime_error("Formation references missing monster");
                state.actors.push_back(enemyVitals(int(i)+5,enemy,*monsterTable[enemy],f.enemyFlags[i]));
            }
        }
        if(hpOverride) {
            if(state.actors.size()!=1 || *hpOverride>state.actors[0].vitals->maxHp)
                throw std::runtime_error("HP override needs one enemy and cannot exceed its maximum");
            state.actors[0].vitals->hp=*hpOverride;
            std::cout << "\nEXPLICIT DAMAGED-STATE FIXTURE hp=" << *hpOverride;
        }
        std::cout << "\nroster=" << (fixture ? "EXPLICIT ENEMY-ONLY TEST FIXTURE" : "unknown; actor-dependent execution will stop") << '\n';
        for(const auto& actor:state.actors) {
            const auto& v=*actor.vitals;
            std::cout << "enemy=" << actor.contentId << " level=" << v.level << " hp=" << v.hp << '/' << v.maxHp
                      << " mp=" << v.mp << '/' << v.maxMp << " hp_percent=" << actorParameter(actor,9) << '\n';
        }
        ScriptMachine vm(bytes,entry.pc,entry.section,entry.sectionEnd);
        std::optional<EndPhase> endPhase;
        for(unsigned budget=0;budget<1000;++budget) {
            try {
                auto step=vm.step(state);
                std::cout << "pc=" << step.pc << " op=0x" << std::hex << std::setw(2) << std::setfill('0')
                    << step.opcode << std::dec << " next=" << step.next << " " << step.detail << '\n';
                if (step.outcome==Outcome::finished) {
                    if(!endPhase) return 0;
                    std::cout << "ISOLATED END-SEQUENCE FIXTURE: no other action frames; fade starts idle\n";
                    for(unsigned tick=1;tick<=100;++tick) {
                        bool waiting=pollEndWait(state,endPhase->fade);
                        if(!waiting) stepEndPhase(state,*endPhase,false);
                        tickEndFade(endPhase->fade);
                        std::cout << "end-update=" << tick << " wait=" << waiting << " fade_remaining=" << endPhase->fade.remaining
                            << " pending=" << state.pending << " substate=" << endPhase->words[1] << '\n';
                        if(endPhase->sceneRequest) {
                            std::cout << "BLOCKED: scene " << *endPhase->sceneRequest << " requested; EndBattle cleanup/field return not reconstructed\n";
                            return 5;
                        }
                    }
                    throw Unsupported("End-sequence update budget exhausted");
                }
                if (step.outcome==Outcome::yielded) return 3;
                if (step.outcome==Outcome::transition) {
                    std::cout << "scheduler words=";
                    for(auto word:*state.schedulerTransition) std::cout << word << ' ';
                    std::cout << " control_flags=" << (state.controlFlags ? std::to_string(*state.controlFlags) : "unknown") << '\n';
                    if(!runEnd) return 4;
                    if(endPhase) throw Unsupported("Multiple phase transitions need the full scheduler");
                    endPhase=EndPhase{*state.schedulerTransition,{},{}};
                    state.schedulerTransition.reset(); // accepted, but resume this script before phase dispatch
                    std::cout << "phase request accepted; resuming outstanding script continuation first\n";
                }
            } catch (const Unsupported& e) {
                std::cout << "BLOCKED pc=" << vm.pc() << " op=0x" << std::hex << unsigned(bytes.u8(vm.pc()))
                    << std::dec << ": " << e.what() << '\n'; return 2;
            }
        }
        std::cout << "BLOCKED: instruction budget exhausted\n"; return 2;
    } catch(const std::exception& e) { std::cerr << "ERROR: " << e.what() << '\n'; return 1; }
}
