# 1. One window contract, over the wire of each desktop

2026-12-28. Accepted.

## Context

thoth, puka, jalwa and cyrius-doom each had a Wayland client, begun as copies of puka's and grown apart: only thoth's had
a pointer and key repeat, only puka's gave ids back and survived a full socket, only cyrius-doom's had two buffers. Each
of the four had a half for setu beside it. abacus would have been the fifth. dhancha, the toolkit, speaks setu
and refuses Wayland for good.

## Decision

- **A library of its own**, below the toolkit. It knows pixels and input and no widgets, so programs without a toolkit can
  have it, and dhancha stays as it is.
- **One contract**, and no function that only one desktop has. What a desktop lacks is passed over, and `cyl_has` says so.
- **Every key has both numbers.** The four programs think in Linux's numbers, dhancha in USB usages. Neither has to change.
- **Everything is in the window's record.** The clients had dozens of globals each, which made a second window, and a
  test with a window of its own, impossible.
- **The size changes when the program says so.** An event asks, `cyl_resize` takes it. Pixels that change size under a
  program that is drawing are a crash.
- **Two buffers, and new memory for each size.** One buffer is torn; one that is resized in place changes under the desktop.
- **Events are a queue of one kind of record**, not a mask of flags with a queue for each: their order is kept, so a
  click after a motion is where the motion went.

## Consequences

- A program copies nothing on Wayland, and once on setu, as setu's client did before.
- cylander depends on setu, and so it does not compile where setu does not.
- The four programs keep their clients until each is moved over, which is for each to decide.
- [ADR 002](002-a-window-for-the-graphics-card.md) adds a window without pixels, behind the same contract for all the rest.
