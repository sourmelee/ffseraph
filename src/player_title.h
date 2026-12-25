#pragma once
#include "field_effect_player.h"
#include "game_card.h"
#include <iostream>

namespace seraph {
// TitleScene and TitleSceneDraw run on the 30 Hz presentation clock.
// The logo uses its own effect pool, independent of a suspended game.
class PlayerTitle {
    std::unique_ptr<FieldEffectPlayer> player_;
    int controller_=-1,frame_=0,slide_=-1,blink_=0;
    bool dirty_=true,aside_=true;
    ImagePixels screen_,fallback_;
    std::filesystem::path root_;
    void fallback(const std::exception& error){
        std::cerr<<"Title effect: "<<error.what()<<'\n';
        player_.reset();screen_={};
        for(const auto name:{"efcimg3_39_0.png","TitleLogo.png"}){
            try{
                fallback_=decodePng(Bytes::load(root_/name));
                if(fallback_.width>0&&fallback_.height>0)return;
            }catch(const std::exception& e){std::cerr<<"Title logo: "<<e.what()<<'\n';}
        }
    }
    int duration()const{return player_?player_->runtime->controllers.at(controller_).duration:0;}
public:
    explicit PlayerTitle(const std::filesystem::path& root):root_(root){
        try{
            player_=std::make_unique<FieldEffectPlayer>(root,1);
            controller_=player_->playTitle();
            screen_={640,384,std::vector<std::uint8_t>(640*384*4,255)};
        }catch(const std::exception& e){fallback(e);}
    }
    // A custom game: its title picture, or none and the page writes the title.
    PlayerTitle(const GameCard& card,const std::filesystem::path& folder){
        if(card.titlePicture.empty())return;
        try{fallback_=decodePng(Bytes::load(folder/card.titlePicture));}
        catch(const std::exception& e){fallback_={};std::cerr<<"Title picture: "<<e.what()<<'\n';}
    }
    bool animated()const{return bool(player_);}
    bool waitingForStart()const{return slide_<0;}
    bool ready()const{return slide_==20;}
    bool prompt()const{return slide_<0&&frame_>=duration()&&blink_<20;}
    double progress()const{return std::max(0,slide_)/20.0;} // of the slide that makes room for the menu
    int shift()const{return aside_?std::max(0,slide_)*4:0;}
    // Whether the logo moves aside for a menu at its right; true when that changed.
    bool slideAside(bool on){if(on==aside_)return false;aside_=on;dirty_=true;return true;}
    std::uint32_t background()const{return (std::uint32_t(std::max(0,slide_)*255/20)*0x01010100u)|255u;}
    void advance(){
        blink_=(blink_+1)%30;
        if(slide_<0&&frame_<duration()){++frame_;dirty_=true;}
        if(slide_>=0&&!ready()){++slide_;dirty_=true;}
    }
    void confirm(){
        frame_=duration();slide_=slide_<0?0:20;dirty_=true;
    }
    const ImagePixels& pixels(){
        if(player_&&dirty_){
            try{
                auto& effect=player_->runtime->controllers.at(controller_);
                effect.elapsed=float(frame_);
                player_->runtime->executeControlled(controller_);
                const auto gray=std::uint8_t(background()>>24);
                for(std::size_t i=0;i<screen_.rgba.size();i+=4)
                    screen_.rgba[i]=screen_.rgba[i+1]=screen_.rgba[i+2]=gray;
                // The field renderer is centered on (320,192). The title
                // controller already supplies that translation in its keys.
                player_->drawEffect(controller_,screen_,320+shift(),192);
                dirty_=false;
            }catch(const std::exception& e){fallback(e);}
        }
        return player_?screen_:fallback_;
    }
};
}
