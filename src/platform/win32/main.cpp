#include <Geode/Geode.hpp>
#include <Geode/modify/CCEGLView.hpp>
#include "Touch.h"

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
