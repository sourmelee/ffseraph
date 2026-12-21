#pragma once
// Shared title screen rows (app shell). Rows appear only when they can do
// something, in the Windows frontend's order. Frontends map a row index to a
// TitleRow with titleRows() and act on that, never on a raw index.
#include <string>
#include <vector>

namespace seraph {
enum class TitleRow {newGame,loadGame,options,resume,quickSave,recovery,loadState,quit,more,back,saveTransfer};
struct TitleState {
    bool hasGame=false;       // A session is running behind the title.
    bool hasQuickSave=false;  // A Quick Save file exists.
    bool quickSaveValid=true; // ...and belongs to this game data.
    bool hasRecovery=false;   // An automatic checkpoint can be resumed.
    bool replayStates=false;  // Windows desktop only: legacy Replay States (.ffs), never ported.
    bool saveTransfer=false;
};
inline std::vector<TitleRow> titleRows(const TitleState& s) {
    std::vector<TitleRow> rows{TitleRow::newGame,TitleRow::loadGame,TitleRow::options};
    if(s.hasGame)rows.push_back(TitleRow::resume);
    if(s.hasQuickSave)rows.push_back(TitleRow::quickSave);
    if(s.hasRecovery)rows.push_back(TitleRow::recovery);
    if(s.replayStates)rows.push_back(TitleRow::loadState);
    rows.push_back(TitleRow::quit);
    return rows;
}
inline std::string titleLabel(TitleRow row,const TitleState& s) {
    switch(row) {
    case TitleRow::newGame:return "New Game";
    case TitleRow::loadGame:return "Load Game";
    case TitleRow::options:return "Options";
    case TitleRow::resume:return "Resume";
    case TitleRow::quickSave:return s.quickSaveValid?"Continue Quick Save":"Quick Save unavailable";
    case TitleRow::recovery:return "Resume Field Recovery";
    case TitleRow::loadState:return "Load State";
    case TitleRow::more:return "More";
    case TitleRow::back:return "Back";
    case TitleRow::saveTransfer:return "Save Transfer";
    default:return "Quit";
    }
}
// Group the existing commands for the SDL player. The research frontend
// retains its flat order and legacy Replay States indices.
inline std::vector<TitleRow> playerTitleRows(const TitleState& s,bool more){
    if(more){
        std::vector<TitleRow> rows{TitleRow::options};
        if(s.saveTransfer)rows.push_back(TitleRow::saveTransfer);
        if(s.hasRecovery)rows.push_back(TitleRow::recovery);
        rows.push_back(TitleRow::quit);
        rows.push_back(TitleRow::back);
        return rows;
    }
    std::vector<TitleRow> rows;
    if(s.hasGame)rows.push_back(TitleRow::resume);
    if(s.hasQuickSave)rows.push_back(TitleRow::quickSave);
    rows.insert(rows.end(),{TitleRow::newGame,TitleRow::loadGame,TitleRow::more});
    return rows;
}
inline std::vector<std::string> titleLabels(const TitleState& s) {
    std::vector<std::string> labels;
    for(const auto row:titleRows(s))labels.push_back(titleLabel(row,s));
    return labels;
}
}
