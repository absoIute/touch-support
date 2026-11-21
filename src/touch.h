#import <AppKit/AppKit.h>
#include <Geode/Geode.hpp>

@interface TouchBridge : NSGestureRecognizer
{
    NSMutableDictionary* m_ids;
    int m_nextId;
}
@end
