# 2. A window for the graphics card, with libwayland as its carrier

2027-01-01. Accepted.

## Context

kiran's games are drawn by the graphics card, by soorat through mabda and wgpu-native. To hand their pictures over as pixels
was measured at 15 ms for 1280 x 720 and 23 ms for 1920 x 1080, and a frame has 16.7. The maintainer decided on 2027-01-01 that
they get their window from cylander all the same, and not by a client of kiran's own.

A graphics library shows its pictures through a `wl_display*` and a `wl_surface*` of libwayland's: Vulkan has no other way in. A
surface belongs to the connection that it was made on, so no second connection can draw into it. cylander has a socket of its own
and promises to need no libwayland and no C.

## The ways there are

| | Why, or why not |
|---|---|
| A second client, written with libwayland's listeners, as mabda's `wlclient` is | It works. But every event, key, wheel, cursor and the clipboard would be there twice, and come to differ: what the four programs before cylander had |
| **libwayland only carries the messages** | Taken. What is said and what it means stays in `src/wayland.cyr`. 25 KB of source, and nothing for anybody else |
| Both on one connection: libwayland for the surface, our socket code for the rest | Two that write and read one stream, and give numbers to objects that have to be without gaps. Neither knows of the other |
| cylander in the middle, between libwayland and the desktop | Every message twice through the program, its numbers changed and its descriptors passed on, also those of the driver. More code than the window |
| No libwayland: pictures as `linux-dmabuf` over our own socket | The best one day. It needs a graphics library that draws into memory that can be given away, and wgpu-native has no such call |

## Decision

- **A request is put together as before, word for word, and then given to libwayland**, which has one call for all of them
  (`wl_proxy_marshal_array_flags`). An event comes by one function for all of them (`wl_proxy_add_dispatcher`) and is put back into
  the wire's words, for the code that reads them already. The window's record has the six functions of another carrier, or 0.
- **libwayland is found in the running process**, by the C library's own `dlopen`. It is not linked, so nobody needs it who does not
  ask. The loader's list of libraries (`DT_DEBUG`) says where that is; `/proc/self/maps`, which mabda reads, would do as well, but it
  has to be told by the name of a file.
- **A bundle of its own**, `dist/cylander-gpu.cyr`, behind `dist/cylander.cyr`.
- **Whoever waits says so first** (`wl_display_prepare_read`), also in `cyl_wait`. The driver reads the same connection, and some do
  it in a thread. Without it a program can sleep while its key lies in the queue, which one of the tests shows.
- **Holding the pointer and the full screen are for both kinds of window.** They are Wayland's and not the card's.

## Consequences

- Both windows are tested by the same tests, and say the same word for word before libwayland's own desktop.
- It needs a process with C's library, x86_64 as of today: cyrius makes no linkable objects for aarch64.
- There are interfaces that libwayland does not bring, and `src/gpu.cyr` has to describe them as wayland-scanner would. A test compares
  the two. Who adds a request to `src/wayland.cyr` adds it there as well.
- A version is asked for only as far as this libwayland knows it: 1.20 has no wheel in 120ths, and would end the connection for one.
- A program that does not ask has one comparison with 0 for each request and each read, and nothing of libwayland. `scripts/gates.sh` looks for that.
