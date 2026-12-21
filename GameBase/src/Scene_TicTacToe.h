#ifndef _SCENE_TICTACTOE_H_
#define _SCENE_TICTACTOE_H_

#include <Arduino.h>
#include "GameScene.h"
#include "GameSceneIds.h"
#include "GameResult.h"
#include "Input.h"
#include "ml/MLGameHooks.h"
#include "SpriteSheet.h"
#include "TouchInput.h"
#include "image_pet_forest.h"
#include "sprite_ttt_grid.h"

// Coins awarded for a decisive Tic-Tac-Toe result (player win in 1P, or any
// winner in 2P). A draw is a consolation loss.
#define TTT_WIN_COINS 6
#include "sprite_ttt_tokens.h"

// The wood lattice and transparent pieces share the home forest background.
#define TTT_EMPTY 0
#define TTT_X 1   // Cat Bus  -> token region 1
#define TTT_O 2   // Mei      -> token region 0

// Per-move chance (%) the AI "fumbles" a key rule: independently rolled for
// taking its own win and for blocking the player, so a sharp player can now win
// instead of only ever drawing. 0 = perfect heuristic, 100 = ignores win/block.
#define TTT_AI_MISTAKE_CHANCE 35

#define TTT_TOKEN_REGION_MEI 0
#define TTT_TOKEN_REGION_CATBUS 1

#define TTT_BOARD_X 15
#define TTT_BOARD_Y 62
#define TTT_BOARD_SIZE SPRITE_TTT_GRID_WIDTH
#define TTT_CELL (TTT_BOARD_SIZE / 3)
static const int16_t TTT_COL_CX[3] = {50, 120, 190};
static const int16_t TTT_ROW_CY[3] = {97, 167, 237};

// Mode-select buttons.
#define TTT_BTN_W 184
#define TTT_BTN_H 50
#define TTT_BTN_X ((SCREENWIDTH - TTT_BTN_W) / 2)
#define TTT_BTN1_Y 150
#define TTT_BTN2_Y 214

enum TicTacToeState {
  TTT_STATE_MODE_SELECT,
  TTT_STATE_PLAYING,
  TTT_STATE_WIN,
  TTT_STATE_DRAW
};

class Scene_TicTacToe : public GameScene {
  public:
    Scene_TicTacToe(TFT_eSPI *tft) {
      GameScene::_tft = tft;
    }

    void update(boolean isTouching, boolean *needChangeScene, int *nextSceneIndex) {
      const GameInput &input = Input::current();

      // Home ends the visit and collects the payout for every round played; a
      // tap after a result goes back to the mode select for another game.
      if (input.homePressed) {
        *needChangeScene = true;
        *nextSceneIndex = gameExitSceneIndex();
        return;
      }

      bool touchDown = isTouching && !wasTouching && millis() > suppressTouchUntilMs;

      if (state == TTT_STATE_MODE_SELECT) {
        if (touchDown) {
          handleModeSelectTouch();
        }
        wasTouching = isTouching;
        return;
      }

      if (state == TTT_STATE_WIN || state == TTT_STATE_DRAW) {
        if (touchDown) {
          state = TTT_STATE_MODE_SELECT;
          drawModeSelect();
        }
        wasTouching = isTouching;
        return;
      }

      if (touchDown) {
        uint16_t touchX = 0;
        uint16_t touchY = 0;
        if (getTouchPoint(_tft, &touchX, &touchY)) {
          handlePlayTouch(touchX, touchY);
        }
      }

      wasTouching = isTouching;
    }

    void render() {
      // Keep the directly drawn menu and result decorations intact.
      if (state == TTT_STATE_PLAYING) {
        renderScene();
      }
    }

    void initScene() {
      setBackgroundAsset(&pet_forest);
      grid = SpriteSheet(&sprite_ttt_grid).createAvatar(-300, -300, 0, 0,
                   SPRITE_TTT_GRID_WIDTH, SPRITE_TTT_GRID_HEIGHT);
      appendAvatar(grid);

      SpriteSheet sheet = tokenSheet();
      SpriteSheetRegion region = SpriteSheet::readRegion(sprite_ttt_tokensRegions, TTT_TOKEN_REGION_MEI);
      for (int i = 0; i < 9; i++) {
        tokens[i] = sheet.createAvatar(-100, -100, region);
        appendAvatar(tokens[i]);
      }

      wasTouching = false;
      suppressTouchUntilMs = millis() + 400;
      numPlayers = 1;
      state = TTT_STATE_MODE_SELECT;
      drawModeSelect();
    }

    void destroyScene() {
      grid = NULL;
      for (int i = 0; i < 9; i++) {
        tokens[i] = NULL;
      }
      wasTouching = false;
      GameScene::destroyScene();
    }

  private:
    Avatar *grid = NULL;
    Avatar *tokens[9];
    int8_t board[9];
    TicTacToeState state = TTT_STATE_MODE_SELECT;
    int8_t winningLine[3];
    int winningLineCount = 0;
    int numPlayers = 1;
    int8_t currentMark = TTT_X;
    boolean wasTouching = false;
    unsigned long suppressTouchUntilMs = 0;
    unsigned long gameStartMs = 0;

    static constexpr uint16_t ink = 0x2926, pine = 0x19e7, bark = 0x7985;
    static constexpr uint16_t timber = 0xe508, honey = 0xfed0, cream = 0xffbd;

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

    SpriteSheet tokenSheet() const {
      return SpriteSheet(&sprite_ttt_tokens);
    }

    void showHead(int slot, int region, int cx, int cy) {
      Avatar *a = tokens[slot];
      tokenSheet().applyRegion(a, SpriteSheet::readRegion(sprite_ttt_tokensRegions, region));
      a->setPos(cx - a->width / 2, cy - a->height / 2);
      // The piece was hidden. Only invalidate its destination, leaving the title intact.
      a->savePreviousRenderPos();
      a->requestRedraw();
    }

    void drawTitle() {
      plank(18, 9, 204, 40, pine);
      label("TIC TAC TOE", 29, cream);
    }

    void drawModeSelect() {
      grid->setPos(-300, -300);
      hideAllTokens();
      showHead(0, TTT_TOKEN_REGION_CATBUS, 62, 99);
      showHead(1, TTT_TOKEN_REGION_MEI, 178, 99);
      renderFullScreen();
      drawTitle();
      plank(97, 84, 46, 30, bark);
      label("VS", 99, cream);
      drawButton(TTT_BTN1_Y, "1 PLAYER", "CAT BUS VS MEI (CPU)");
      drawButton(TTT_BTN2_Y, "2 PLAYERS", "PASS AND PLAY");
    }

    void drawButton(int y, const char *title, const char *subtitle) {
      plank(TTT_BTN_X, y, TTT_BTN_W, TTT_BTN_H, pine);
      label(title, y + 18, cream);
      label(subtitle, y + 36, honey, 1);
    }

    void handleModeSelectTouch() {
      uint16_t x = 0;
      uint16_t y = 0;
      if (!getTouchPoint(_tft, &x, &y)) {
        return;
      }
      if (x < TTT_BTN_X || x > TTT_BTN_X + TTT_BTN_W) {
        return;
      }
      if (y >= TTT_BTN1_Y && y <= TTT_BTN1_Y + TTT_BTN_H) {
        numPlayers = 1;
        startGame();
      } else if (y >= TTT_BTN2_Y && y <= TTT_BTN2_Y + TTT_BTN_H) {
        numPlayers = 2;
        startGame();
      }
    }

    // ---- Gameplay ------------------------------------------------------

    void startGame() {
      for (int i = 0; i < 9; i++) {
        board[i] = TTT_EMPTY;
      }
      winningLineCount = 0;
      currentMark = TTT_X;
      state = TTT_STATE_PLAYING;
      gameStartMs = millis();

      grid->setPos(TTT_BOARD_X, TTT_BOARD_Y);
      grid->requestRedraw();
      hideAllTokens();
      renderFullScreen();
      drawTitle();
      drawTurnStatus();
      addSound(NOTE_C5, noteDurationMs(16, 800));
    }

    void handlePlayTouch(uint16_t x, uint16_t y) {
      int cell = cellAt(x, y);
      if (cell < 0 || board[cell] != TTT_EMPTY) {
        return;
      }

      placeMove(cell, currentMark);
      addSound(currentMark == TTT_X ? NOTE_C5 : NOTE_E4, noteDurationMs(16, 800));

      if (finishIfOver()) {
        return;
      }

      if (numPlayers == 1) {
        int aiCell = chooseAiMove();
        if (aiCell >= 0) {
          placeMove(aiCell, TTT_O);
          addSound(NOTE_E4, noteDurationMs(16, 800));
          if (finishIfOver()) {
            return;
          }
        }
      } else {
        currentMark = (currentMark == TTT_X) ? TTT_O : TTT_X;
      }

      drawTurnStatus();
    }

    bool finishIfOver() {
      int winner = checkWinner();
      if (winner != TTT_EMPTY) {
        endGame(winner);
        return true;
      }
      if (isBoardFull()) {
        endDraw();
        return true;
      }
      return false;
    }

    void hideAllTokens() {
      for (int i = 0; i < 9; i++) {
        tokens[i]->setPos(-100, -100);
        // Both callers repaint the full screen. Hidden avatars are skipped by
        // that pass, so retire their old positions before the next dirty redraw.
        tokens[i]->savePreviousRenderPos();
      }
    }

    void placeMove(int cell, int8_t mark) {
      board[cell] = mark;
      int region = (mark == TTT_X) ? TTT_TOKEN_REGION_CATBUS : TTT_TOKEN_REGION_MEI;
      showHead(cell, region, TTT_COL_CX[cell % 3], TTT_ROW_CY[cell / 3]);
      requestRender();
    }

    int cellAt(uint16_t x, uint16_t y) const {
      if (x < TTT_BOARD_X || x >= TTT_BOARD_X + TTT_BOARD_SIZE ||
          y < TTT_BOARD_Y || y >= TTT_BOARD_Y + TTT_BOARD_SIZE) return -1;
      return (y - TTT_BOARD_Y) / TTT_CELL * 3 + (x - TTT_BOARD_X) / TTT_CELL;
    }

    bool isBoardFull() const {
      for (int i = 0; i < 9; i++) {
        if (board[i] == TTT_EMPTY) {
          return false;
        }
      }
      return true;
    }

    int checkWinner() {
      static const int lines[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
        {0, 4, 8}, {2, 4, 6}
      };
      for (int i = 0; i < 8; i++) {
        int a = lines[i][0];
        int b = lines[i][1];
        int c = lines[i][2];
        if (board[a] != TTT_EMPTY && board[a] == board[b] && board[b] == board[c]) {
          winningLineCount = 3;
          winningLine[0] = a;
          winningLine[1] = b;
          winningLine[2] = c;
          return board[a];
        }
      }
      winningLineCount = 0;
      return TTT_EMPTY;
    }

    int chooseAiMove() {
      // Independently decide whether to bother taking a win / making a block
      // this move. Skipping either is what lets a good player actually win.
      bool goForWin = (random(0, 100) >= TTT_AI_MISTAKE_CHANCE);
      bool doBlock = (random(0, 100) >= TTT_AI_MISTAKE_CHANCE);

      if (goForWin) {
        for (int i = 0; i < 9; i++) {
          if (board[i] != TTT_EMPTY) continue;
          board[i] = TTT_O;
          if (checkWinner() == TTT_O) { board[i] = TTT_EMPTY; return i; }
          board[i] = TTT_EMPTY;
        }
      }
      if (doBlock) {
        for (int i = 0; i < 9; i++) {
          if (board[i] != TTT_EMPTY) continue;
          board[i] = TTT_X;
          if (checkWinner() == TTT_X) { board[i] = TTT_EMPTY; return i; }
          board[i] = TTT_EMPTY;
        }
      }
      if (board[4] == TTT_EMPTY) {
        return 4;
      }
      int corners[4] = {0, 2, 6, 8};
      int openCorners[4];
      int openCornerCount = 0;
      for (int i = 0; i < 4; i++) {
        if (board[corners[i]] == TTT_EMPTY) {
          openCorners[openCornerCount++] = corners[i];
        }
      }
      if (openCornerCount > 0) {
        return openCorners[random(0, openCornerCount)];
      }
      int open[9];
      int openCount = 0;
      for (int i = 0; i < 9; i++) {
        if (board[i] == TTT_EMPTY) {
          open[openCount++] = i;
        }
      }
      if (openCount == 0) {
        return -1;
      }
      return open[random(0, openCount)];
    }

    int boardMoveCount() const {
      int count = 0;
      for (int i = 0; i < 9; i++) {
        if (board[i] != TTT_EMPTY) {
          count++;
        }
      }
      return count;
    }

    uint16_t gameSessionSeconds() const {
      if (gameStartMs == 0) {
        return 0;
      }
      return (uint16_t)((millis() - gameStartMs) / 1000);
    }

    void endGame(int winner) {
      // Flush the final placed token(s) before we stop calling renderScene().
      renderScene();
      state = TTT_STATE_WIN;
      drawWinningLine();
      const char *msg;
      if (numPlayers == 1) {
        msg = (winner == TTT_X) ? "YOU WIN!" : "MEI WINS!";
      } else {
        msg = (winner == TTT_X) ? "CAT BUS WINS!" : "MEI WINS!";
      }
      // Reward the pet: 1P uses win/loss; 2P is casual (+1 excitement only).
      if (numPlayers == 1) {
        bool playerWon = (winner == TTT_X);
        GameOutcome outcome = playerWon ? GAME_RESULT_WIN : GAME_RESULT_LOSS;
        GameResult::report(outcome, playerWon ? TTT_WIN_COINS : 0);
        mlLogGameEnd(SCENE_TIC_TAC_TOE, outcome, boardMoveCount(), numPlayers, gameSessionSeconds());
      } else {
        GameResult::report(GAME_RESULT_NEUTRAL, 0);
        mlLogGameEnd(SCENE_TIC_TAC_TOE, GAME_RESULT_NEUTRAL, boardMoveCount(), numPlayers, gameSessionSeconds());
      }
      drawResult(msg);
      addSound(NOTE_G5, noteDurationMs(8, 800));
      addSound(NOTE_C6, noteDurationMs(8, 800));
    }

    void endDraw() {
      // Flush the final placed token before we stop calling renderScene().
      renderScene();
      state = TTT_STATE_DRAW;
      if (numPlayers == 1) {
        GameResult::report(GAME_RESULT_LOSS, 0);
        mlLogGameEnd(SCENE_TIC_TAC_TOE, GAME_RESULT_LOSS, boardMoveCount(), numPlayers, gameSessionSeconds());
      } else {
        GameResult::report(GAME_RESULT_NEUTRAL, 0);
        mlLogGameEnd(SCENE_TIC_TAC_TOE, GAME_RESULT_NEUTRAL, boardMoveCount(), numPlayers, gameSessionSeconds());
      }
      drawResult("DRAW");
      addSound(NOTE_E4, noteDurationMs(8, 700));
      addSound(NOTE_E4, noteDurationMs(8, 700));
    }

    void drawWinningLine() {
      if (winningLineCount != 3) {
        return;
      }
      // Highlight the winning trio without drawing across faces.
      for (int cell : winningLine) {
        int cx = TTT_COL_CX[cell % 3], cy = TTT_ROW_CY[cell / 3];
        for (int dx : {-1, 1}) for (int dy : {-1, 1}) {
          int x = cx + dx * 26, y = cy + dy * 26;
          box(x - (dx > 0 ? 9 : 2), y - 2, 12, 5, ink);
          box(x - 2, y - (dy > 0 ? 9 : 2), 5, 12, ink);
          box(x - (dx > 0 ? 8 : 1), y - 1, 10, 3, 0xff45);
          box(x - 1, y - (dy > 0 ? 8 : 1), 3, 10, 0xff45);
        }
      }
    }

    void drawTurnStatus() {
      plank(12, 276, 216, 42, pine);
      label(currentMark == TTT_X ? "CAT BUS" : "MEI", 291, cream);
      label(numPlayers == 1 ? "YOUR TURN" : "TO MOVE", 307, honey, 1);
    }

    void drawResult(const char *msg) {
      plank(12, 276, 216, 42, bark);
      label(msg, 291, cream);
      label("TAP TO REPLAY", 307, honey, 1);
    }
};

#endif
