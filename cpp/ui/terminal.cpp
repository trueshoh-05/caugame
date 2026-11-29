// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
#include "ui/terminal.hpp"

#include <chrono>
#include <cstdio>
#include <thread>

#ifdef _WIN32
#include <conio.h>
#ifndef NOMINMAX
#define NOMINMAX  // keep windows.h from defining min/max macros
#endif
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace term {

#ifdef _WIN32
void enableRaw() {
  HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
  DWORD mode = 0;
  if (GetConsoleMode(out, &mode)) SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
  SetConsoleOutputCP(CP_UTF8);
}
void restore() {}
int readKey() {
  if (!_kbhit()) return -1;
  int c = _getch();
  if (c == 0 || c == 224) {
    int a = _getch();
    if (a == 72) return 1000 + 'A';
    if (a == 80) return 1000 + 'B';
    if (a == 77) return 1000 + 'C';
    if (a == 75) return 1000 + 'D';
    return -1;
  }
  return c;
}
bool size(int& cols, int& rows) {
  CONSOLE_SCREEN_BUFFER_INFO info;
  if (!GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) return false;
  cols = info.srWindow.Right - info.srWindow.Left + 1;
  rows = info.srWindow.Bottom - info.srWindow.Top + 1;
  return true;
}
#else
termios saved;
bool rawOn = false;
void enableRaw() {
  if (!isatty(STDIN_FILENO)) return;
  tcgetattr(STDIN_FILENO, &saved);
  termios t = saved;
  t.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
  t.c_cc[VMIN] = 0;
  t.c_cc[VTIME] = 0;
  tcsetattr(STDIN_FILENO, TCSANOW, &t);
  rawOn = true;
}
void restore() {
  if (rawOn) tcsetattr(STDIN_FILENO, TCSANOW, &saved);
  rawOn = false;
}
int readByte() {
  unsigned char c;
  return read(STDIN_FILENO, &c, 1) == 1 ? c : -1;
}
int readKey() {
  int c = readByte();
  if (c != 27) return c;
  int a = readByte();
  if (a != '[') return 27;
  int b = readByte();
  if (b >= 'A' && b <= 'D') return 1000 + b;
  return -1;
}
bool size(int& cols, int& rows) {
  winsize w{};
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) != 0 || w.ws_col == 0) return false;
  cols = w.ws_col;
  rows = w.ws_row;
  return true;
}
#endif

void write(const std::string& s) {
  std::fwrite(s.data(), 1, s.size(), stdout);
  std::fflush(stdout);
}
void clear() { write("\x1b[2J\x1b[H"); }
void hideCursor(bool hide) { write(hide ? "\x1b[?25l" : "\x1b[?25h"); }
void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

int waitKey(bool bot, int botMs) {
  if (bot) { sleepMs(botMs); return '\n'; }
  for (;;) {
    int k = readKey();
    if (k >= 0) return k;
    sleepMs(15);
  }
}

}  // namespace term
