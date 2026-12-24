#ifndef RESOLVE_INPUT_H
#define RESOLVE_INPUT_H

// Takes a path to a .vpk, .self, or .velf file and returns a path to a
// real .velf file on disk ready for your existing loader.
// For .vpk/.self inputs this writes a temp file (kept on disk — no
// cleanup flag yet). For .velf (or anything else), returns a copy of
// the original path unchanged.
// Caller must free() the returned string. Returns NULL on failure.
char *resolve_to_velf_path(const char *input_path);

#endif
