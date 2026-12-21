/* openstep.m - Archaic's display for OPENSTEP 4.2 (and its AppKit on
 * NeXTSTEP 4): a window that shows fb.c's screen in memory, drawn into
 * the window with NSDrawBitmap (Display PostScript's image operator).
 * The colors: as many as the window server shows (its depth).
 *
 * Tested on OPENSTEP 4.2 for Intel, on a 32-bit screen.
 * Built without a nib: the menu (Info, Hide, Quit) is made here.
 * Keys: the characters as typed; Return, Backspace, Tab, Esc and
 * Ctrl+letter. Page Up and Page Down scroll a window, the up and down
 * arrows a quarter of it (E_SCROLL). The right button is button 3.
 * Command-Q and the close button quit. g_fd() is -1: the window server
 * is a Mach port, not a file.
 *
 * Archaic draws its own scroll bar (g_bar 1).
 *
 * The Workspace starts a program with arguments of its own
 * (-MachLaunch port n, -NXOpen file ...): main() here takes them away
 * and calls Archaic's main(), which mkopenstep compiles as
 * archaic_main. A program started from the Workspace has no WRP in its
 * environment either: with no $WRP, main() takes WRP's address from the
 * user's defaults (defaults write Archaic WRP 192.168.1.10:8080).
 */
#import <AppKit/AppKit.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include "fb.h"

#define NQ 64
static Event evq[NQ];		/* events from AppKit, not given yet */
static int qin, qout;
static NSWindow *win;
static NSView *view;
static id del;
static unsigned char *rgb;	/* a row band of fb as 3 bytes a pixel */
static long rgbn;		/* its size */

int g_bar = 1;

int archaic_main P((int argc, char **argv));
extern char **environ;

/* OPENSTEP's libc has no putenv: a new environ with s at its end */
static void addenv(s)
char *s;
{
	static char **ne;
	int n;

	for (n = 0; environ[n]; ++n)
		;
	ne = (char **)malloc((n + 2) * sizeof *ne);
	if (!ne)
		return;
	memcpy(ne, environ, n * sizeof *ne);
	ne[n] = s;
	ne[n + 1] = 0;
	environ = ne;
}

int main(argc, argv)
int argc;
char **argv;
{
	static char *av[64];
	int i, n = 0;

	for (i = 0; i < argc && n < 63; ++i) {
		if (i > 0 && strcmp(argv[i], "-MachLaunch") == 0) {
			i += 2;		/* its port and a number */
			continue;
		}
		if (i > 0 && (strncmp(argv[i], "-NX", 3) == 0 ||
			strncmp(argv[i], "-NS", 3) == 0)) {
			++i;		/* and its value */
			continue;
		}
		av[n++] = argv[i];
	}
	av[n] = 0;
	if (!getenv("WRP")) {
		static char env[300];
		NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
		NSString *wrp = [[NSUserDefaults standardUserDefaults]
			stringForKey:@"WRP"];

		if (wrp && [wrp cStringLength] > 0 &&
			[wrp cStringLength] < sizeof env - 5) {
			strcpy(env, "WRP=");
			[wrp getCString:env + 4];
			addenv(env);
		}
		[pool release];
	}
	return archaic_main(n, av);
}

static void put(type, x, y, k)
int type, x, y, k;
{
	Event *e;

	if ((qin + 1) % NQ == qout)
		return;
	e = &evq[qin];
	e->type = type;
	e->x = x;
	e->y = y;
	e->w = fbw;
	e->h = fbh;
	e->key = k;
	qin = (qin + 1) % NQ;
}

/* scroll y units (S_STEP, S_PAGE), down if y > 0: added to the last
 * event if that is a scroll of the same units not taken yet */
static void scrl(y, unit)
int y, unit;
{
	Event *e;

	if (qin != qout) {
		e = &evq[(qin + NQ - 1) % NQ];
		if (e->type == E_SCROLL && e->key == unit) {
			e->y += y;
			return;
		}
	}
	put(E_SCROLL, 0, y, unit);
}

/* the window has a new size: a new screen in memory */
static void resized()
{
	NSRect r = [view bounds];
	int w = (int)r.size.width, h = (int)r.size.height;

	if (w == fbw && h == fbh)
		return;
	if (fb_size(w, h) < 0) {
		put(E_QUIT, 0, 0, 0);
		return;
	}
	put(E_SIZE, 0, 0, 0);
}

/* draws fb's x0 <= x < x1, y0 <= y < y1 (rows from the top) */
static void drawfb(x0, y0, x1, y1)
int x0, y0, x1, y1;
{
	unsigned char *planes[5];
	unsigned char *d;
	unsigned int *s, p;
	long need;
	int w = x1 - x0, h = y1 - y0, x, y;

	if (w <= 0 || h <= 0)
		return;
	need = (long)w * h * 3;
	if (need > rgbn) {
		if (rgb)
			free(rgb);
		rgb = (unsigned char *)malloc(need);
		rgbn = rgb ? need : 0;
		if (!rgb)
			return;
	}
	d = rgb;
	for (y = y0; y < y1; ++y) {
		s = fb + (long)y * fbw + x0;
		for (x = 0; x < w; ++x) {
			p = *s++;
			*d++ = p >> 16;
			*d++ = p >> 8;
			*d++ = p;
		}
	}
	planes[0] = rgb;
	planes[1] = planes[2] = planes[3] = planes[4] = 0;
	/* the view is not flipped: its y goes up; the picture's first row
	 * is the top of the rectangle */
	NSDrawBitmap(NSMakeRect(x0, fbh - y1, w, h), w, h, 8, 3, 24, w * 3,
		NO, NO, NSDeviceRGBColorSpace, (const unsigned char *const *)planes);
}

@interface ArchaicView : NSView
@end

@implementation ArchaicView
- (BOOL)isOpaque { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)ev { return YES; }

- (void)drawRect:(NSRect)r
{
	int x0, y0, x1, y1;

	if (!fb) {
		[[NSColor whiteColor] set];
		NSRectFill(r);
		return;
	}
	x0 = (int)r.origin.x;
	x1 = (int)(r.origin.x + r.size.width + 0.999);
	y0 = fbh - (int)(r.origin.y + r.size.height + 0.999);
	y1 = fbh - (int)r.origin.y;
	if (x0 < 0) x0 = 0;
	if (y0 < 0) y0 = 0;
	if (x1 > fbw) x1 = fbw;
	if (y1 > fbh) y1 = fbh;
	drawfb(x0, y0, x1, y1);
}

- (void)keyDown:(NSEvent *)ev
{
	NSString *s = [ev characters];
	unsigned i;
	int c;

	if ([ev modifierFlags] & NSCommandKeyMask)
		return;
	for (i = 0; i < [s length]; ++i) {
		c = [s characterAtIndex:i];
		switch (c) {
		case NSPageUpFunctionKey:
			scrl(-1, S_PAGE);
			continue;
		case NSPageDownFunctionKey:
			scrl(1, S_PAGE);
			continue;
		case NSUpArrowFunctionKey:
			scrl(-1, S_STEP);
			continue;
		case NSDownArrowFunctionKey:
			scrl(1, S_STEP);
			continue;
		case 3:			/* Enter on the keypad */
			c = '\r';
			break;
		case NSDeleteFunctionKey:
			c = 0177;
			break;
		}
		if (c < 0400)
			put(E_KEY, 0, 0, c);
	}
}

- (void)click:(NSEvent *)ev button:(int)b
{
	NSPoint p = [self convertPoint:[ev locationInWindow] fromView:nil];

	put(E_DOWN, (int)p.x, fbh - 1 - (int)p.y, b);
}

- (void)mouseDown:(NSEvent *)ev
{
	[self click:ev button:([ev modifierFlags] & NSControlKeyMask) ? 3 : 1];
}

- (void)rightMouseDown:(NSEvent *)ev { [self click:ev button:3]; }
@end

@interface ArchaicDelegate : NSObject
@end

@implementation ArchaicDelegate
- (BOOL)windowShouldClose:(id)w
{
	put(E_QUIT, 0, 0, 0);
	return NO;
}

- (void)windowDidResize:(NSNotification *)n { resized(); }
- (void)quit:(id)sender { put(E_QUIT, 0, 0, 0); }

- (void)info:(id)sender
{
	NSRunAlertPanel(@"Archaic", @"A client of WRP, the Web Rendering Proxy.\n"
		@"github.com/tenox7/archaic", @"OK", nil, nil);
}

- (BOOL)applicationShouldTerminate:(id)sender
{
	put(E_QUIT, 0, 0, 0);
	return NO;
}
@end

/* the NeXT menu: Info, Hide, Quit */
static void menus()
{
	NSMenu *bar = [[NSMenu alloc] initWithTitle:@"Archaic"];

	[[bar addItemWithTitle:@"Info..." action:@selector(info:)
		keyEquivalent:@""] setTarget:del];
	[bar addItemWithTitle:@"Hide" action:@selector(hide:)
		keyEquivalent:@"h"];
	[[bar addItemWithTitle:@"Quit" action:@selector(quit:)
		keyEquivalent:@"q"] setTarget:del];
	[NSApp setMainMenu:bar];
	[bar release];
}

int g_open(geom, w, h)
char *geom;
int *w, *h;
{
	NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
	NSRect r, vis, fr;
	int gw = 800, gh = 600, x = 0, y = 0, f;

	[NSApplication sharedApplication];
	del = [[ArchaicDelegate alloc] init];
	[NSApp setDelegate:del];
	menus();
	[NSApp finishLaunching];

	f = fb_geom(geom, &gw, &gh, &x, &y);
	if (gw < 200)
		gw = 200;
	if (gh < 100)
		gh = 100;
	r = NSMakeRect(0, 0, gw, gh);
	win = [[NSWindow alloc] initWithContentRect:r
		styleMask:NSTitledWindowMask | NSClosableWindowMask |
			NSMiniaturizableWindowMask | NSResizableWindowMask
		backing:NSBackingStoreBuffered defer:NO];
	if (!win) {
		[pool release];
		return -1;
	}
	[win setTitle:@"Archaic"];
	if (f & 2) {
		/* X11's place: from the top left (or right, or bottom) */
		vis = [[NSScreen mainScreen] frame];
		fr = [win frame];
		[win setFrameTopLeftPoint:NSMakePoint(
			f & 4 ? NSMaxX(vis) - fr.size.width - x : NSMinX(vis) + x,
			f & 8 ? NSMinY(vis) + y + fr.size.height : NSMaxY(vis) - y)];
	} else
		[win center];
	view = [[ArchaicView alloc] initWithFrame:r];
	[view setAutoresizingMask:NSViewWidthSizable | NSViewHeightSizable];
	[win setContentView:view];
	[win setDelegate:del];
	[win makeFirstResponder:view];
	if (fb_size(gw, gh) < 0) {
		[pool release];
		return -1;
	}
	[win makeKeyAndOrderFront:nil];
	[pool release];
	*w = gw;
	*h = gh;
	return 0;
}

/* the window server's colors: 2 to the bits of its pixels (of gray,
 * or of all three colors) */
long g_colors()
{
	NSWindowDepth d = [win depthLimit];
	long b;

	if (d == 0)
		d = [NSWindow defaultDepthLimit];
	b = NSBitsPerPixelFromDepth(d);
	if (NSNumberOfColorComponents(NSColorSpaceFromDepth(d)) < 3)
		b = NSBitsPerSampleFromDepth(d);
	else if (b > 24)
		b = 3 * NSBitsPerSampleFromDepth(d);
	return b < 1 ? 2L : b > 24 ? 1L << 24 : 1L << b;
}

void g_close()
{
	NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];

	[win setDelegate:nil];
	[win orderOut:nil];
	[win close];
	win = nil;
	view = nil;
	[pool release];
}

/* the title is ISO 8859-1, the first 256 characters of Unicode */
void g_title(s)
char *s;
{
	NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
	static unichar u[256];
	int n;

	for (n = 0; s[n] && n < 255; ++n)
		u[n] = (unsigned char)s[n];
	[win setTitle:[NSString stringWithCharacters:u length:n]];
	[pool release];
}

void g_flush()
{
	NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];

	if (fbx0 < fbx1 && view) {
		[view lockFocus];
		drawfb(fbx0, fby0, fbx1, fby1);
		[view unlockFocus];
		fb_done();
		[win flushWindow];
	}
	[[NSDPSContext currentContext] flush];
	[pool release];
}

int g_fd()
{
	return -1;
}

/* a clock in milliseconds (for the spinner) */
long g_ms()
{
	struct timeval tv;

	gettimeofday(&tv, (struct timezone *)0);
	return tv.tv_sec * 1000L + tv.tv_usec / 1000;
}

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

int g_event(e, wait)
Event *e;
int wait;
{
	NSAutoreleasePool *pool;
	NSEvent *ev;
	NSDate *until;

	for (;;) {
		if (qout != qin) {
			e->type = evq[qout].type;
			e->x = evq[qout].x;
			e->y = evq[qout].y;
			e->w = evq[qout].w;
			e->h = evq[qout].h;
			e->key = evq[qout].key;
			qout = (qout + 1) % NQ;
			return 1;
		}
		pool = [[NSAutoreleasePool alloc] init];
		until = !wait ? [NSDate distantPast] : wait == 2 ?
			[NSDate dateWithTimeIntervalSinceNow:0.1] :
			[NSDate distantFuture];
		ev = [NSApp nextEventMatchingMask:NSAnyEventMask untilDate:until
			inMode:NSDefaultRunLoopMode dequeue:YES];
		if (ev)
			[NSApp sendEvent:ev];
		[pool release];
		if (!ev && qout == qin)
			return 0;
	}
}
