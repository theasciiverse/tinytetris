#include <chrono>
#include <ctime>
#include <curses.h>
#include <locale.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define make_dir(p) _mkdir(p)
#else
#define make_dir(p) mkdir((p), 0755)
#endif

// block layout is: {w-1,h-1}{x0,y0}{x1,y1}{x2,y2}{x3,y3} (two bits each)
int x = 431424, y = 598356, r = 427089, px = 247872, py = 799248, pr,
    c = 348480, p = 615696, tick, board[20][10],
    block[7][4] = {{x, y, x, y},
                   {r, p, r, p},
                   {c, c, c, c},
                   {599636, 431376, 598336, 432192},
                   {411985, 610832, 415808, 595540},
                   {px, py, px, py},
                   {614928, 399424, 615744, 428369}},
    score = 0;

// Asciiverse: where the box sits (centred), the best score and where it is
// kept, and the session log (TINYTETRIS_LOG=path)
int oy, ox, panel, best = 0, frames = 0;
char best_path[1024];
FILE *log_file;

void log_line(const char *fmt, ...) {
  if (!log_file) {
    return;
  }
  va_list ap;
  va_start(ap, fmt);
  static auto start = std::chrono::steady_clock::now();
  fprintf(log_file, "%8.2f ",
          std::chrono::duration<double>(std::chrono::steady_clock::now() -
                                        start).count());
  vfprintf(log_file, fmt, ap);
  fputc('\n', log_file);
  fflush(log_file);
  va_end(ap);
}

// extract a 2-bit number from a block entry
int NUM(int x, int y) { return 3 & block[p][x] >> y; }

// create a new piece, don't remove old one (it has landed and should stick)
void new_piece() {
  y = py = 0;
  p = rand() % 7;
  r = pr = rand() % 4;
  x = px = rand() % (10 - NUM(r, 16));
  log_line("piece %d turn %d column %d", p, r, x);
}

// draw the board and score
void frame() {
  for (int i = 0; i < 20; i++) {
    move(oy + 1 + i, ox + 1); // otherwise the box won't draw
    for (int j = 0; j < 10; j++) {
      board[i][j] && attron(A_REVERSE | COLOR_PAIR(board[i][j]));
      printw("  ");
      attroff(A_REVERSE | COLOR_PAIR(board[i][j]));
    }
  }
  move(oy + 21, ox + 1);
  printw("Score: %d", score);
  if (panel) {
    mvprintw(oy + 4, ox + 26, "%-8d", best > score ? best : score);
  }
  refresh();
}

// Asciiverse: the state folder, as the other catalog titles keep it:
// $XDG_STATE_HOME/tinytetris, else ~/.local/state/tinytetris
// (~/Library/Application Support/tinytetris on macOS,
// %LOCALAPPDATA%\tinytetris on Windows)
void make_dirs(char *path) {
  for (char *q = path + 1; *q; q++) {
    if (*q == '/' || *q == '\\') {
      char k = *q;
      *q = '\0';
      make_dir(path);
      *q = k;
    }
  }
  make_dir(path);
}

void load_best() {
  char dir[900];
  const char *xdg = getenv("XDG_STATE_HOME");
  const char *home = getenv("HOME");
#ifdef _WIN32
  const char *local = getenv("LOCALAPPDATA");
  if (local && local[0]) {
    snprintf(dir, sizeof dir, "%s\\tinytetris", local);
  } else
#endif
  if (xdg && xdg[0] == '/') {
    snprintf(dir, sizeof dir, "%s/tinytetris", xdg);
  } else if (home && home[0]) {
#ifdef __APPLE__
    snprintf(dir, sizeof dir, "%s/Library/Application Support/tinytetris",
             home);
#else
    snprintf(dir, sizeof dir, "%s/.local/state/tinytetris", home);
#endif
  } else {
    return;
  }
  make_dirs(dir);
  snprintf(best_path, sizeof best_path, "%s/best", dir);
  FILE *f = fopen(best_path, "r");
  if (f) {
    if (fscanf(f, "%d", &best) != 1 || best < 0) {
      best = 0;
    }
    fclose(f);
  }
}

void save_best() {
  FILE *f = best_path[0] ? fopen(best_path, "w") : NULL;
  if (f) {
    fprintf(f, "%d\n", best);
    fclose(f);
  }
}

// Asciiverse: centre the box (and the panel beside it, when it fits) and
// draw everything that does not change from frame to frame
void layout() {
  panel = COLS >= 40;
  int w = panel ? 40 : 22;
  oy = LINES > 22 ? (LINES - 22) / 2 : 0;
  ox = COLS > w ? (COLS - w) / 2 : 0;
  erase();
  if (LINES < 22 || COLS < 22) {
    mvprintw(0, 0, "tinytetris needs a terminal of 22x22");
    mvprintw(1, 0, "(this one is %dx%d)", COLS, LINES);
  }
  for (int i = 0; i < 22; i++) {
    mvaddch(oy + i, ox, i == 0 ? ACS_ULCORNER : i == 21 ? ACS_LLCORNER : ACS_VLINE);
    mvaddch(oy + i, ox + 21, i == 0 ? ACS_URCORNER : i == 21 ? ACS_LRCORNER : ACS_VLINE);
  }
  mvhline(oy, ox + 1, ACS_HLINE, 20);
  mvhline(oy + 21, ox + 1, ACS_HLINE, 20);
  if (panel) {
    attron(A_BOLD);
    mvprintw(oy + 1, ox + 26, "tinytetris");
    attroff(A_BOLD);
    mvprintw(oy + 3, ox + 26, "best");
    mvprintw(oy + 8, ox + 26, "a  <-  left");
    mvprintw(oy + 9, ox + 26, "d  ->  right");
    mvprintw(oy + 10, ox + 26, "w  ^   turn");
    mvprintw(oy + 11, ox + 26, "s  v   drop");
    mvprintw(oy + 12, ox + 26, "q      quit");
  }
  log_line("layout %dx%d box at %d,%d", COLS, LINES, ox, oy);
}

// set the value fo the board for a particular (x,y,r) piece
void set_piece(int x, int y, int r, int v) {
  for (int i = 0; i < 8; i += 2) {
    board[NUM(r, i * 2) + y][NUM(r, (i * 2) + 2) + x] = v;
  }
}

// move a piece from old (p*) coords to new
void update_piece() {
  set_piece(px, py, pr, 0);
  set_piece(px = x, py = y, pr = r, p + 1);
}

// remove line(s) from the board if they're full
void remove_line() {
  for (int row = y; row <= y + NUM(r, 18); row++) {
    c = 1;
    for (int i = 0; i < 10; i++) {
      c *= board[row][i];
    }
    if (!c) {
      continue;
    }
    for (int i = row - 1; i >= 0; i--) {
      memcpy(&board[i + 1][0], &board[i][0], sizeof board[0]);
    }
    memset(&board[0][0], 0, sizeof board[0]);
    score++;
    log_line("line cleared, score %d", score);
  }
}

// check if placing p at (x,y,r) will be a collision
int check_hit(int x, int y, int r) {
  if (y + NUM(r, 18) > 19) {
    return 1;
  }
  set_piece(px, py, pr, 0);
  c = 0;
  for (int i = 0; i < 8; i += 2) {
    board[y + NUM(r, i * 2)][x + NUM(r, (i * 2) + 2)] && c++;
  }
  set_piece(px, py, pr, p + 1);
  return c;
}

// slowly tick the piece y position down so the piece falls
int do_tick() {
  if (++tick > 30) {
    tick = 0;
    if (check_hit(x, y + 1, r)) {
      if (!y) {
        return 0;
      }
      log_line("landed at column %d row %d", x, y);
      remove_line();
      new_piece();
    } else {
      y++;
      update_piece();
    }
  }
  return 1;
}

// Asciiverse: a snapshot of the game once a second for the session log
void log_state() {
  int top = 20;
  for (int i = 19; i >= 0; i--) {
    for (int j = 0; j < 10; j++) {
      if (board[i][j]) {
        top = i;
      }
    }
  }
  log_line("state score %d best %d piece %d at %d,%d turn %d stack top row %d",
           score, best, p, x, y, r, top);
}

// main game loop with wasd input checking; returns 0 to quit, 1 when the
// game is over
int runloop() {
  while (do_tick()) {
    napms(10);
    if (++frames % 100 == 0) {
      log_state();
    }
    if ((c = getch()) != ERR) {
      log_line("key %d", c);
    }
    if (c == KEY_RESIZE) {
#ifdef PDCURSES
      resize_term(0, 0);
#endif
      layout();
    }
    if ((c == 'a' || c == KEY_LEFT) && x > 0 && !check_hit(x - 1, y, r)) {
      x--;
    }
    if ((c == 'd' || c == KEY_RIGHT) && x + NUM(r, 16) < 9 &&
        !check_hit(x + 1, y, r)) {
      x++;
    }
    if (c == 's' || c == KEY_DOWN || c == ' ') {
      while (!check_hit(x, y + 1, r)) {
        y++;
        update_piece();
      }
      log_line("dropped at column %d row %d", x, y);
      remove_line();
      new_piece();
    }
    if (c == 'w' || c == KEY_UP) {
      ++r %= 4;
      while (x + NUM(r, 16) > 9) {
        x--;
      }
      if (check_hit(x, y, r)) {
        x = px;
        r = pr;
      }
    }
    if (c == 'q') {
      log_line("quit, score %d", score);
      return 0;
    }
    update_piece();
    frame();
  }
  return 1;
}

// Asciiverse: the end of a game, shown in the box: the score, a new best,
// and r to play again or q to quit
int game_over() {
  int new_best = score > best;
  if (new_best) {
    best = score;
    save_best();
  }
  log_line("game over, score %d best %d%s", score, best,
           new_best ? " (new best)" : "");
  timeout(-1);
  for (;;) {
    frame();
    for (int i = 7; i <= 14; i++) {
      mvprintw(oy + i, ox + 1, "%20s", "");
    }
    attron(A_BOLD);
    mvprintw(oy + 8, ox + 6, "GAME  OVER");
    attroff(A_BOLD);
    mvprintw(oy + 10, ox + 3, "%d line%s", score, score == 1 ? "" : "s");
    if (new_best) {
      mvprintw(oy + 11, ox + 3, "a new best!");
    } else {
      mvprintw(oy + 11, ox + 3, "best %d", best);
    }
    mvprintw(oy + 13, ox + 3, "r again   q quit");
    refresh();
    c = getch();
    log_line("key %d", c);
    if (c == KEY_RESIZE) {
#ifdef PDCURSES
      resize_term(0, 0);
#endif
      layout();
    } else if (c == 'r' || c == 'R' || c == '\n' || c == ' ') {
      timeout(0);
      return 1;
    } else if (c == 'q' || c == 'Q' || c == 27) {
      return 0;
    }
  }
}

// init curses and start runloop
int main() {
  const char *log_path = getenv("TINYTETRIS_LOG");
  if (log_path && log_path[0]) {
    log_file = fopen(log_path, "a");
  }
  log_line("tinytetris starts");
  load_best();
  srand(time(0));
  setlocale(LC_ALL, "");
  initscr();
  start_color();
  // colours indexed by their position in the block
  for (int i = 1; i < 8; i++) {
    init_pair(i, i, 0);
  }
  noecho();
  keypad(stdscr, TRUE);
  timeout(0);
  curs_set(0);
  layout();
  do {
    memset(board, 0, sizeof board);
    score = tick = 0;
    log_line("new game, best %d", best);
    new_piece();
  } while (runloop() && game_over());
  endwin();
  if (score > best) {
    best = score;
    save_best();
  }
  printf("tinytetris: %d line%s, best %d\n", score, score == 1 ? "" : "s",
         best);
  log_line("tinytetris ends");
}
