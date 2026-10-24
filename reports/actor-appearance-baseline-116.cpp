#include "story_save.h"
#include <iostream>
using namespace seraph;
int main(){try{
 const std::filesystem::path root="../Android/proper_obb";const auto source=readStoryCheckpoint("reports/field-queries-next-115.ffs");FieldStoryRuntime s(root,source.seed);StoryJournal journal;
 const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&](int,int id,int w){const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
 auto save=[&](const char* name){StoryCheckpoint c;c.assets=source.assets;c.layout=10;c.seed=source.seed;c.frame=s.frame;c.map=s.mapId;c.generation=s.mapGeneration;c.state=storyStateFingerprint(s);c.journal=journal;c.boundary=s.retainedBoundary.value_or("");writeStoryCheckpoint(name,c);std::cout<<name<<" frame="<<c.frame<<" state="<<c.state<<'\n';};
 for(unsigned i=0;i<source.journal.inputs.size();i++)for(unsigned n=0;n<source.journal.inputs[i].repeat;n++){
  const bool last=i+1==source.journal.inputs.size()&&n+1==source.journal.inputs[i].repeat;if(last)save("reports/actor-appearance-before-116.ffs");auto one=source.journal.inputs[i];one.repeat=1;journal.append(one);
  try{if(applyStoryInput(s,one).service)throw Unsupported("Unhandled baseline service");}catch(const Unsupported& e){if(!last||e.what()!=source.boundary)throw;std::cout<<"STOP "<<e.what()<<'\n';}
 }
 if(storyStateFingerprint(s)!=source.state)throw std::runtime_error("Baseline116 must reproduce original115 complete partial");save("reports/actor-appearance-stop-116.ffs");
 const auto slot=s.actors->find(10);const auto& a=s.actors->at(*slot);const auto& image=s.resources.characters().at(a[FieldActor::image]);std::cout<<"ACTOR10 slot="<<*slot<<" image="<<image.image<<" palette="<<image.palette<<" header40="<<a[FieldActor::header40]<<" anime="<<a[FieldActor::anime]<<" flags="<<a[FieldActor::flags]<<" parent="<<s.characterAnimations[*slot].data->sequences.size()<<'\n';
 for(const auto& e:s.local)if(e.id()==3)for(unsigned i=50;i<e.commands.size();i++){const auto& c=e.commands[i];std::cout<<"PACKET "<<i<<" offset="<<c.sourceOffset<<" bytes=";for(auto b:c.bytes)std::cout<<std::hex<<unsigned(b)<<' ';std::cout<<std::dec<<'\n';}
 return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
