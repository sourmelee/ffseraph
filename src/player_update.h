#pragma once
#include <memory>

struct SDL_Window;
namespace seraph {
class PlayerUpdate {
    struct State;
    std::shared_ptr<State> state_;
public:
    explicit PlayerUpdate(bool enabled);
    void poll(SDL_Window*);
};
}
