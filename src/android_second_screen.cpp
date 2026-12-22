#include "android_second_screen.h"
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <jni.h>
#include <algorithm>
#include <cstring>
#include <mutex>

namespace seraph::android {
namespace {
std::mutex lock;
ANativeWindow* window=nullptr;           // guarded by lock, also while posting
std::optional<SecondSurfaceChange> change;
std::vector<SecondTouch> touches;
}
std::optional<SecondSurfaceChange> takeSecondSurfaceChange(){
    std::lock_guard<std::mutex> hold(lock);
    auto out=change;change.reset();
    return out;
}
bool postSecondSurface(const void* pixels,int pitch,int width,int height){
    // Held while copying, so surfaceDestroyed waits for the copy to end.
    std::lock_guard<std::mutex> hold(lock);
    if(!window)return false;
    ANativeWindow_Buffer buffer{};
    if(ANativeWindow_lock(window,&buffer,nullptr)!=0)return false;
    const int rows=std::min(height,buffer.height),bytes=std::min(width,buffer.width)*4;
    for(int y=0;y<rows;++y)
        std::memcpy(static_cast<char*>(buffer.bits)+std::size_t(y)*buffer.stride*4,static_cast<const char*>(pixels)+std::size_t(y)*pitch,std::size_t(bytes));
    ANativeWindow_unlockAndPost(window);
    return true;
}
std::vector<SecondTouch> takeSecondTouches(){
    std::lock_guard<std::mutex> hold(lock);
    std::vector<SecondTouch> out;out.swap(touches);
    return out;
}
}

using namespace seraph::android;
extern "C" JNIEXPORT void JNICALL Java_org_ffseraph_game_FFSeraphActivity_nativeSecondSurface(
    JNIEnv* env,jclass,jobject surface,jint width,jint height){
    std::lock_guard<std::mutex> hold(lock);
    if(window){ANativeWindow_release(window);window=nullptr;}
    if(surface&&width>0&&height>0){
        window=ANativeWindow_fromSurface(env,surface);
        if(window&&ANativeWindow_setBuffersGeometry(window,width,height,WINDOW_FORMAT_RGBA_8888)!=0){
            ANativeWindow_release(window);window=nullptr;
        }
    }
    change=window?SecondSurfaceChange{width,height}:SecondSurfaceChange{};
    touches.clear();
}
extern "C" JNIEXPORT void JNICALL Java_org_ffseraph_game_FFSeraphActivity_nativeSecondTouch(
    JNIEnv*,jclass,jint action,jfloat x,jfloat y){
    std::lock_guard<std::mutex> hold(lock);
    if(touches.size()<256)touches.push_back({int(action),float(x),float(y)});
}
