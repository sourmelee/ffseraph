#pragma once
// Walking on a module's map (docs/MODULES.md, M3b): one figure, the map's own
// sheets, the shared field's rules. Every step is decided by the field's rule
// of passing, the way between two squares by its walk position, the view by
// its camera. Nothing of Final Fantasy Dimensions is read.
//
// The game steps 30 times a second (frame_pacing.h); a square is walked in six
// steps, as in the field of Dimensions (measured on its walking fixture).
#include "../image_assets.h"
#include "core/figure.h"
#include "people.h"
#include "field_map.h"
#include "module.h"
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace seraph::neutral {
inline constexpr int walkSteps=6; // steps of the game a square
inline constexpr int dashSteps=(walkSteps+1)/2; // steps a square while dashing on foot (regular FFSeraph parity)
// figures/NAME.png of a module; throws by name when it is missing or not laid out as a figure's sheet (core/figure.h).
ImagePixels figureSheet(const std::filesystem::path& moduleFolder,const std::string& name);
class Walker {
public:
    // The module's first map and the figure of the first character of its
    // party. Throws by name when a sheet is missing or not a sheet.
    explicit Walker(const Module&);
    Walker(const std::filesystem::path& moduleFolder,const ModuleMap&,const Figure&);

    // One step of the game. `direction` is the direction held (0 up, 1 down,
    // 2 left, 3 right), or none. `advanceAnimation` is false for extra sub-steps
    // taken within the same 30 Hz game tick (vehicles with quick > 1).
    // `dash` halves the tile step duration on foot (3 ticks instead of 6) while keeping 30 Hz animation rate.
    void tick(std::optional<unsigned> direction,bool advanceAnimation=true,bool dash=false);
    // The same for a scene: nothing but the map's edge stops who is sent.
    void send(std::optional<unsigned> direction);
    // The view, `width` x `height` dots, the figure in its middle where the
    // map's edges allow.
    ImagePixels render(int width,int height) const {return render(width,height,{},{});}
    // The same with others on the map, and squares changed over the ground.
    ImagePixels render(int width,int height,const std::vector<Shown>&,const std::vector<Patch>&) const;

    // Stands on a square of a level of the map, or on the free one nearest to it when that one is blocked or outside (travel.h).
    void stand(int x,int y,unsigned facing,int level=0);
    // Stands on this very square, walls or none (level -1: on the level it is on); and looks another way, standing.
    void place(int x,int y,unsigned facing,int level=-1);
    void look(unsigned facing) {if(!walking_){facing_=facing&3u;animWalking_=false;animPhase_=0;animFacing_=facing_;pose_=-1;}}
    // Shows a cell of its sheet (core/figure.h) until it walks, looks or is placed again; -1: as it stands.
    void pose(int cell,bool turned) {if(!walking_){pose_=cell;turned_=turned;}}
    // The middle of the picture, in dots of the map; none: the figure's.
    void setMiddle(std::optional<std::array<int,2>> middle) {middle_=middle;}
    // Another figure walks in the place of this one, with its sheet (figureSheet).
    void wear(const Figure& figure,ImagePixels sheet) {figure_=figure;figureSheet_=std::move(sheet);animWalking_=false;animPhase_=0;animFacing_=facing_;}
    // Whether somebody is on a square: nobody walks onto that one. Whom walls do not stop, people do not stop either.
    void setTaken(std::function<bool(int x,int y,int level)> taken) {taken_=std::move(taken);}
    // Whether the figure stands on a square of a level or walks to it.
    bool on(int x,int y,int level) const;
    // The field's rule for a step from a square.
    bool may(int x,int y,unsigned direction,int level) const;
    // Who does not walk but sits in something: it goes where this says, whatever the walls and people say, and lies before the
    // layers over the figures. Empty: on foot.
    void setCrosses(std::function<bool(int x,int y)> crosses) {crosses_=std::move(crosses);}
    // Whether who walks could take a step now: the walls let them, and nobody stands there.
    bool passes(unsigned direction) const;
    // The next step may be taken onto this square whatever is there: something waits on it that one gets into.
    void allow(int x,int y) {allowed_=ModuleMap::Square{x,y};}
    // Walls stop nobody; the map's edge still does.
    void setThroughWalls(bool on) {through_=on;}
    bool throughWalls() const {return through_;}

    int x() const {return x_;}
    int y() const {return y_;}
    int level() const {return level_;}
    // The square before the figure, `by` steps on.
    ModuleMap::Square before(int by=1) const {return map_.next(x_,y_,facing_,level_,by);}
    int pixelX() const {return px_;}
    int pixelY() const {return py_;}
    unsigned facing() const {return facing_;}
    bool walking() const {return walking_;}
    int progress() const {return walking_?elapsed_:0;} // steps of the game on the way to the next square
    bool blocked() const {return blocked_;} // the last step asked for ran into a wall
    int steps() const {return steps_;}      // squares walked
    const ModuleMap& map() const {return map_;}
private:
    ModuleMap map_;
    FieldMap field_;
    Figure figure_;
    std::vector<ImagePixels> sheets_;
    ImagePixels figureSheet_,behind_;
    std::function<bool(int,int,int)> taken_;
    std::function<bool(int,int)> crosses_;
    std::optional<ModuleMap::Square> allowed_;
    int x_=0,y_=0,level_=0,px_=0,py_=0,fromX_=0,fromY_=0,elapsed_=0,stepDuration_=walkSteps,steps_=0;
    int animPhase_=0;          // ticks elapsed in the current walking animation sequence
    int lapsX_=0,lapsY_=0;     // how often one has gone round, for what goes at another pace
    unsigned clock_=0;         // steps of the game on this map
    std::optional<std::array<int,2>> middle_;
    unsigned facing_=1,animFacing_=1;
    int pose_=-1;bool turned_=false;
    bool walking_=false,animWalking_=false,blocked_=false,through_=false,sent_=false;
};
}
