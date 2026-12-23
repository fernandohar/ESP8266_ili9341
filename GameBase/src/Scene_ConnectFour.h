#ifndef _SCENE_CONNECTFOUR_H_
#define _SCENE_CONNECTFOUR_H_

#include <Arduino.h>
#include "image_pet_forest.h"
#include "GameScene.h"
#include "GameSceneIds.h"
#include "GameResult.h"
#include "Input.h"
#include "TouchInput.h"
#include "ml/MLGameHooks.h"

// Four in a Row on the classic 7x6 grid: tap a column, a piece drops down it, and
// four in a line wins. Keep the original player IDs for the solver and saves.
// Player one uses red discs, and player two (or CPU) uses yellow discs.

// Rendering is paint-on-change (see AGENTS.md): render() is a no-op and every
// repaint is a single cell, driven from update(). Pieces are inset inside their
// cell, so repainting one cell can never clip its neighbour.
//
// Only the CPU's final choice can slip. Search and simulated replies stay
// deterministic so the scores still describe the strength of each move.
#define CONNECT4_MISTAKE_PCT_EASY 15
#define CONNECT4_MISTAKE_PCT_HARD 4

#define CONNECT4_COLS 7
#define CONNECT4_ROWS 6
#define CONNECT4_CELLS (CONNECT4_COLS * CONNECT4_ROWS)
#define CONNECT4_NEED 4

#define CONNECT4_EMPTY 0
#define CONNECT4_TOTORO 1   // player 1, and the human in a 1P game
#define CONNECT4_SOOT 2     // player 2, and the CPU in a 1P game

#define CONNECT4_CELL 32
#define CONNECT4_BOARD_W (CONNECT4_COLS * CONNECT4_CELL)
#define CONNECT4_BOARD_H (CONNECT4_ROWS * CONNECT4_CELL)
#define CONNECT4_BOARD_X ((SCREENWIDTH - CONNECT4_BOARD_W) / 2)
#define CONNECT4_BOARD_Y 62
#define CONNECT4_HOLE_R 14

// A column is tappable a little above and below the board itself, so aiming at
// the column matters but aiming at a row does not. Kept short enough that the
// pad stops below the turn banner and above the status pill.
#define CONNECT4_TAP_PAD 12

#define CONNECT4_RESULT_Y 266
#define CONNECT4_RESULT_H 44

#define CONNECT4_BTN_W 184
#define CONNECT4_BTN_H 48
#define CONNECT4_BTN_X ((SCREENWIDTH - CONNECT4_BTN_W) / 2)
#define CONNECT4_BTN1_Y 132
#define CONNECT4_BTN2_Y 190
#define CONNECT4_BTN3_Y 248

// Search depth per setting, in plies. Both are even on purpose: this evaluation
// is taken after the side to move has played, so an odd depth scores every leaf
// straight after the CPU's own move and reads as optimistic.
#define CONNECT4_DEPTH_EASY 2
#define CONNECT4_DEPTH_HARD 6

// Worst case measured off-device: ~13.8k leaf evaluations for one depth-6 move,
// which is a fraction of a second and happens only on the CPU's turn, with the
// "thinking" status already on screen.
#define CONNECT4_WIN_SCORE 100000

// Weight of a line of four holding 0..3 of one colour and nothing of the other.
static const int CONNECT4_WINDOW_WEIGHT[4] = { 0, 1, 8, 40 };
#define CONNECT4_CENTER_WEIGHT 3

// One decisive round pays this. A little above Tic-Tac-Toe's 6, since a round
// lasts longer and the CPU actually searches.
#define CONNECT4_WIN_COINS 8

// Frames between steps of the falling piece, in scene ticks (50ms each).
#define CONNECT4_FALL_TICKS 1

enum ConnectFourState {
  C4_STATE_MODE_SELECT,
  C4_STATE_DIFFICULTY_SELECT,
  C4_STATE_PLAYING,
  C4_STATE_WIN,
  C4_STATE_DRAW
};

class Scene_ConnectFour : public GameScene {
  public:
    Scene_ConnectFour(TFT_eSPI *tft) {
      GameScene::_tft = tft;
    }

    void update(boolean isTouching, boolean *needChangeScene, int *nextSceneIndex) {
      const GameInput &input = Input::current();
      unsigned long now = millis();

      if (input.homePressed) {
        *needChangeScene = true;
        *nextSceneIndex = gameExitSceneIndex();
        return;
      }

      bool touchDown = isTouching && !wasTouching && now > suppressTouchUntilMs;

      if (state == C4_STATE_MODE_SELECT || state == C4_STATE_DIFFICULTY_SELECT) {
        if (touchDown) {
          handleModeSelectTouch();
        }
        wasTouching = isTouching;
        return;
      }

      if (state == C4_STATE_WIN || state == C4_STATE_DRAW) {
        if (touchDown) {
          state = C4_STATE_MODE_SELECT;
          suppressTouchUntilMs = now + 250;
          drawModeSelect();
        }
        wasTouching = isTouching;
        return;
      }

      if (dropping) {
        advanceDrop();
        wasTouching = isTouching;
        return;
      }

      // The CPU thinks one tick after the status says so, so the message is on
      // screen before the search stalls the loop.
      if (aiPending) {
        aiPending = false;
        int col = aiChooseColumn(CONNECT4_SOOT, aiDepth);
        if (col >= 0) {
          startDrop(col, CONNECT4_SOOT);
        }
        wasTouching = isTouching;
        return;
      }

      if (touchDown) {
        uint16_t tx = 0;
        uint16_t ty = 0;
        if (getTouchPoint(_tft, &tx, &ty)) {
          handlePlayTouch(tx, ty);
        }
      }
      wasTouching = isTouching;
    }

    void render() {}

    void initScene() {
      buildWindows();
      wasTouching = false;
      suppressTouchUntilMs = millis() + 400;
      numPlayers = 1;
      aiDepth = CONNECT4_DEPTH_EASY;
      state = C4_STATE_MODE_SELECT;
      setBackgroundAsset(&pet_forest);
      drawModeSelect();
    }

    void destroyScene() {
      wasTouching = false;
      dropping = false;
      aiPending = false;
      GameScene::destroyScene();
    }

  private:
    ConnectFourState state = C4_STATE_MODE_SELECT;
    int8_t cells[CONNECT4_CELLS];   // row 0 is the top row, as drawn
    int8_t heights[CONNECT4_COLS];  // pieces stacked in each column
    int8_t turn = CONNECT4_TOTORO;
    int numPlayers = 1;
    int aiDepth = CONNECT4_DEPTH_EASY;

    // Every line of four on the board, as cell indices. Built once at load rather
    // than written out, which keeps it honest about the board dimensions.
    uint8_t windows[70][CONNECT4_NEED];
    int windowCount = 0;

    bool dropping = false;
    int8_t dropCol = 0;
    int8_t dropRow = 0;
    int8_t dropTargetRow = 0;
    int8_t dropPlayer = CONNECT4_EMPTY;
    int8_t fallTick = 0;

    bool aiPending = false;
    int8_t lastCol = -1;
    int8_t lastRow = -1;
    int8_t winCells[CONNECT4_NEED];
    int winCellCount = 0;

    boolean wasTouching = false;
    unsigned long suppressTouchUntilMs = 0;
    unsigned long gameStartMs = 0;
    int moveCount = 0;

    // RGB565 palette shared by the board and signs.
    static constexpr uint16_t ink = 0x2926, recess = 0x420a, pine = 0x19e7;
    static constexpr uint16_t bark = 0x7985, timber = 0xe508, grain = 0xc3e6;
    static constexpr uint16_t honey = 0xfed0, cream = 0xffbd;

    static int16_t cellCX(int col) {
      return CONNECT4_BOARD_X + (int16_t)col * CONNECT4_CELL + CONNECT4_CELL / 2;
    }
    static int16_t cellCY(int row) {
      return CONNECT4_BOARD_Y + (int16_t)row * CONNECT4_CELL + CONNECT4_CELL / 2;
    }

    // ---- Board model ---------------------------------------------------

    void buildWindows() {
      windowCount = 0;
      static const int8_t DIRS[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { 1, -1 } };
      for (int row = 0; row < CONNECT4_ROWS; row++) {
        for (int col = 0; col < CONNECT4_COLS; col++) {
          for (int d = 0; d < 4; d++) {
            int endCol = col + DIRS[d][0] * (CONNECT4_NEED - 1);
            int endRow = row + DIRS[d][1] * (CONNECT4_NEED - 1);
            if (endCol < 0 || endCol >= CONNECT4_COLS ||
                endRow < 0 || endRow >= CONNECT4_ROWS) {
              continue;
            }
            for (int i = 0; i < CONNECT4_NEED; i++) {
              int c = col + DIRS[d][0] * i;
              int r = row + DIRS[d][1] * i;
              windows[windowCount][i] = (uint8_t)(r * CONNECT4_COLS + c);
            }
            windowCount++;
          }
        }
      }
    }

    static int8_t opponentOf(int8_t player) {
      return (player == CONNECT4_TOTORO) ? CONNECT4_SOOT : CONNECT4_TOTORO;
    }

    bool columnOpen(int col) const { return heights[col] < CONNECT4_ROWS; }

    int landingRow(int col) const { return CONNECT4_ROWS - 1 - heights[col]; }

    int dropInto(int col, int8_t player) {
      int row = landingRow(col);
      cells[row * CONNECT4_COLS + col] = player;
      heights[col]++;
      return row;
    }

    void undoDrop(int col) {
      heights[col]--;
      cells[landingRow(col) * CONNECT4_COLS + col] = CONNECT4_EMPTY;
    }

    // Four in a line through (col,row), which is the only place a new one can be.
    bool makesFour(int col, int row, int8_t player) const {
      static const int8_t DIRS[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { 1, -1 } };
      for (int d = 0; d < 4; d++) {
        int run = 1;
        for (int sign = -1; sign <= 1; sign += 2) {
          int c = col + DIRS[d][0] * sign;
          int r = row + DIRS[d][1] * sign;
          while (c >= 0 && c < CONNECT4_COLS && r >= 0 && r < CONNECT4_ROWS &&
                 cells[r * CONNECT4_COLS + c] == player) {
            run++;
            c += DIRS[d][0] * sign;
            r += DIRS[d][1] * sign;
          }
        }
        if (run >= CONNECT4_NEED) {
          return true;
        }
      }
      return false;
    }

    bool boardFull() const {
      for (int col = 0; col < CONNECT4_COLS; col++) {
        if (columnOpen(col)) {
          return false;
        }
      }
      return true;
    }

    // Records the four cells of a completed line so the win can be ringed.
    void captureWinCells(int8_t player) {
      winCellCount = 0;
      for (int w = 0; w < windowCount; w++) {
        int same = 0;
        for (int i = 0; i < CONNECT4_NEED; i++) {
          if (cells[windows[w][i]] == player) {
            same++;
          }
        }
        if (same == CONNECT4_NEED) {
          for (int i = 0; i < CONNECT4_NEED; i++) {
            winCells[i] = (int8_t)windows[w][i];
          }
          winCellCount = CONNECT4_NEED;
          return;
        }
      }
    }

    // ---- CPU -----------------------------------------------------------

    // Heuristic from `player`'s point of view: every line of four that only one
    // colour occupies is worth more the fuller it is, and the centre file is worth
    // a little on its own because more lines pass through it.
    int evaluateFor(int8_t player) const {
      int8_t foe = opponentOf(player);
      int total = 0;
      for (int w = 0; w < windowCount; w++) {
        int mine = 0;
        int theirs = 0;
        for (int i = 0; i < CONNECT4_NEED; i++) {
          int8_t v = cells[windows[w][i]];
          if (v == player) {
            mine++;
          } else if (v == foe) {
            theirs++;
          }
        }
        if (theirs == 0) {
          total += CONNECT4_WINDOW_WEIGHT[mine < 4 ? mine : 3];
        } else if (mine == 0) {
          total -= CONNECT4_WINDOW_WEIGHT[theirs < 4 ? theirs : 3];
        }
      }
      int mid = CONNECT4_COLS / 2;
      for (int row = 0; row < CONNECT4_ROWS; row++) {
        int8_t v = cells[row * CONNECT4_COLS + mid];
        if (v == player) {
          total += CONNECT4_CENTER_WEIGHT;
        } else if (v == foe) {
          total -= CONNECT4_CENTER_WEIGHT;
        }
      }
      return total;
    }

    // Centre-out ordering, which makes alpha-beta cut far more of the tree.
    static int orderedColumn(int i) {
      static const int8_t ORDER[CONNECT4_COLS] = { 3, 2, 4, 1, 5, 0, 6 };
      return ORDER[i];
    }

    int negamax(int depth, int alpha, int beta, int8_t player) {
      bool anyMove = false;
      int best = -CONNECT4_WIN_SCORE * 2;
      for (int i = 0; i < CONNECT4_COLS; i++) {
        int col = orderedColumn(i);
        if (!columnOpen(col)) {
          continue;
        }
        anyMove = true;
        int row = dropInto(col, player);
        if (makesFour(col, row, player)) {
          undoDrop(col);
          // Nothing beats winning, and a sooner win scores higher.
          return CONNECT4_WIN_SCORE + depth;
        }
        int value = (depth <= 1) ? evaluateFor(player)
                                 : -negamax(depth - 1, -beta, -alpha, opponentOf(player));
        undoDrop(col);
        if (value > best) {
          best = value;
        }
        if (best > alpha) {
          alpha = best;
        }
        if (alpha >= beta) {
          break;
        }
      }
      return anyMove ? best : 0;  // full board is a draw
    }

    int aiChooseColumn(int8_t player, int depth) {
      int scores[CONNECT4_COLS];
      int bestScore = -CONNECT4_WIN_SCORE * 4;
      for (int col = 0; col < CONNECT4_COLS; col++) {
        scores[col] = -CONNECT4_WIN_SCORE * 4;
      }
      for (int i = 0; i < CONNECT4_COLS; i++) {
        int col = orderedColumn(i);
        if (!columnOpen(col)) {
          continue;
        }
        int row = dropInto(col, player);
        int value;
        if (makesFour(col, row, player)) {
          value = CONNECT4_WIN_SCORE + depth;
        } else if (depth <= 1) {
          value = evaluateFor(player);
        } else {
          value = -negamax(depth - 1, -CONNECT4_WIN_SCORE * 2,
                           CONNECT4_WIN_SCORE * 2, opponentOf(player));
        }
        undoDrop(col);
        scores[col] = value;
        if (value > bestScore) {
          bestScore = value;
        }
      }
      // On a slip, pick a strictly lower-scored legal move. This can miss a
      // block or a win. If every move ties, use the normal tie-break instead.
      const int chance = depth == CONNECT4_DEPTH_EASY ? CONNECT4_MISTAKE_PCT_EASY
                                                       : CONNECT4_MISTAKE_PCT_HARD;
      int best[CONNECT4_COLS], weaker[CONNECT4_COLS];
      int bestCount = 0, weakerCount = 0;
      for (int col = 0; col < CONNECT4_COLS; col++) {
        if (!columnOpen(col)) continue;
        if (scores[col] == bestScore) best[bestCount++] = col;
        else weaker[weakerCount++] = col;
      }
      if (weakerCount && random(0, 100) < chance) {
        return weaker[random(0, weakerCount)];
      }
      return bestCount ? best[random(0, bestCount)] : -1;
    }

    // ---- Mode select ---------------------------------------------------

    // Bevels stay on the pixel grid. All coordinates below are display pixels.
    void box(int x, int y, int w, int h, uint16_t c) {
      _tft->fillRect(x, y, w, h, c);
    }

    void plank(int x, int y, int w, int h, uint16_t face) {
      box(x + 2, y, w - 4, h, ink);
      box(x, y + 2, w, h - 4, ink);
      box(x + 1, y + 2, w - 2, h - 5, bark);
      box(x + 2, y + 1, w - 4, h - 5, timber);
      box(x + 3, y + 2, w - 6, 2, honey);
      box(x + 4, y + 4, w - 8, h - 10, face);
      for (int px : {x + 7, x + w - 10}) {
        box(px, y + h/2 - 2, 3, 3, ink);
        box(px, y + h/2 - 2, 2, 2, honey);
      }
    }

    void label(const char *text, int y, uint16_t color, int size = 2, int centerX = SCREENWIDTH / 2) {
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextSize(size);
      _tft->setTextColor(color);
      _tft->drawString(text, centerX, y, 1);
      _tft->setTextSize(1);
      _tft->setTextDatum(TL_DATUM);
    }

    // Shared for the player indicator, mode screen, and falling discs.
    void disc(int x, int y, int player) {
      bool red = player == CONNECT4_TOTORO;
      _tft->fillCircle(x, y, 12, ink);
      _tft->fillCircle(x, y, 11, red ? 0x9008 : 0xc303);
      _tft->fillCircle(x, y - 1, 10, red ? 0xe987 : 0xfd44);
      _tft->fillCircle(x, y - 2, 9, red ? 0xfb0a : 0xfec4);
      uint16_t light = red ? 0xfd0e : 0xff94;
      box(x - 5, y - 9, 9, 2, light);
      box(x - 7, y - 7, 3, 3, cream);
      box(x - 4, y - 8, 3, 1, cream);
      box(x + 6, y + 2, 2, 3, light);
      box(x + 4, y + 5, 2, 1, light);
    }

    void drawModeSelect() {
      renderFullScreen();
      plank(16, 16, 208, 60, pine);
      const bool difficulty = state == C4_STATE_DIFFICULTY_SELECT;
      label(difficulty ? "DIFFICULTY" : "FOUR IN A ROW", 38, cream);
      label(difficulty ? "1 PLAYER" : "LINE UP FOUR TO WIN", 58, honey, 1);
      plank(67, 84, 106, 38, timber);
      disc(96, 102, CONNECT4_TOTORO);
      disc(144, 102, CONNECT4_SOOT);
      if (difficulty) {
        drawModeButton(CONNECT4_BTN1_Y, "EASY");
        drawModeButton(CONNECT4_BTN2_Y, "HARD");
        drawModeButton(CONNECT4_BTN3_Y, "BACK");
      } else {
        drawModeButton(CONNECT4_BTN1_Y, "1 PLAYER", "VS COMPUTER");
        drawModeButton(CONNECT4_BTN2_Y, "2 PLAYERS", "PASS AND PLAY");
      }
    }

    void drawModeButton(int16_t y, const char *title, const char *subtitle = nullptr) {
      plank(CONNECT4_BTN_X, y, CONNECT4_BTN_W, CONNECT4_BTN_H, pine);
      label(title, y + (subtitle ? 17 : CONNECT4_BTN_H / 2), cream);
      if (subtitle) label(subtitle, y + 33, honey, 1);
    }

    void handleModeSelectTouch() {
      uint16_t x = 0, y = 0;
      if (!getTouchPoint(_tft, &x, &y) ||
          x < CONNECT4_BTN_X || x >= CONNECT4_BTN_X + CONNECT4_BTN_W) return;

      const bool first = y >= CONNECT4_BTN1_Y && y < CONNECT4_BTN1_Y + CONNECT4_BTN_H;
      const bool second = y >= CONNECT4_BTN2_Y && y < CONNECT4_BTN2_Y + CONNECT4_BTN_H;
      if (state == C4_STATE_MODE_SELECT) {
        if (first) {
          state = C4_STATE_DIFFICULTY_SELECT;
          drawModeSelect();
        } else if (second) {
          numPlayers = 2;
          startGame();
        }
      } else if (first || second) {
        numPlayers = 1;
        aiDepth = first ? CONNECT4_DEPTH_EASY : CONNECT4_DEPTH_HARD;
        startGame();
      } else if (y >= CONNECT4_BTN3_Y && y < CONNECT4_BTN3_Y + CONNECT4_BTN_H) {
        state = C4_STATE_MODE_SELECT;
        drawModeSelect();
      }
    }

    // ---- Gameplay ------------------------------------------------------

    void startGame() {
      for (int i = 0; i < CONNECT4_CELLS; i++) {
        cells[i] = CONNECT4_EMPTY;
      }
      for (int col = 0; col < CONNECT4_COLS; col++) {
        heights[col] = 0;
      }
      turn = CONNECT4_TOTORO;
      dropping = false;
      aiPending = false;
      lastCol = -1;
      lastRow = -1;
      winCellCount = 0;
      moveCount = 0;
      state = C4_STATE_PLAYING;
      gameStartMs = millis();

      renderFullScreen();
      drawBoard();
      drawTurnBanner();
      drawStatusPill("TAP A COLUMN");
      addSound(NOTE_C5, noteDurationMs(16, 800));
    }

    int columnAt(uint16_t x, uint16_t y) const {
      if (y + CONNECT4_TAP_PAD < CONNECT4_BOARD_Y ||
          y > CONNECT4_BOARD_Y + CONNECT4_BOARD_H + CONNECT4_TAP_PAD) {
        return -1;
      }
      if (x < CONNECT4_BOARD_X || x >= CONNECT4_BOARD_X + CONNECT4_BOARD_W) {
        return -1;
      }
      return (x - CONNECT4_BOARD_X) / CONNECT4_CELL;
    }

    void handlePlayTouch(uint16_t x, uint16_t y) {
      // The turn order already keeps this from being reached on the CPU's turn,
      // stated here so a reordering of update() cannot quietly let a tap through.
      if (numPlayers == 1 && turn != CONNECT4_TOTORO) {
        return;
      }
      int col = columnAt(x, y);
      if (col < 0) {
        return;
      }
      if (!columnOpen(col)) {
        SoundPlayer::play(Buzzer::Error);
        return;
      }
      startDrop(col, turn);
    }

    // ---- The falling piece ---------------------------------------------

    void startDrop(int col, int8_t player) {
      dropCol = (int8_t)col;
      dropPlayer = player;
      dropTargetRow = (int8_t)landingRow(col);
      dropRow = 0;
      fallTick = 0;
      dropping = true;
      drawPieceAt(dropCol, dropRow, dropPlayer, false);
      addSound(NOTE_G5, noteDurationMs(32, 500));
      if (dropRow >= dropTargetRow) {
        commitDrop();
      }
    }

    void advanceDrop() {
      if (++fallTick < CONNECT4_FALL_TICKS) {
        return;
      }
      fallTick = 0;
      drawEmptyCell(dropCol, dropRow);
      dropRow++;
      if (dropRow >= dropTargetRow) {
        commitDrop();
        return;
      }
      drawPieceAt(dropCol, dropRow, dropPlayer, false);
    }

    void commitDrop() {
      dropping = false;
      int row = dropInto(dropCol, dropPlayer);
      moveCount++;

      // Move the "latest move" ring off the previous piece and onto this one. The
      // new position has to be recorded first, because drawCell() decides whether
      // to ring a piece by comparing against it.
      int8_t prevCol = lastCol;
      int8_t prevRow = lastRow;
      lastCol = dropCol;
      lastRow = (int8_t)row;
      if (prevCol >= 0) {
        drawCell(prevCol, prevRow);
      }
      drawCell(dropCol, row);
      addSound(NOTE_C4, noteDurationMs(24, 700));

      if (makesFour(dropCol, row, dropPlayer)) {
        endGame(dropPlayer);
        return;
      }
      if (boardFull()) {
        endDraw();
        return;
      }

      turn = opponentOf(dropPlayer);
      drawTurnBanner();
      if (numPlayers == 1 && turn == CONNECT4_SOOT) {
        aiPending = true;
      }
    }

    // ---- Drawing -------------------------------------------------------

    void drawBoard() {
      box(3, 56, 234, 204, ink);
      box(4, 57, 232, 202, bark);
      box(5, 58, 230, 199, timber);
      box(6, 59, 228, 2, honey);
      box(5, 61, 1, 192, honey);
      for (int row = 0; row < CONNECT4_ROWS; row++) {
        for (int col = 0; col < CONNECT4_COLS; col++) drawCell(col, row);
      }
      plank(0, 254, SCREENWIDTH, 12, timber);
    }

    void drawEmptyCell(int col, int row) {
      const int x = cellCX(col), y = cellCY(row);
      box(x - 16, y - 16, 32, 32, timber);
      box(x - 16, y - 16, 32, 1, honey);
      box(x - 16, y + 15, 32, 1, bark);
      box(x - 16, y - 13, 5 + (col * 3 + row) % 6, 1, grain);
      box(x + 9, y + 12, 7, 1, grain);
      box(x - 14, y + 13, 6, 1, honey);
      _tft->fillCircle(x, y, CONNECT4_HOLE_R, honey);
      _tft->fillCircle(x, y - 1, CONNECT4_HOLE_R, bark);
      _tft->fillCircle(x, y, 13, ink);
      _tft->fillCircle(x, y + 2, 11, recess);
    }

    void drawCell(int col, int row) {
      drawPieceAt(col, row, cells[row * CONNECT4_COLS + col],
                  col == lastCol && row == lastRow);
    }

    void drawPieceAt(int col, int row, int8_t who, bool marked) {
      drawEmptyCell(col, row);
      if (who == CONNECT4_EMPTY) return;
      const int x = cellCX(col), y = cellCY(row);
      disc(x, y, who);
      if (marked) _tft->drawCircle(x, y, CONNECT4_HOLE_R, cream);
    }

    void drawTurnBanner() {
      plank(21, 9, 198, 40, pine);
      const bool red = turn == CONNECT4_TOTORO;
      const char *text = numPlayers == 1 ? (red ? "YOUR TURN" : "CPU TURN")
                                         : (red ? "RED TURN" : "YELLOW TURN");
      label(text, 29, cream, 2, 134);
      disc(46, 28, turn);
    }

    void drawStatusPill(const char *text) {
      plank(24, 273, 192, 34, pine);
      label(text, 290, cream);
    }

    void drawResult(const char *msg) {
      plank(12, CONNECT4_RESULT_Y, SCREENWIDTH - 24, CONNECT4_RESULT_H, pine);
      label(msg, CONNECT4_RESULT_Y + 16, honey);
      label("TAP TO PLAY AGAIN", CONNECT4_RESULT_Y + 30, cream, 1);
    }

    void ringWinningLine() {
      for (int i = 0; i < winCellCount; i++) {
        int col = winCells[i] % CONNECT4_COLS;
        int row = winCells[i] / CONNECT4_COLS;
        _tft->drawCircle(cellCX(col), cellCY(row), CONNECT4_HOLE_R, 0x87ff);
        _tft->drawCircle(cellCX(col), cellCY(row), CONNECT4_HOLE_R - 1, 0x87ff);
      }
    }

    uint16_t sessionSeconds() const {
      if (gameStartMs == 0) {
        return 0;
      }
      return (uint16_t)((millis() - gameStartMs) / 1000);
    }

    void endGame(int8_t winner) {
      state = C4_STATE_WIN;
      aiPending = false;
      suppressTouchUntilMs = millis() + 700;
      captureWinCells(winner);
      ringWinningLine();

      const char *msg;
      if (numPlayers == 1) {
        bool playerWon = (winner == CONNECT4_TOTORO);
        msg = playerWon ? "YOU WIN!" : "CPU WINS!";
        GameOutcome outcome = playerWon ? GAME_RESULT_WIN : GAME_RESULT_LOSS;
        GameResult::report(outcome, playerWon ? CONNECT4_WIN_COINS : 0);
        mlLogGameEnd(SCENE_CONNECT_FOUR, outcome, moveCount, aiDepth, sessionSeconds());
      } else {
        msg = (winner == CONNECT4_TOTORO) ? "RED WINS!" : "YELLOW WINS!";
        GameResult::report(GAME_RESULT_NEUTRAL, 0);
        mlLogGameEnd(SCENE_CONNECT_FOUR, GAME_RESULT_NEUTRAL, moveCount, 0,
                     sessionSeconds());
      }
      drawTurnBannerCleared();
      GameResult::present(msg,0,"%d MOVES",int(moveCount));
      SoundPlayer::play(numPlayers == 1 && winner != CONNECT4_TOTORO ? Buzzer::Over : Buzzer::Win);
    }

    void endDraw() {
      state = C4_STATE_DRAW;
      aiPending = false;
      suppressTouchUntilMs = millis() + 700;
      if (numPlayers == 1) {
        GameResult::report(GAME_RESULT_LOSS, 0);
        mlLogGameEnd(SCENE_CONNECT_FOUR, GAME_RESULT_LOSS, moveCount, aiDepth,
                     sessionSeconds());
      } else {
        GameResult::report(GAME_RESULT_NEUTRAL, 0);
        mlLogGameEnd(SCENE_CONNECT_FOUR, GAME_RESULT_NEUTRAL, moveCount, 0,
                     sessionSeconds());
      }
      drawTurnBannerCleared();
      GameResult::present("DRAW",0,"%d MOVES",int(moveCount));
      addSound(NOTE_E4, noteDurationMs(8, 700));
      addSound(NOTE_E4, noteDurationMs(8, 700));
    }

    void drawTurnBannerCleared() {
      plank(21, 9, 198, 40, pine);
      label("FOUR IN A ROW", 29, cream);
    }
};

#endif
