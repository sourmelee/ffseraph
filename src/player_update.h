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
    struct State;
    std::shared_ptr<State> state_;
public:
    explicit PlayerUpdate(bool enabled);
    std::optional<UpdatePrompt> nextPrompt();
    void respond(bool install);
    void poll(SDL_Window*);
};
}
