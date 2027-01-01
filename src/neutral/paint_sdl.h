#pragma once
// Puts a laid-out page of a module's menu (pages.h) into the window, on the
// canvas FFSeraph's own menus are drawn on (../page_canvas.h): the same
// windows, letters, hand and marks in the three looks. A module's own look
// brings its frame, its hand and its inks instead.
#include "../page_style.h"
#include "core/look.h"
#include <SDL.h>
#include <array>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace seraph::neutral {
class PagePainter {
public:
    // `fonts`: the folder with PixelMplus12-Regular.ttf and the fonts the player can choose.
    // `customFont`: optional user-provided font.ttf beside saves (auto-loaded when present).
    PagePainter(SDL_Renderer*,const std::filesystem::path& fonts,const std::filesystem::path& customFont={});
    ~PagePainter();
    PagePainter(const PagePainter&)=delete;
    PagePainter& operator=(const PagePainter&)=delete;

    bool ready() const;                      // the reference font is there
    std::vector<std::string> fonts() const;  // by name, the reference first
    // A module's own look: draws a window of width x height units at x, y, `scale` dots a unit, from a place in the window.
    struct Own {
        Look look;
        std::function<void(int x,int y,int width,int height,int scale,int originX,int originY)> window;
    };
    struct Setting {
        int look=0,font=0,percent=100; // look: of FFSeraph's three; with `own` the family of layouts it follows
        int family=0;                  // 0 xbox, 1 playstation, 2 nintendo (buttons::Family)
        int colorPreset=0;             // 0 default, 1.. custom window gradient preset for FFSeraph looks
        bool animations=true;          // menu page fade / window motion animations
        const Own* own=nullptr;
        const ImagePixels* hand=nullptr; // points at the chosen line; without one, or with a pointer, a bar marks it
        bool pointer=false,pad=false;
        double clock=0;                  // milliseconds since the player last did something
        int safeMargin=0;                // UI safe margin from Display settings
    };
    // Notify the painter that the displayed menu page changed (triggers subtle page fade when animations are enabled).
    void pageChanged(std::uint64_t pageKey);
    // Draw a compact banner/overlay text box in screen space (used for FPS overlay and toasts).
    void overlayBox(int outputWidth,int outputHeight,int x,int y,const std::string& text,bool rightAlign=false);
    // What a page is to be laid out for, in an output of so many dots. Valid until the next call.
    PartyPageStyle begin(int width,int height,const Setting&);
    // `over`: what is in the output already stays around the page's windows.
    void paint(const FieldMenuPresentation&,bool over=false);
    // A point of the output in the page's units.
    std::array<double,2> toPage(double x,double y) const;
    void capture(const std::filesystem::path& bmp); // the output as a picture, for tools
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
