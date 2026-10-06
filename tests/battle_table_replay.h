#pragma once
#include "oracle_data.h"
#include "battle_tables.h"
namespace table_test {
inline seraph::Bytes hex(const std::string& s) {
    if(s.size()%2) throw std::runtime_error("Odd loader hex");seraph::Bytes b;
    auto nib=[](char c) {if(c>='0'&&c<='9') return c-'0';if(c>='a'&&c<='f') return c-'a'+10;throw std::runtime_error("Invalid loader hex");};
    for(std::size_t i=0;i<s.size();i+=2) b.data.push_back(std::uint8_t(nib(s[i])*16+nib(s[i+1])));return b;
}
inline void replay(const oracle::Node& v) {
    const auto body=hex(v.at("body").string()),expected=hex(v.at("struct").string());const auto& which=v.at("which").string();
    seraph::Bytes actual;
    if(which=="item") actual=seraph::decodeBattleItem(body).view().bytes();
    else if(which=="magic") actual=seraph::decodeBattleMagic(body).view().bytes();
    else if(which=="monster") actual=seraph::decodeBattleMonster(body).view().bytes();
    else throw std::runtime_error("Unknown original loader kind");
    if(actual.data!=expected.data) throw std::runtime_error("Native "+which+" loader differs from original ARM image");
}
}
