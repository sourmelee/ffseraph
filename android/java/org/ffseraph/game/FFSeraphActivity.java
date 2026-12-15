package org.ffseraph.game;

import org.libsdl.app.SDLActivity;

/** SDL's activity, loading SDL2, SDL2_ttf and the game (libmain.so). */
public class FFSeraphActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL2", "SDL2_ttf", "main"};
    }
}
