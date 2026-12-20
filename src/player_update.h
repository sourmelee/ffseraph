#pragma once
#include <memory>
#include <optional>
#include <string>

struct SDL_Window;
namespace seraph {
struct UpdatePrompt {
    std::string text;
    bool offer = false;
    bool error = false;
};

class PlayerUpdate {
#ifdef SERAPH_NO_PLAYER_UPDATE
public:
    explicit PlayerUpdate(bool) {}
    std::optional<UpdatePrompt> nextPrompt() { return {}; }
    void respond(bool) {}
    void poll(SDL_Window*) {}
#else
    struct State;
    std::shared_ptr<State> state_;
public:
    explicit PlayerUpdate(bool enabled);
    std::optional<UpdatePrompt> nextPrompt();
    void respond(bool install);
    void poll(SDL_Window*);
#endif
};
}
