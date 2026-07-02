#import <Cocoa/Cocoa.h>
#include <serenitty/window.hpp>
#include <serenitty/screen.hpp>
#include <serenitty/parser.hpp>

#include <dispatch/dispatch.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <termios.h>

using namespace serenitty;

static const CGFloat kFontSize = 14.0;
static void setWinsize(int fd, std::size_t rows, std::size_t cols);

@interface TerminalView : NSView
{
    Screen *m_screen;
    Parser *m_parser;
    int m_masterFd;
    NSFont *m_font;
    CGFloat m_charWidth;
    CGFloat m_lineHeight;
    NSTimer *m_cursorTimer;
    BOOL m_cursorVisible;
}
- (instancetype)initWithFrame:(NSRect)frame screen:(Screen *)screen parser:(Parser *)parser masterFd:(int)masterFd;
- (BOOL)acceptsFirstResponder;
- (void)keyDown:(NSEvent *)event;
- (void)drawRect:(NSRect)dirtyRect;
- (void)windowResized;
- (void)appendData:(const void *)data length:(size_t)len;
 - (void)setFrameSize:(NSSize)newSize;
@end

@implementation TerminalView

- (instancetype)initWithFrame:(NSRect)frame screen:(Screen *)screen parser:(Parser *)parser masterFd:(int)masterFd
{
    self = [super initWithFrame:frame];
    if (!self)
        return nil;
    m_screen = screen;
    m_parser = parser;
    m_masterFd = masterFd;
    m_font = [NSFont fontWithName:@"SF Mono" size:kFontSize];
    if (!m_font)
        m_font = [NSFont fontWithName:@"Menlo" size:kFontSize];
    if (!m_font)
        m_font = [NSFont fontWithName:@"Monaco" size:kFontSize];
    if (!m_font)
        m_font = [NSFont userFixedPitchFontOfSize:kFontSize];
    NSString *probe = @"W";
    NSDictionary *probeAttrs = @{ NSFontAttributeName: m_font };
    CGSize probeSize = [probe sizeWithAttributes:probeAttrs];
    m_charWidth = probeSize.width;
    m_lineHeight = ceil(m_font.ascender + fabs(m_font.descender) + m_font.leading);

    m_cursorVisible = YES;
    m_cursorTimer = [NSTimer scheduledTimerWithTimeInterval:0.5 target:self selector:@selector(toggleCursor:) userInfo:nil repeats:YES];
    return self;
}

- (void)toggleCursor:(NSTimer *)t
{
    m_cursorVisible = !m_cursorVisible;
    [self setNeedsDisplay:YES];
}

- (void)dealloc
{
    if (m_cursorTimer)
    {
        [m_cursorTimer invalidate];
        m_cursorTimer = nil;
    }
}

- (BOOL)acceptsFirstResponder { return YES; }

- (BOOL)becomeFirstResponder { return YES; }

- (void)mouseDown:(NSEvent *)event
{
    [[self window] makeFirstResponder:self];
    [super mouseDown:event];
}

- (void)keyDown:(NSEvent *)event
{
    NSString *s = event.characters;
    NSLog(@"[Serenitty] keyDown: %@", s);
    if (!s)
        return;
    NSData *d = [s dataUsingEncoding:NSUTF8StringEncoding];
    if (d.length > 0)
    {
        const char *buf = (const char *)d.bytes;
        ssize_t r = ::write(m_masterFd, buf, d.length);
        (void)r;
    }
}

- (void)drawRect:(NSRect)dirtyRect
{
    NSGraphicsContext *ctx = [NSGraphicsContext currentContext];
    [ctx saveGraphicsState];

    NSColor *bgColor = [NSColor colorWithCalibratedRed:30.0/255.0 green:30.0/255.0 blue:30.0/255.0 alpha:1.0];
    [bgColor setFill];
    NSRectFill(self.bounds);

    CGFloat lineHeight = m_lineHeight;
    CGFloat charWidth = m_charWidth;

    std::vector<std::vector<Cell>> cells;
    m_screen->getVisible(cells);

    NSColor *defaultFg = [NSColor colorWithCalibratedRed:220.0/255.0 green:220.0/255.0 blue:220.0/255.0 alpha:1.0];
    NSColor *cursorColor = defaultFg;

    NSDictionary *baseAttrs = @{ NSFontAttributeName: m_font, NSForegroundColorAttributeName: defaultFg };

    for (size_t r = 0; r < cells.size(); ++r)
    {
        for (size_t c = 0; c < cells[r].size(); ++c)
        {
            const Cell &cell = cells[r][c];
            NSRect cellRect = NSMakeRect((CGFloat)c * charWidth, self.bounds.size.height - (CGFloat)(r + 1) * lineHeight, charWidth, lineHeight);

            NSColor *fg = defaultFg;
            if (cell.attr.fg != 7)
            {
                switch (cell.attr.fg)
                {
                    case 0: fg = [NSColor colorWithCalibratedWhite:0 alpha:1.0]; break;
                    case 1: fg = [NSColor redColor]; break;
                    case 2: fg = [NSColor colorWithCalibratedRed:0.0 green:0.8 blue:0.0 alpha:1.0]; break;
                    case 3: fg = [NSColor colorWithCalibratedRed:0.8 green:0.8 blue:0.0 alpha:1.0]; break;
                    case 4: fg = [NSColor blueColor]; break;
                    case 5: fg = [NSColor magentaColor]; break;
                    case 6: fg = [NSColor cyanColor]; break;
                    default: fg = defaultFg; break;
                }
            }

            NSDictionary *attrs = @{ NSFontAttributeName: m_font, NSForegroundColorAttributeName: fg };

            char ch = cell.ch;
            if (ch == '\0')
                ch = ' ';
            NSString *s = [[NSString alloc] initWithBytes:&ch length:1 encoding:NSUTF8StringEncoding];
            if (!s)
                s = @" ";

            [s drawInRect:cellRect withAttributes:attrs];
        }
    }

    if (m_cursorVisible)
    {
        std::size_t crow = m_screen->cursorRow();
        std::size_t ccol = m_screen->cursorCol();
        if (crow < cells.size() && ccol < (cells.empty() ? 0 : cells[0].size()))
        {
            NSRect curRect = NSMakeRect((CGFloat)ccol * charWidth, self.bounds.size.height - (CGFloat)(crow + 1) * lineHeight, charWidth, lineHeight);
            [cursorColor setFill];
            NSRectFill(curRect);
            const Cell &cell = cells[crow][ccol];
            char ch = cell.ch;
            if (ch == '\0') ch = ' ';
            NSString *s = [[NSString alloc] initWithBytes:&ch length:1 encoding:NSUTF8StringEncoding];
            if (!s) s = @" ";
            NSDictionary *invAttrs = @{ NSFontAttributeName: m_font, NSForegroundColorAttributeName: bgColor };
            [s drawInRect:curRect withAttributes:invAttrs];
        }
    }

    [ctx restoreGraphicsState];
}

- (void)windowResized
{
}

- (void)setFrameSize:(NSSize)newSize
{
    [super setFrameSize:newSize];
    if (m_screen == nullptr)
        return;
    std::size_t cols = std::max<NSUInteger>(1, (NSUInteger)floor(newSize.width / m_charWidth));
    std::size_t rows = std::max<NSUInteger>(1, (NSUInteger)floor(newSize.height / m_lineHeight));
    m_screen->resize(rows, cols);
    if (m_masterFd >= 0)
    {
        setWinsize(m_masterFd, rows, cols);
    }
    [self setNeedsDisplay:YES];
}

- (void)appendData:(const void *)data length:(size_t)len
{
    m_parser->feed((const char *)data, len);
    dispatch_async(dispatch_get_main_queue(), ^{
        [self setNeedsDisplay:YES];
    });
}

@end

struct Window::Impl
{
    NSWindow *window;
    TerminalView *view;
    Screen *screen;
    Parser *parser;
    dispatch_source_t source;
    int masterFd;
    Impl(std::size_t rows, std::size_t cols)
    {
        screen = new Screen(rows, cols);
        parser = new Parser(*screen);
        window = nil;
        view = nil;
        source = nullptr;
        masterFd = -1;
    }
    ~Impl()
    {
        if (source)
            dispatch_source_cancel(source);
        if (window)
            [window close];
        delete parser;
        delete screen;
    }
};

Window::Window(std::size_t rows, std::size_t cols) noexcept
{
    m_impl = new Impl(rows, cols);
}

Window::~Window() noexcept
{
    delete m_impl;
}

static void setWinsize(int fd, std::size_t rows, std::size_t cols)
{
    struct winsize ws{};
    ws.ws_row = (unsigned short)rows;
    ws.ws_col = (unsigned short)cols;
    ioctl(fd, TIOCSWINSZ, &ws);
}

void Window::run(int ptyMasterFd)
{
    m_impl->masterFd = ptyMasterFd;

    @autoreleasepool {
        [NSApplication sharedApplication];
        NSLog(@"[Serenitty] NSApplication sharedApplication created");
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        [NSApp activateIgnoringOtherApps:YES];
        NSLog(@"[Serenitty] NSApp activation policy set and app activated");

        CGFloat charWidth = 8.0;
        CGFloat charHeight = 16.0;
        CGFloat width = charWidth * m_impl->screen->cols();
        CGFloat height = charHeight * m_impl->screen->rows();

        NSRect frame = NSMakeRect(100, 100, width, height);
        NSUInteger style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable;
        m_impl->window = [[NSWindow alloc] initWithContentRect:frame styleMask:style backing:NSBackingStoreBuffered defer:NO];
        m_impl->window.title = @"Serenitty";

        m_impl->view = [[TerminalView alloc] initWithFrame:frame screen:m_impl->screen parser:m_impl->parser masterFd:ptyMasterFd];
        [m_impl->window setContentView:m_impl->view];
        [m_impl->view setFrameSize:frame.size];
        [m_impl->window makeKeyAndOrderFront:nil];
        [NSApp activateIgnoringOtherApps:YES];
        [m_impl->window makeFirstResponder:m_impl->view];
        NSLog(@"[Serenitty] Window created and ordered front");

        int fd = ptyMasterFd;
        dispatch_queue_t q = dispatch_get_main_queue();
        m_impl->source = dispatch_source_create(DISPATCH_SOURCE_TYPE_READ, fd, 0, q);
        size_t bufsize = 8192;
        dispatch_source_set_event_handler(m_impl->source, ^{
            @autoreleasepool {
                char buffer[8192];
                ssize_t n = ::read(fd, buffer, bufsize);
                if (n > 0)
                {
                    [m_impl->view appendData:buffer length:(size_t)n];
                }
                else if (n == 0)
                {
                    dispatch_source_cancel(m_impl->source);
                }
            }
        });
        dispatch_resume(m_impl->source);

        setWinsize(fd, m_impl->screen->rows(), m_impl->screen->cols());

        NSLog(@"[Serenitty] Entering NSApp run loop");

        int nullfd = ::open("/dev/null", O_RDWR);
        if (nullfd >= 0)
        {
            dup2(nullfd, STDIN_FILENO);
            dup2(nullfd, STDOUT_FILENO);
            dup2(nullfd, STDERR_FILENO);
            if (nullfd > 2)
                ::close(nullfd);
        }

        [NSApp run];
    }
}

void Window::postInput(const char *data, std::size_t len) noexcept
{
    if (m_impl && m_impl->masterFd >= 0)
    {
        ::write(m_impl->masterFd, data, len);
    }
}
