#include <objc/runtime.h>
#include "Geode/loader/Log.hpp"
#import "touch.h"

$on_game(Loaded)
{
    static Class eaglViewClass = objc_getClass("EAGLView");

    id view = [eaglViewClass sharedEGLView];
    NSWindow* window = [view window];
    if (!window)
    {
        geode::log::error("Could not setup gesture recogniser");
        return;
    }

    [window.contentView addGestureRecognizer:[TouchBridge new]];
}