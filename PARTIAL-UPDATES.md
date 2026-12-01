# Partial updates: only the changed parts of the page

A brainstorm, written 2026-11-28. Nothing is built. Nothing is measured.
It is from a read of the code of Archaic and WRP (4.14.5).

## The idea

A web page changes after WRP made its picture: a clock, a chat, a menu that opens.
Archaic then shows an old picture, until a click or a key makes WRP send a whole new one.

The idea: WRP sends only the parts that changed, and Archaic puts them into the picture it has.
It is an old idea for WRP: a table (a grid) of small pictures in the HTML page.
That never worked: old browsers with no CSS put gaps between the pictures.

Archaic draws the pixels itself. So the grid needs no HTML and has no gaps:
a tile is a rectangle in the protocol.

Not in this note: video. That is another topic.

## How it works now

**WRP** (`ismap.go`, `pageconv.go`, `picfmt.go`):

- With slices (`sl=1`), the browser's viewport is as tall as the page (its height + 30).
  The page stays in that viewport between the requests.
- WRP takes one exact PNG of the whole page (in parts, with a clip rectangle), and keeps it.
- A slice is rows `y` up to `y+h` of that picture. WRP makes its colors and dither
  in bands of 64 rows, with 40 rows of margin above (and below, for 2 colors).
- Each new capture clears the kept picture and its map.
- A click (`/map/...?x,y`) or a form: WRP navigates, waits, takes the whole page again,
  and sends new HTML. Also when only a small part of the page changed.
- Keys (`/keys`) go to the page with no new picture. The answer says `page new`
  when the keys started a new page (the loader's id changed).

**Archaic** (`main.c`, `http.c`):

- 4 slots of slices, as decoded pixels (1 bit or 8 bits a pixel). A scroll is local.
- 1 HTTP request at a time (HTTP/1.0, a new connection each).
- When it has nothing to do, it does background work: the slices ahead, the picture test,
  the update. A click or a key stops that work.
- Then it waits for the display's events only (`g_event(&e, 1)`).
- `g_bits` and `g_pix` draw a part of a picture. So a display port needs no new function
  for a small rectangle. The exception is the DMD 5620 (`REMOTE`): the terminal keeps the slices.

**WRP's VNC server** (`vnc.go`, `vncenc.go`; the user's notes `VNC-TODO.md`,
`COPYRECT-BRIEF.md`, `VIDEO-MODE.md` in the WRP folder):

- It gets JPEG frames from Chrome's screencast, and decodes each once.
- It makes a hash of each 64 x 64 tile. Each client gets the tiles that differ from what it has.
  More than 60% changed: one rectangle.
- It finds a scroll (CopyRect), with a tolerance for the JPEG noise.
- It shows a viewport, not the whole page: a scroll happens in the browser.
- It draws its own bar (tabs, address) above the page.
- An HTTP capture stops the screencast while it runs: the two modes share the viewport.
- RFB has pixels of 8, 16 or 32 bits. It has no 1-bit pixels.

## Options

| Option | Pros | Cons |
|---|---|---|
| **A. Changed tiles over HTTP**, as ABM or AB8 | A small step. Slices, the local scroll, ISMAP and WRP's form stay. No display port changes (the DMD 5620 does) | New code in WRP and in Archaic |
| **B. RFB with ABM and AB8 as new encodings** | WRP's VNC loop is used again. Pointer moves and keys are live | Each scroll is a round trip. No slices ahead. A connection stays open on every old TCP stack. The dither must stay in place when the page scrolls |
| **C. Plain RFB client** in Archaic | No change in WRP | 8 bits a pixel at least. Zlib or hextile on a 68000: too slow. A dithered picture is very large in hextile |

**A is the best fit.**

## Option A, as a sketch

**Versions.** WRP counts a version of the kept page. Each tile knows the version of its last change.
Archaic knows the version of each slice it has (a header of the slice's answer).
So WRP keeps nothing for each client.

**The question.** Archaic asks: what changed in rows `y` up to `y+h` since version N?

**The long poll.** WRP answers when something changed (or after a time limit, with "nothing").
Then Archaic asks again, with the new version.

- This is how RFB asks for updates (FramebufferUpdateRequest, incremental).
- Archaic needs no clock: good for the 3B1, Idris and the DMD 5620.
- A slow client asks less often: the flow control is free.
- A click, a key or a scroll closes the connection. WRP sees that, and stops.
- Archaic's wait must then watch the socket too (now it waits for the display only).

**The answer.** A list of rectangles: x, y, w, h, type, length, data.

- 1 bit a pixel: x and w are multiples of 8 (better 16 or 32), so a rectangle is a copy of bytes.
- ABM for the data. ABM3 learns from the picture: a small rectangle gives it nothing to learn from.
- Too much changed: "get the slice again".
- The page's height changed: "page new", as `/keys` says. Archaic then sends St, as now.

**WRP's side.**

- It takes a PNG of only the frame's rows (a clip), when Archaic asks. The PNG is exact:
  no JPEG noise, so no tolerance (the VNC path needs one).
- It puts the new rows into the kept page. So a slice that Archaic gets later is current,
  and the map stays good.
- It compares the pixels after the colors and the dither (see Issues).
- Other ways to know that something changed, not as good:
  the screencast (its frame would be as tall as the page, and it is JPEG);
  a MutationObserver in the page (it does not see canvas, video or CSS animation).

**Archaic's side.**

- It copies each rectangle into the slice's pixels, and draws it if it is in the frame.
- A rectangle on two slices is cut in two.
- A slice that is not in the frame gets old. When it scrolls in, Archaic asks for its changes.

## Gains, the largest first

1. **A click or keys on the same page** (a menu, a check box, "show more", a typed letter):
   only the changed tiles, not a new slice. Now a slice is 5 to 40 KB and takes seconds
   on an old computer. For this, WRP must know that the click started no new page
   (as `/keys` knows it), and then send no new HTML.
2. **Content that loads late** shows by itself. Now it stays out of the picture.
3. **Live content**: clocks, scores, chat.
4. **Typed text shows as small updates.** This could take the place of the new picture
   after a pause (`-r`), and it would work on the slow systems too.
5. **Fewer "Unable to find map" errors**: the picture stays the same one.

## Issues

- **Dither.** Floyd-Steinberg is not local: a small change moves dots to the right and below,
  down to the end of the band's reach (about 100 rows). So WRP must compare the pixels
  after the dither, not before. Modes n, and text in 2p, are local: small updates.
  Modes d: larger updates.
- **The page's height changes** (content comes in above): all rows below move.
  A new picture is necessary, as now. Later, maybe a CopyRect.
- **Motion all the time**: ads, carousels, a blinking caret. It needs a limit (bytes, rate),
  an off switch, and auto-off on a slow computer or line (as `-r` has).
- **The whole page is "visible"** in the tall viewport: all its animations run.
  WRP captures only the frame's rows, so this costs Chrome's CPU, not the line.
- **DMD 5620**: the terminal needs a new command for a rectangle in a slot.
  At 450 bytes a second, maybe leave it out.
- **One browser**: two clients on one WRP break each other, as now.
- **A wrong tile stays wrong**, if WRP thinks the client has it right.
  The version of each tile guards against that; a check of the whole frame from time to time helps too.
- **Hover and drag**: ISMAP sends only clicks. Pointer moves are a later step.
- **Other old browsers**: no gain. With no JavaScript they can't ask for a part.

## Measure first, before any code

- How long does a screenshot of only the frame's rows take, on a tall page?
- How large are real updates (a typed letter, a clock, a menu that opens), in 2p, 2d and 216n?
- How much does a new connection for each request cost on netd (Idris), STinG and MacTCP?

## Steps, if it is built

1. Measure (see above).
2. A click or keys on the same page: the answer is the changed tiles.
3. The long poll: live content.
4. Pointer moves (hover, drag). The DMD 5620.

## Open question

Which gain is more important: live content, or faster clicks and typing on the same page?
Step 2 or step 3 comes first by that answer.
