#include "story_save.h"
#include <iostream>
using namespace seraph;
int main(){try{
 const std::filesystem::path root="../Android/proper_obb";const auto source=readStoryCheckpoint("reports/actor-appearance-next-117.ffs");FieldStoryRuntime s(root,source.seed);StoryJournal journal;
 const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&](int,int id,int w){const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
 auto save=[&](const char* name){StoryCheckpoint c;c.assets=source.assets;c.layout=10;c.seed=source.seed;c.frame=s.frame;c.map=s.mapId;c.generation=s.mapGeneration;c.state=storyStateFingerprint(s);c.journal=journal;c.boundary=s.retainedBoundary.value_or("");writeStoryCheckpoint(name,c);std::cout<<name<<" frame="<<c.frame<<" state="<<c.state<<'\n';};
 for(unsigned i=0;i<source.journal.inputs.size();i++)for(unsigned n=0;n<source.journal.inputs[i].repeat;n++){
  const bool last=i+1==source.journal.inputs.size()&&n+1==source.journal.inputs[i].repeat;if(last){save("reports/queued-jumps-before-117.ffs");const auto slot=*s.actors->find(4);const auto& a=s.actors->at(slot);std::cout<<"ACTOR4 slot="<<slot<<" flags="<<a[FieldActor::flags]<<" words=";for(int v:a.words)std::cout<<v<<',';std::cout<<'\n';}
  auto one=source.journal.inputs[i];one.repeat=1;journal.append(one);try{if(applyStoryInput(s,one).service)throw Unsupported("Unhandled baseline service");}catch(const Unsupported& e){if(!last||e.what()!=source.boundary)throw;std::cout<<"STOP "<<e.what()<<'\n';}
 }
 if(storyStateFingerprint(s)!=source.state)throw std::runtime_error("Baseline117 must reproduce complete original partial");save("reports/queued-jumps-stop-117.ffs");return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
