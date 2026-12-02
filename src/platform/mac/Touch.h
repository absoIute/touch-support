#import <AppKit/AppKit.h>

@interface TouchBridge : NSGestureRecognizer
{
    NSMutableDictionary* m_ids;
    int m_nextId;
}
@end
