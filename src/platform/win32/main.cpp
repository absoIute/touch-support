#include <Geode/Geode.hpp>
#include "Geode/cocos/platform/win32/CCEGLView.h"
#include "Touch.h"

#include <Geode/modify/CCEGLView.hpp>

using namespace geode::prelude;

struct TouchHooks : public Modify<TouchHooks, CCEGLView>
{
    void setupWindow(CCRect rect)
    {
        this->CCEGLView::setupWindow(rect);
        setupWindowProc();
    }
};

$on_mod(Loaded)
{
    setupHooks();
    setupWindowProc();
}
