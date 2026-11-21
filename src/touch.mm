#import "touch.h"

using namespace geode::prelude;

namespace
{
    constexpr std::size_t MAX_TOUCHES = 5;

    template <std::size_t N>
    struct TouchEvent
    {
        std::array<int, N> id;
        std::array<float, N> x;
        std::array<float, N> y;

        constexpr auto size() const { return N; }
    };

    using TouchFunc = void (CCEGLViewProtocol::*)(int, int*, float*, float*, double);
}

@implementation TouchBridge
- (instancetype)init
{
    if ((self = [super initWithTarget:nil action:nil]))
    {
        m_ids = [[NSMutableDictionary alloc] init];
        m_nextId = 1;
    }
    return self;
}

- (void)forward:(NSEvent*)e phase:(NSTouchPhase)phase func:(TouchFunc)func
{
    NSView* app_view = [self view];
    CCSize frame = CCEGLView::get()->getFrameSize();
    NSSize bounds = app_view.bounds.size;

    TouchEvent<MAX_TOUCHES> events;
    NSSet<NSTouch*>* touches = [e touchesMatchingPhase:phase inView:app_view];
    auto count = std::min(events.size(), static_cast<std::size_t>(touches.count));

    for (std::size_t i = 0; i < count; ++i)
    {
        NSTouch* touch = touches.allObjects[i];

        id key = touch.identity;
        NSNumber* tid = m_ids[key];
        if (!tid)
        {
            tid = @(m_nextId++);
            m_ids[key] = tid;
        }

        NSPoint p = [touch locationInView:app_view];

        events.id[i] = tid.intValue;
        events.x[i] = p.x * frame.width  / bounds.width;
        events.y[i] = (app_view.isFlipped ? p.y : bounds.height - p.y) * frame.height / bounds.height;
    }

    if (phase & (NSTouchPhaseEnded | NSTouchPhaseCancelled))
    {
        for (NSTouch* touch in touches)
            [m_ids removeObjectForKey:touch.identity];
    }

    if (count)
        (CCEGLView::get()->*func)(count, events.id.data(), events.x.data(), events.y.data(), e.timestamp);
}

- (void)touchesBeganWithEvent:(NSEvent*)e
{
    [self forward:e phase:NSTouchPhaseBegan func:&CCEGLViewProtocol::handleTouchesBegin];
    if (self.state == NSGestureRecognizerStatePossible && m_ids.count > 0)
        self.state = NSGestureRecognizerStateBegan;
    else if (self.isTracking)
        self.state = NSGestureRecognizerStateChanged;
}

- (void)touchesMovedWithEvent:(NSEvent*)e
{
    [self forward:e phase:NSTouchPhaseMoved func:&CCEGLViewProtocol::handleTouchesMove];
    if (self.isTracking)
        self.state = NSGestureRecognizerStateChanged;
}

- (void)touchesEndedWithEvent:(NSEvent*)e
{
    [self forward:e phase:NSTouchPhaseEnded func:&CCEGLViewProtocol::handleTouchesEnd];
    [self finishTouches:e];
}

- (void)touchesCancelledWithEvent:(NSEvent*)e
{
    [self forward:e phase:NSTouchPhaseCancelled func:&CCEGLViewProtocol::handleTouchesCancel];
    [self finishTouches:e];
}

- (void)finishTouches:(NSEvent*)e
{
    if (m_ids.count == 0 && self.isTracking)
        self.state = NSGestureRecognizerStateEnded;
}

- (void)reset
{
    [m_ids removeAllObjects];
    [super reset];
}

- (void)dealloc
{
    [m_ids release];
    [super dealloc];
}

- (BOOL)isTracking
{
    return self.state == NSGestureRecognizerStateBegan || self.state == NSGestureRecognizerStateChanged;
}

@end
