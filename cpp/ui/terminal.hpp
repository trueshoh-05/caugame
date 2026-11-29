// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// The terminal itself: raw keyboard input (no Enter needed), screen size, drawing and waiting.
// Windows and macOS/Linux do this differently; the #ifdef in terminal.cpp picks the right code.
#pragma once
#include <string>

namespace term {

void enableRaw();    // keys arrive one by one, without echo
void restore();      // back to normal terminal mode
// Returns -1 when no key is waiting. Arrow keys come back as 1000 + 'A'..'D' (up, down, right, left).
int readKey();
bool size(int& cols, int& rows);
void write(const std::string& s);
void clear();
void hideCursor(bool hide);
void sleepMs(int ms);
// Wait for any key (bot mode: just pause briefly).
int waitKey(bool bot, int botMs = 600);

}  // namespace term
