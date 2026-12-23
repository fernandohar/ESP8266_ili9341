#ifndef _SCENE_PETTOTORO_H_
#define _SCENE_PETTOTORO_H_

#include <Arduino.h>
#include "GameScene.h"
#include "GameSceneIds.h"
#include "PetTotoroState.h"
#include "GameProgress.h"
#include "GameResult.h"
#include "PendingMeal.h"
#include "PetSave.h"
#include "PetSim.h"
#include "ClockFont.h"
#include "ForestSky.h"
#include "PetClock.h"
#include "ml/MLGameHooks.h"
#include "ml/CareActionPredictor.h"
#if defined(TINYML_GESTURE_INFERENCE)
#include "ml/GesturePredictor.h"
#include "ml/TouchSampler.h"
#endif
#include "Input.h"
#include "SpriteSheet.h"
#include "Attachment.h"
#include "TouchInput.h"
#include "image_pet_forest.h"
#include "meadow_motion.h"
#include "white_home.h"
#include "white_food.h"
#include "home_menu.h"
#include "PlayCarousel.h"
#include "home_sequences.h"
#include "PetLook.h"
#include "sprite_soot.h"
#include "sprite_broom.h"
#include "sprite_grocery_food.h"

#define PET_WALK_MIN_X 14
#define PET_WALK_MAX_X 206
#define PET_WALK_MIN_Y 212
#define PET_WALK_MAX_Y 272
#define PET_WALK_SPEED 1.4f
#define MAX_SOOT PET_SOOT_MAX_ON_GROUND
#define PET_SOOT_VARIANT_COUNT 16
#define PET_SOOT_SIZE 16
// Soot sits on the same ground line as Totoro's feet, a few pixels nearer or
// further back, and keeps a little apart from other soot.
#define PET_SOOT_GROUND_JITTER 10
#define PET_SOOT_SPACING 22

// Unhappy pet may leave after this grace period (powered-on time).
#define PET_UNHAPPY_GRACE_MS 60000
// Care XP awarded per soot cleaned (feeding/petting/game wins add more later).
#define PET_CARE_XP_CLEAN 10

// Totoro sprite-sheet region order (shared by all growth sheets).
#define TOTORO_RGN_WALK_A 0
#define TOTORO_RGN_WALK_B 1
#define TOTORO_RGN_SIT 2
#define TOTORO_RGN_STAND 3
#define TOTORO_RGN_SLEEP 4
// Legacy eyes-closed frame. The growth sheets alias it to the standing
// body because their eyes are a separate strip, so nothing draws it any more.
#define TOTORO_RGN_BLINK 5
// Only all growth sheets provide these (see hasEyes).
#define TOTORO_RGN_HUNGRY 6
#define TOTORO_RGN_DANCE 7
#define TOTORO_RGN_SIT_SIDE 8
// Awake time between naps, measured from the last interaction or wake-up.
#define PET_AWAKE_MIN_MS 90000L
#define PET_AWAKE_MAX_MS 180000L
#define PET_NAP_MIN_MS 30000L
#define PET_NAP_MAX_MS 75000L
// At bedtime (the forest more than halfway to night) Totoro dozes off soon
// after the last poke and sleeps until poked again.
#define PET_BEDTIME_AWAKE_MIN_MS 10000L
#define PET_BEDTIME_AWAKE_MAX_MS 20000L
#define PET_POSE_MIN_MS 2500
#define PET_POSE_MAX_MS 5000
#define PET_WALK_FRAME_MS 220
// Dancing has only the one body, so it sways by mirroring itself on the spot.
#define PET_DANCE_FRAME_MS 240
// Below this hunger the pet drops everything and clutches its belly.
#define PET_HUNGRY_POSE_THRESHOLD 30
// A single Totoro lives in the room, sized by its current growth stage and
// bottom-aligned to this ground line.
#define PET_GROUND_Y 300

// --- Eating animation (food handed off from the grocery via PendingMeal) ---
// Totoro sits still and the bought food, attached to it, steps through its
// new -> half -> eaten frames before the hunger/happiness effect is applied.
#define PET_EAT_PHASE_MS 750    // time on the "new" and "half" frames
#define PET_EAT_FINAL_MS 550    // time on the "eaten" frame
#define PET_EAT_CARE_XP 4

// --- Carousel action menu (opens on Home; gesture builds also open it on a hold) ---

// Generous padding around the sprite so small stages are still easy to tap.
#define PET_TAP_PADDING 12

// --- Picking Totoro up and dragging it around ---
// A press on the pet is only a drag once the finger has travelled this far; anything
// shorter is a tap (Totoro looks at you) or, held long enough, a pat. Gesture builds
// ignore this and use the hold below instead, since a tap there is a poke and a stroke
// across the pet has to stay available to the classifier.
#define PET_DRAG_THRESHOLD 6

// --- Direct touch (builds without the gesture model) ---
// Holding still on Totoro this long pats it: hearts, a wiggle, and the same
// happiness as Pet in the menu. Fires while the finger is still down.
#define PET_PAT_HOLD_MS 450
// Taps above this line are on the tree and sky, not on floor Totoro can walk to.
#define PET_FLOOR_TAP_MIN_Y 150
// Hearts float up from Totoro's head for this long after a pat.
#define PET_HEART_RISE_MS 1200
// How high it can be lifted, and how fast it drops back when let go mid-air.
#define PET_DRAG_MIN_Y 78
#define PET_DROP_SPEED 7.0f
// The resistive panel drops a reading now and then; ignore this many empty
// ticks before deciding the finger really left the glass.
#define PET_DRAG_RELEASE_TICKS 2

// --- Touch gestures (esp32-gesture builds) --------------------------------
// Holding still on Totoro opens the action menu, and it opens as soon as the hold is
// long enough rather than waiting for the finger to lift - the menu appears under a
// finger that is still down.
//
// The hold is read live rather than by the classifier: the menu is the one
// interaction that cannot afford a 5% miss rate, and firing mid-contact means there
// is no lift for an episode to be built from anyway. `GESTURE_LONG_PRESS` therefore
// never reaches handleGesture(); it stays in the class set only so the model is not
// forced to file holds under some other gesture.
//
// Firing mid-contact consumes the press, so a hold can no longer go on to mean
// "carry me" the way long-press-then-drag does on a phone. Gesture builds have no
// way to pick Totoro up as a result; plain builds still drag it on movement alone.
#define PET_GRAB_HOLD_MS 350
// ...and only if the finger stayed put, which is what separates a hold from a slow
// brush stroke over the same spot. Measured across every capture, resampled to the
// 50 ms game tick the scene actually reads the panel on, at the instant contact
// reaches PET_GRAB_HOLD_MS: a real long press had covered at most 28 px, while the
// nearest stroke of any other kind had covered 92 px, so this sits midway.
// That gap is also the floor on the hold time - by 300 ms there is a stroke that has
// moved only 6 px, and holds stop being separable from strokes at all.
#define PET_GRAB_MAX_TRAVEL_PX 60.0f
// A poke on empty floor sends Totoro walking there; a swipe sends it to the wall
// in a hurry.
#define PET_WALK_TO_SPEED 1.8f
#define PET_FLEE_SPEED 2.8f
#define PET_WALK_ARRIVE_PX 4
// How long a commanded pose holds before idle posing takes over again. Set as a
// pose deadline, so hunger and sickness still override it the way they override
// any other pose.
#define PET_ATTENTION_HOLD_MS 1800
#define PET_PETTED_HOLD_MS 1500
#define PET_DANCE_HOLD_MS 4500
#define PET_SULK_HOLD_MS 6000

// --- Free / in-place care actions ---
#define PET_PET_HAPPINESS 6
#define PET_PET_MAX_SESSION 3
#define PET_PET_COOLDOWN_MS 60000
#define PET_CARE_XP_PET 2
#define PET_CARE_XP_BATHE 5

// --- Mini-game reward hand-off (applied on return to the home) ---
// The coin half of the payout lives in GameResult.h, since the coin reward
// screen banks it before the player ever gets back here.
#define GAME_WIN_HAPPINESS 12
#define GAME_LOSS_HAPPINESS 4
#define GAME_WIN_CARE_XP 15
#define GAME_LOSS_CARE_XP 5
#define PET_REWARD_TOAST_MS 2200
// How long a speech bubble (love note, greeting) stays up.
#define PET_SPEECH_HOLD_MS 3500

// --- Broom ("Clean" in the menu) ---
// Soot is swept, not tapped: with the broom out, wherever the finger touches the
// broom sweeps, and soot under its bristles is cleaned. Home puts it away.
#define PET_BROOM_FRAME_MS 110
#define PET_BROOM_SWAY_PX 5
#define PET_BROOM_LINGER_MS 400      // keeps sweeping briefly after the finger lifts
#define PET_BROOM_IDLE_MS 20000      // put away by itself after this long unused
#define PET_BROOM_REACH_X 16         // soot centre this close to the bristles is swept
#define PET_BROOM_REACH_UP 18
#define PET_BROOM_REACH_DOWN 10
#define PET_BROOM_RGN_SPARKLE_BIG 3
#define PET_BROOM_RGN_SPARKLE_SMALL 4
// Sweeping the last soot away: sparkles blink along the ground and Totoro thanks you.
#define PET_CLEAN_ALL_HAPPINESS 4
#define PET_SPARKLE_COUNT 6
#define PET_SPARKLE_STAGGER_MS 140
#define PET_SPARKLE_LIFE_MS 900
// Tapping soot without the broom gets a reminder, at most this often.
#define PET_SOOT_HINT_GAP_MS 6000

// Big "bubble" clock across the top of the room: smooth outlined digits
// (ClockFont.h) blended straight onto the forest, with the date on a small
// line above. No sprite reaches this band (leaves start at y 75, a carried
// Totoro stops at PET_DRAG_MIN_Y), so renderScene() never paints over it.
#define PET_CLOCK_BAND_H 74
// Rows where the digit tops sit. The date's shadow ends at row 20 (22 under a
// descender) and the time's outline starts at row 25, leaving a clear gap.
#define PET_CLOCK_DATE_TOP 3
#define PET_CLOCK_TIME_TOP 28
#define PET_CLOCK_SHADOW_DY 2
// Toasts and the sick banner sit just below the clock rather than over it.
#define PET_BANNER_Y (PET_CLOCK_BAND_H + 4)

enum PetMenuItem {
  PET_MENU_PLAY = 0,
  PET_MENU_EAT,
  PET_MENU_PET,
  PET_MENU_BATHE,
  PET_MENU_CLEAN,
  PET_MENU_STATUS,
  PET_MENU_SETTINGS,
  PET_MENU_ITEMS
};

enum TotoroPose {
  TOTORO_POSE_WALK,
  TOTORO_POSE_SIT,
  TOTORO_POSE_STAND,
  TOTORO_POSE_SLEEP,
  TOTORO_POSE_DANCE,
  TOTORO_POSE_HUNGRY,
  TOTORO_POSE_JUMP,
  TOTORO_POSE_COUNT
};

enum PetRoomState {
  PET_ROOM_ACTIVE,
  PET_ROOM_ESCAPED
};

class Scene_PetTotoro : public GameScene {
  public:
    Scene_PetTotoro(TFT_eSPI *tft) {
      GameScene::_tft = tft;
      for (int i = 0; i < MAX_SOOT; i++) {
        sootSlots[i] = SootSlot{NULL, false, 0, 0, 0};
      }
    }

    void update(boolean isTouching, boolean *needChangeScene, int *nextSceneIndex) {
      const GameInput &input = Input::current();
      unsigned long now = millis();

      if (roomState == PET_ROOM_ESCAPED) {
        // Totoro is gone until a factory reset. Home jumps straight to Settings
        // (where Factory Reset lives) without reviving it.
        if (input.homePressed) {
          *needChangeScene = true;
          *nextSceneIndex = SCENE_SETTINGS;
        }
        return;
      }

      if (bathFrame>=0) {
#if defined(TINYML_GESTURE_INFERENCE)
        TouchSampler::abortEpisode();
#endif
        updateBath(now);
        wasTouching=isTouching;
        return;
      }
      // Wake before hit testing so the same press still performs its action.
      if (isTouching || input.homePressed || input.leftPressed || input.rightPressed ||
          menuOpen || playOpen || eating || dragging || dropping) {
        if (pets[0].pose == TOTORO_POSE_SLEEP) {
          wakePet(pets[0], now);
        } else {
          deferNap(now);
        }
      }

      // Eating is a brief, non-interruptible animation: just advance it.
      animateMeadow(now);
      if (eating) {
#if defined(TINYML_GESTURE_INFERENCE)
        // Gestures made during the meal are drawn but never acted on.
        TouchSampler::consumePreview();
        if (TouchSampler::episodeReady()) {
          TouchSampler::consumeEpisode();
        }
#endif
        updateEating(now);
        wasTouching = isTouching;
        requestRender();
        return;
      }

      if (menuOpen) {
        updateCarousel(isTouching,input,needChangeScene,nextSceneIndex);
        wasTouching=isTouching;
        return;
      }

      // In Play, Home starts the selected game and the Back button exits.
      if (playOpen) {
        updatePlayMenu(isTouching, input, now, needChangeScene, nextSceneIndex);
        wasTouching = isTouching;
        return;
      }

      // In the pet's home, Home opens the carousel action menu (there is no hub).
      // With the broom out it puts the broom away instead.
      if (input.homePressed) {
        if (broomOut) {
          putBroomAway();
          addSound(NOTE_C5, noteDurationMs(16, 800));
        } else {
          openMenu();
        }
        wasTouching = isTouching;
        return;
      }

      if (isTouching || input.leftPressed || input.rightPressed) finishChase(now);
      if (white() && !isTouching && !dropping && !dragging && !PetTotoroState::isSick() &&
          pets[0].avatar && PetTotoroState::stats().hunger>=PET_HUNGRY_POSE_THRESHOLD) {
        if (input.leftPressed || input.rightPressed) endGather(now);
        if (input.rightPressed) {
          startHop(pets[0],now);
          SoundPlayer::play(Buzzer::Hop);
        }
        if (input.leftPressed) {
          cancelDrag();
          Pet &p=pets[0];
          p.pose=TOTORO_POSE_SIT;
          p.nextPoseMs=now+12000;
          setMirrored(p,false);
          applyPoseFrame(p,TOTORO_RGN_SIT);
        }
      }

      // Clear the mini-game reward toast once it has been shown for a moment.
      if (rewardToastUntilMs != 0 && now >= rewardToastUntilMs) {
        rewardToastUntilMs = 0;
        repaintRoom();
      }

      // Clear the anniversary love-note bubble after it lingers a moment.
      if (speechUntilMs != 0 && now >= speechUntilMs) {
        speechUntilMs = 0;
        speechText[0] = '\0';
        freeSpeechBubble();
        repaintRoom();
      }

      bool busy = isTouching || input.leftPressed || input.rightPressed;
      if (!dragging && !dropping && !updateChase(now, busy) && !updateGather(now, busy)) {
        updatePose(now);  // a held or falling Totoro keeps the pose it has
      }
      updateSoot(now);
      animateSparkles(now);
      refillPetSession(now);

#if defined(TINYML_GESTURE_INFERENCE)
      if (broomOut) {
        TouchSampler::abortEpisode();  // sweeping is not a gesture at the pet
      }
      // Something is waiting to be classified. A tap in one spot is offered as soon
      // as the finger lifts; anything that travelled waits out the gap window, which
      // is why the instant reactions - dragging, the Home button - never go through
      // the model.
      //
      // Neither is gated on petPressed: a tap is offered ~48 ms after the finger
      // lifts, which can beat the release handling further down this same tick, and
      // gating on it there threw the gesture away instead of delaying it.
      if (TouchSampler::previewReady()) {
        const GestureEpisode &ep = TouchSampler::episode();
        if (!dragging && !dropping) {
          handleGesture(ep, now);
          previewActedStartMs = ep.startMs;
          havePreviewActed = true;
        }
        TouchSampler::consumePreview();
      }
      if (TouchSampler::episodeReady()) {
        const GestureEpisode &ep = TouchSampler::episode();
        // A single tap that was already acted on when the finger lifted arrives here
        // a second time once its window expires with no follow-up tap. Nothing new
        // has been learned about it, so it must not be acted on twice. A second tap
        // would have made this a two-stroke episode, which is a different gesture and
        // does get its own reaction.
        const bool alreadyActed = havePreviewActed && ep.strokeCount == 1 &&
                                  ep.startMs == previewActedStartMs;
        if (!dragging && !dropping && !alreadyActed) {
          handleGesture(ep, now);
        }
        havePreviewActed = false;
        TouchSampler::consumeEpisode();
      }
#endif

      uint16_t touchX = 0;
      uint16_t touchY = 0;
      bool havePoint = isTouching && getTouchPoint(_tft, &touchX, &touchY);
      if (broomOut) {
        updateBroom(now, havePoint, touchX, touchY);
      } else if (isTouching && !wasTouching) {
        if (havePoint) {
          if (sootAt(touchX, touchY) >= 0) {
#if defined(TINYML_GESTURE_INFERENCE)
            TouchSampler::abortEpisode();  // that touch was aimed at the soot
#endif
            hintBroom(now);
            wasTouching = isTouching;
            requestRender();
            return;
          }
          if (tapOnPet(touchX, touchY)) {
            endGather(now);
            beginPress(touchX, touchY);
          } else if (white() && touchX >= 3 && touchX < 115 && touchY >= 41 && touchY < 177) {
#if defined(TINYML_GESTURE_INFERENCE)
            TouchSampler::abortEpisode();
#endif
            dropAcorn(now);
          }
#if !defined(TINYML_GESTURE_INFERENCE)
          else if (touchY >= PET_FLOOR_TAP_MIN_Y && pets[0].avatar != NULL) {
            endGather(now);
            walkTo((int16_t)touchX - (int16_t)(pets[0].avatar->width / 2), now, false);
          }
#endif
        }
      } else if (petPressed && havePoint) {
#if defined(TINYML_GESTURE_INFERENCE)
        // Path length, not displacement: a brush that strokes back and forth over the
        // same spot ends up near where it started, and would read as a hold.
        {
          const float dx = (float)((int16_t)touchX - pressLastX);
          const float dy = (float)((int16_t)touchY - pressLastY);
          pressTravelPx += sqrtf(dx * dx + dy * dy);
          pressLastX = (int16_t)touchX;
          pressLastY = (int16_t)touchY;
        }
        if ((now - pressStartMs) >= PET_GRAB_HOLD_MS &&
            pressTravelPx < PET_GRAB_MAX_TRAVEL_PX) {
          // Held still long enough. The menu opens now, under the finger, rather
          // than on release. This contact belongs to the live tier, so the
          // classifier must not also get it and fire a second reaction on lift.
          TouchSampler::abortEpisode();
          openMenu();  // clears the press state via cancelDrag()
          // Leaving wasTouching set means the overlay does not see the finger that
          // opened it as a fresh tap on whatever sits under it.
          wasTouching = isTouching;
          return;
        }
#else
        if (!dragging && (now - pressStartMs) >= PET_PAT_HOLD_MS) {
          // Consume the press so lifting the finger is not also read as a tap.
          petPressed = false;
          patPet(now);
          wasTouching = isTouching;
          return;
        }
#endif
        updateDrag(touchX, touchY);
      } else if (petPressed && !isTouching) {
        if (dragging && dragReleaseTicks < PET_DRAG_RELEASE_TICKS) {
          dragReleaseTicks++;
        } else if (releasePress(now)) {
#if defined(TINYML_GESTURE_INFERENCE)
          // A press that lasted long enough to be a hold already opened the menu
          // while the finger was down, so anything still pressed at release is
          // shorter than that and the classifier's to interpret: one poke gets
          // Totoro's attention, two get a greeting. Acting here would fire first and
          // every time, so the release does nothing but let go.
#else
          petAttention(now, pressStartX);
#endif
        }
      }

      if (dragging) {
        // Totoro is in hand: it does not walk, and the face rides along.
        updateFace(pets[0]);
        if (eyeAttach != NULL) {
          eyeAttach->updatePos(now);
        }
        wasTouching = isTouching;
        requestRender();
        return;
      }

      Pet &pet = pets[0];
      if (pet.avatar != NULL) {
        pet.avatar->updatePos(now);
        clampPet(pet);
        updateWalkTarget(pet, now);
        if (dropping) {
          settleDrop(pet, now);
        }
      }
      updateFace(pet);  // mood may have shifted this tick
      if (eyeAttach != NULL) {
        eyeAttach->updatePos(now);  // ride along after the body has moved
      }

      updateLifeState(now);

      wasTouching = isTouching;
      requestRender();
    }

    void render() {
      if (roomState == PET_ROOM_ESCAPED || menuOpen || playOpen || bathFrame>=0) {
        return;  // static screens (note / menu / play picker) drawn once on entry
      }
      renderScene();
      if (PetTotoroState::isSick()) {
        drawSickBanner();
      }
      updateSkyPeriod();
      drawClock(false);
    }

    void decorateBackgroundRow(uint16_t x, uint16_t y, uint16_t width, uint16_t *destPtr) override {
      ForestSky::decorateRow(x, y, width, destPtr);
    }

    // The clock and the speech bubble ride on top of every repaint, so the
    // pet, the butterfly or a meadow actor passing under them never wipes or
    // flickers them. Both stay off the menu and play picker screens.
    void overlayRow(uint16_t x, uint16_t y, uint16_t width, uint16_t *destPtr) override {
      if (menuOpen || playOpen) {
        return;
      }
      if (y < PET_CLOCK_BAND_H && clockShownMinute >= 0) {
        blendClockRow(x, y, width, destPtr);
      }
      if (speechSprite != NULL && y >= speechY && y < speechY + speechSprite->height() &&
          x < speechX + speechSprite->width() && x + width > speechX) {
        int16_t from = x > speechX ? x : speechX;
        int16_t to = x + width < speechX + speechSprite->width() ? x + width
                                                                 : speechX + speechSprite->width();
        for (int16_t px = from; px < to; ++px) {
          uint16_t idx = speechSprite->readPixelValue(px - speechX, y - speechY);
          if (idx != SPEECH_CLEAR && idx < 4) {
            destPtr[px - x] = speechPalette[idx];
          }
        }
      }
    }

    void initScene() {
      bathFrame=-1;
      paws=NULL;
      whiteEyes=0;
      idleSince=millis();
      skyMix = currentSkyMix();
      skyCheckedMs = millis();
      setBackgroundAsset(ForestSky::apply(skyMix));
      invalidateBackgroundCache();
      const bool hasReward=GameResult::pending();
      const bool returnToPlay=launchedGame==SCENE_FOREST_CAFE || (launchedGame>=0 && hasReward);
      launchedGame=-1;
      if(!returnToPlay) drawBackgroundAsset(backgroundAsset);

      pets[0].avatar = NULL;
      eyeAttach = NULL;
      menuOpen = false;
      SoundPlayer::setGameMusic(0);
      playOpen = false;
      petPressed = false;
      dragging = false;
      dropping = false;
      dragReleaseTicks = 0;
      deferNap(millis());
      hasWalkTarget = false;
#if defined(TINYML_GESTURE_INFERENCE)
      havePreviewActed = false;
#endif
      petSession = PET_PET_MAX_SESSION;
      petCooldownUntilMs = 0;
      rewardToastUntilMs = 0;
      speechUntilMs = 0;
      speechText[0] = '\0';
      freeSpeechBubble();

      // TEMP(anniversary): keep Totoro alive & at home no matter its saved state.
      PetTotoroState::setLife(PET_LIFE_ALIVE);

      if (PetTotoroState::hasEscaped()) {
        roomState = PET_ROOM_ESCAPED;
        wasTouching = false;
        drawEscapedScreen();
        requestRender();
        return;
      }

      roomState = PET_ROOM_ACTIVE;
      // Apply any pending mini-game reward before choosing the sprite, so a
      // stage-up from the earned care-XP is reflected immediately.
      applyGameReward();
      initSootPool();  // first, so soot is drawn under Totoro and the meadow
      setupStagePet();
      initMeadow(millis());
      initBroom();

      wasTouching = false;
      unhappySinceMs = 0;
      // The soot clock keeps running through games and the shop; a deadline that
      // passed while away starts a fresh wait instead of dropping soot on arrival.
      if (nextSootSpawnMs == 0) {
        nextSootSpawnMs = millis() + PET_SOOT_FIRST_MIN_MS +
                          (unsigned long)random(0, PET_SOOT_FIRST_MAX_MS - PET_SOOT_FIRST_MIN_MS);
      } else if ((long)(millis() - nextSootSpawnMs) >= 0) {
        scheduleSoot(millis());
      }
      mealSootAtMs = 0;

      if (PetTotoroState::isSick()) {
        // Resumed while very unhappy: hold still and start the grace clock now.
        unhappySinceMs = millis();
        if (pets[0].avatar != NULL) {
          pets[0].avatar->setVelocity(0, 0);
        }
        pets[0].pose = TOTORO_POSE_SIT;
        setMirrored(pets[0], false);
        applyPoseFrame(pets[0], TOTORO_RGN_SIT);
      } else {
        if (white() && PetTotoroState::stats().hunger>=PET_HUNGRY_POSE_THRESHOLD)
          pets[0].nextPoseMs=millis()+8220;
        else chooseNewPose(pets[0], millis());
      }

      // A food bought in the grocery is eaten here, with an animation, before
      // its effect lands.
      if (PendingMeal::pending()) {
        startEating(millis());
      }

      if(returnToPlay) {
        // Acknowledge results directly in Play, without a second reward toast.
        if(hasReward) PetSave::save();
        rewardToastUntilMs=0;
        wasTouching=true;
        openPlayMenu();
        return;
      }
      renderFullScreen();
      if (PetTotoroState::isSick()) {
        drawSickBanner();
      }
      if (rewardToastUntilMs != 0) {
        drawRewardToast();
      }
      drawClock(true);
      mlLogHubVisit();
      requestRender();
    }

    void destroyScene() {
      pets[0].avatar = NULL;
      petPressed = false;
      dragging = false;
      dropping = false;
      for (int i = 0; i < MAX_SOOT; i++) {
        sootSlots[i].avatar = NULL;
      }
      // GameScene::destroyScene() frees every avatar (incl. the attachments);
      // just drop our cached pointers/flag.
      eating = false;
      foodAttach = NULL;
      eyeAttach = NULL;
      broom = NULL;
      for (int i = 0; i < PET_SPARKLE_COUNT; i++) {
        sparkles[i] = NULL;
      }
      broomOut = false;
      sparkling = false;
      GameScene::destroyScene();
    }

  private:
    // Soot outlives the scene: leaving for a game or the shop and coming back
    // finds it where it was, still waiting to be cleaned.
    struct SootSlot {
      Avatar *avatar;
      bool active;
      int variant;
      int16_t x, y;
    };

    struct Pet {
      Avatar *avatar;
      const SpriteAsset *asset;
      const uint16_t *bitmap;
      const uint8_t *mask;
      uint16_t sheetW;
      uint16_t sheetH;
      const SpriteSheetRegion *regions;
      uint16_t frameW;
      uint16_t frameH;
      int pose;
      int faceRegion;   // body region currently shown
      unsigned long nextPoseMs;
      unsigned long poseFrameMs;
      bool poseFrameB;
      // The face is a separate sheet cell hung on the body, so a mood change
      // costs one small region swap instead of a second copy of every pose.
      bool hasEyes;
      const uint8_t *eyeBaseTable;     // per body region: sheet region of variant 0
      const uint8_t *eyeOffsetXTable;  // per body region, mirrored when flipped
      const uint8_t *eyeOffsetYTable;
      uint8_t bodyRegionCount;
      uint8_t eyeRegion;   // strip currently applied
      uint8_t eyeAppliedX;
      uint8_t eyeAppliedY;
    };

    Pet pets[1];
    SootSlot sootSlots[MAX_SOOT];
    unsigned long napDueMs = 0;

    void deferNap(unsigned long now) {
      napDueMs = now + (bedtime() ? random(PET_BEDTIME_AWAKE_MIN_MS, PET_BEDTIME_AWAKE_MAX_MS)
                                  : random(PET_AWAKE_MIN_MS, PET_AWAKE_MAX_MS));
    }

    bool bedtime() const {
      return skyMix.night >= FOREST_SKY_LEVELS / 2;
    }

    void wakePet(Pet &p, unsigned long now) {
      deferNap(now);
      p.pose = TOTORO_POSE_STAND;
      p.nextPoseMs = now + PET_ATTENTION_HOLD_MS;
      setMirrored(p, false);
      applyPoseFrame(p, TOTORO_RGN_STAND);
    }

    boolean wasTouching = false;
    PetRoomState roomState = PET_ROOM_ACTIVE;
    unsigned long unhappySinceMs = 0;

    bool menuOpen = false;
    // Care suggestion for the open menu, and the ring icon it highlights (-1 for
    // none). Refreshed by openMenu().
    CarePrediction careHint = {CARE_ACTION_PLAY, 0.0f, false};
    int hintedMenuItem = -1;
    bool playOpen = false;
    int petSession = PET_PET_MAX_SESSION;
    unsigned long petCooldownUntilMs = 0;

    // Drag state. A press on the pet starts as an undecided "petPressed" and
    // only becomes a drag once the finger travels; dropping covers the fall
    // back to the ground after being released in mid-air.
    bool petPressed = false;
    bool dragging = false;
    bool dropping = false;
    uint8_t dragReleaseTicks = 0;
    int16_t pressStartX = 0;
    int16_t pressStartY = 0;
    int16_t grabOffsetX = 0;  // pet position minus touch position at grab time
    int16_t grabOffsetY = 0;

    // Shared by autonomous walks and gesture commands.
    bool wandering = false;
    bool hasWalkTarget = false;
    bool walkTargetFlee = false;
    bool walkTargetRight = false;
    int16_t walkTargetX = 0;

    // When the current press on the pet began; a long enough still press is a hold.
    unsigned long pressStartMs = 0;

#if defined(TINYML_GESTURE_INFERENCE)
    // Which tap was already reacted to on lift, so the same tap arriving again as a
    // closed episode is recognised and ignored.
    bool havePreviewActed = false;
    unsigned long previewActedStartMs = 0;

    // How far this press has wandered, measured from the scene's own touch reads
    // rather than from TouchSampler. The menu hangs off this and pressStartMs, and it
    // must not be possible to lose it to a press too light for the fast sampler's
    // engage threshold - which would leave the pet with no menu at all.
    float pressTravelPx = 0.0f;
    int16_t pressLastX = 0;
    int16_t pressLastY = 0;
#endif

    // Eating animation state (a food bought in the grocery is attached to the
    // Totoro avatar and chewed through 3 frames before its effect is applied).
    bool eating = false;
    int eatPhase = 0;
    unsigned long eatPhaseUntilMs = 0;
    Attachment *foodAttach = NULL;
    Attachment *eyeAttach = NULL;
    int mealHunger = 0;
    int mealHappiness = 0;
    int mealRegion[3] = {0, 0, 0};

    char rewardToast[24] = {0};
    unsigned long rewardToastUntilMs = 0;

    // Anniversary love note shown in a speech bubble when Totoro is petted.
    char speechText[40] = {0};
    unsigned long speechUntilMs = 0;
    // The bubble is pre-drawn once into a small 4-bit sprite that overlayRow()
    // stamps over every repaint; palette index SPEECH_CLEAR is see-through.
    TFT_eSprite *speechSprite = NULL;
    int16_t speechX = 0;
    int16_t speechY = 0;
    static const uint8_t SPEECH_CLEAR = 0;
    uint16_t speechPalette[4] = {0, 0, 0, 0};

    unsigned long nextSootSpawnMs = 0;
    unsigned long mealSootAtMs = 0;  // 0 = no meal waiting to come out

    void initSootPool() {
      SpriteSheet sheet(sprite_soot, sprite_sootMask, SPRITE_SOOT_WIDTH, SPRITE_SOOT_HEIGHT);
      for (int i = 0; i < MAX_SOOT; i++) {
        SootSlot &slot = sootSlots[i];
        slot.avatar = slot.active
            ? sheet.createAvatar(slot.x, slot.y, SpriteSheet::readRegion(sprite_sootRegions, slot.variant))
            : sheet.createAvatar(-40, SCREENHEIGHT + 20, SpriteSheet::readRegion(sprite_sootRegions, 0));
        appendAvatar(slot.avatar);
      }
    }

    // All three sheets share the same pose and expression order.
    void setupStagePet() {
      PetLook look = currentPetLook();
      setupPet(pets[0], look.asset, look.sheetW, look.sheetH, look.regions);
      setupFace(pets[0], look.eyeBase, look.eyeOffsetX, look.eyeOffsetY, look.bodyRegionCount);
    }

    // Fields every stage shares; the caller still has to attach the avatar.
    void initPetCommon(Pet &p, const SpriteSheetRegion *regions, const SpriteSheetRegion &stand) {
      p.regions = regions;
      p.frameW = stand.width;
      p.frameH = stand.height;
      p.pose = TOTORO_POSE_STAND;
      p.faceRegion = TOTORO_RGN_STAND;
      p.poseFrameB = false;
      p.poseFrameMs = millis();
      p.nextPoseMs = millis() + PET_POSE_MIN_MS + random(0, PET_POSE_MAX_MS - PET_POSE_MIN_MS);
      p.hasEyes = false;
      p.eyeBaseTable = NULL;
      p.eyeOffsetXTable = NULL;
      p.eyeOffsetYTable = NULL;
      p.bodyRegionCount = 0;
      p.eyeRegion = 0xFF;  // no strip applied yet
      p.eyeAppliedX = 0;
      p.eyeAppliedY = 0;
    }

    void setupPet(Pet &p, const SpriteAsset *asset, uint16_t sheetW, uint16_t sheetH,
                  const SpriteSheetRegion *regions) {
      p.asset = asset;
      p.bitmap = NULL;
      p.mask = NULL;
      p.sheetW = sheetW;
      p.sheetH = sheetH;
      SpriteSheetRegion stand = SpriteSheet::readRegion(regions, TOTORO_RGN_STAND);
      initPetCommon(p, regions, stand);
      int16_t x = (SCREENWIDTH - (int16_t)p.frameW) / 2;
      int16_t y = PET_GROUND_Y - (int16_t)p.frameH;
      SpriteSheet sheet(asset);
      p.avatar = sheet.createAvatar(x, y, stand);
      appendAvatar(p.avatar);
    }

    void setupPet(Pet &p, const uint16_t *bitmap, const uint8_t *mask,
                  uint16_t sheetW, uint16_t sheetH, const SpriteSheetRegion *regions) {
      p.asset = NULL;
      p.bitmap = bitmap;
      p.mask = mask;
      p.sheetW = sheetW;
      p.sheetH = sheetH;
      SpriteSheetRegion stand = SpriteSheet::readRegion(regions, TOTORO_RGN_STAND);
      initPetCommon(p, regions, stand);
      int16_t x = (SCREENWIDTH - (int16_t)p.frameW) / 2;
      int16_t y = PET_GROUND_Y - (int16_t)p.frameH;  // bottom-align to the ground line
      SpriteSheet sheet(bitmap, mask, sheetW, sheetH);
      p.avatar = sheet.createAvatar(x, y, stand);
      appendAvatar(p.avatar);
    }

    // Hang the eye strip on the body. All stage sheets ship their eyes as
    // separate cells, indexed through the caller's per-pose tables.
    void setupFace(Pet &p, const uint8_t *base, const uint8_t *offsetX,
                   const uint8_t *offsetY, uint8_t bodyRegions) {
      if (p.avatar == NULL) {
        return;
      }
      p.hasEyes = true;
      p.eyeBaseTable = base;
      p.eyeOffsetXTable = offsetX;
      p.eyeOffsetYTable = offsetY;
      p.bodyRegionCount = bodyRegions;
      SpriteSheetRegion eye = SpriteSheet::readRegion(p.regions, pgm_read_byte(&base[0]));
      eyeAttach = new Attachment(0, 0, p.avatar, eye.width, eye.height, NULL, NULL);
      appendAvatar(eyeAttach);  // appended after the body -> drawn on top of it
      updateFace(p);
    }

    // Re-point the face at the mood's strip and at the current pose's eye
    // socket. Cheap to call every tick: it bails out unless something moved.
    void updateFace(Pet &p) {
      if (!p.hasEyes || eyeAttach == NULL || p.avatar == NULL) {
        return;
      }
      if (p.faceRegion >= p.bodyRegionCount) {
        return;
      }
      uint8_t variant = petEyeVariantForHappiness(PetTotoroState::stats().happiness);
      // Side-on poses show a single eye, so the strip to use is per pose too.
      // Use the closed-eye face during naps regardless of happiness.
      if (p.pose == TOTORO_POSE_SLEEP) {
        variant = 2;
      }
      if (white()) variant=whiteEyes;
      uint8_t region = pgm_read_byte(&p.eyeBaseTable[p.faceRegion]) + variant;
      uint8_t offsetX = pgm_read_byte(&p.eyeOffsetXTable[p.faceRegion]);
      uint8_t offsetY = pgm_read_byte(&p.eyeOffsetYTable[p.faceRegion]);
      if (!white() && p.pose == TOTORO_POSE_SLEEP && p.poseFrameB) {
        ++offsetY;  // subtle breathing motion on the face attachment
      }
      bool flip = p.avatar->flipX;
      if (region == p.eyeRegion && offsetX == p.eyeAppliedX && offsetY == p.eyeAppliedY &&
          flip == eyeAttach->flipX) {
        return;
      }

      if (region != p.eyeRegion) {
        p.eyeRegion = region;
        SpriteSheet sheet(p.asset);
        sheet.applyRegion(eyeAttach, SpriteSheet::readRegion(p.regions, region));
      }
      p.eyeAppliedX = offsetX;
      p.eyeAppliedY = offsetY;
      // The body is centred on its own outline, so mirroring the cell moves the
      // eye socket to the far side.
      int16_t attachX = flip ? (int16_t)p.frameW - (int16_t)eyeAttach->width - (int16_t)offsetX
                             : (int16_t)offsetX;
      eyeAttach->setAttachOffset(attachX, offsetY);
      eyeAttach->setFlipX(flip);
      eyeAttach->updatePos(millis());
      eyeAttach->requestRedraw();
    }

    // Every pose is drawn facing left or head-on, so mirroring is what turns
    // the pet to face right.
    void setMirrored(Pet &p, bool mirrored) {
      if (p.avatar != NULL) {
        p.avatar->setFlipX(mirrored);
      }
    }

    void clampPet(Pet &p) {
      if (p.avatar == NULL) {
        return;
      }
      if (p.avatar->x < PET_WALK_MIN_X) {
        p.avatar->x = PET_WALK_MIN_X;
        p.avatar->velocity.x = fabs(p.avatar->velocity.x);
        if (p.pose == TOTORO_POSE_WALK) {
          setMirrored(p, !white());  // bounced off the left wall, now heading right
        }
        p.avatar->requestRedraw();
      }
      // Wider pets get less horizontal room; clamp against their own width.
      float maxX = PET_WALK_MAX_X - p.avatar->width;
      if (p.avatar->x > maxX) {
        p.avatar->x = maxX;
        p.avatar->velocity.x = -fabs(p.avatar->velocity.x);
        if (p.pose == TOTORO_POSE_WALK) {
          setMirrored(p, white());
        }
        p.avatar->requestRedraw();
      }
    }

    // First nine regions are compatibility aliases for shared scene poses.
    enum { WHITE_STAND=9, WHITE_SIT=13, WHITE_WALK=16, WHITE_HOP=24,
           WHITE_HANDS=WHITE_HOME_BODY_REGION_COUNT+5 };
    bool white() const { return pets[0].asset==&white_home; }
    unsigned long idleSince=0, hopSince=0, bathSince=0;
    int whiteEyes=0, bathFrame=-1;
    Attachment *paws=NULL;

    void whiteFrame(Pet &p,int body,int eyes) {
      whiteEyes=eyes;
      if (p.faceRegion!=body) applyPoseFrame(p,body);
      else updateFace(p);
    }

    void startHop(Pet &p,unsigned long now) {
      hasWalkTarget=false;
      hopSince=now;
      p.pose=TOTORO_POSE_JUMP;
      p.avatar->setVelocity(0,0);
      setMirrored(p,p.avatar->x>100);
      whiteFrame(p,WHITE_HOP,0);
    }

    void advanceWhite(Pet &p,unsigned long now) {
      unsigned long age=now-idleSince;
      if (p.pose==TOTORO_POSE_JUMP) {
        unsigned long elapsed=now-hopSince;
        for (int i=0;i<13;i++) {
          if (elapsed<hop_duration_ms[i]) {
            p.avatar->setPos(p.avatar->x,petGroundY(p)-hop_lift_px[i]);
            whiteFrame(p,WHITE_HOP+i,hop_blink[i]);
            return;
          }
          elapsed-=hop_duration_ms[i];
        }
        p.avatar->setPos(p.avatar->x,petGroundY(p));
        if (chase == Pouncing) finishChase(now);
        else wakePet(p,now);
      } else if (p.pose==TOTORO_POSE_WALK) {
        whiteFrame(p,WHITE_WALK+((now-p.poseFrameMs)/100)%8,0);
      } else if (p.pose==TOTORO_POSE_SIT || p.pose==TOTORO_POSE_SLEEP) {
        unsigned phase=age%2800;
        int lift=phase<950?0:phase<1370?1:phase<2160?2:1;
        whiteFrame(p,WHITE_SIT+lift,p.pose==TOTORO_POSE_SLEEP?1:(age%3900>3750?2:0));
      } else if (p.pose==TOTORO_POSE_STAND || p.pose==TOTORO_POSE_DANCE) {
        unsigned t=age%8220;
        int lift=t<4020?0:t<4150?1:t<4300?2:t<5350?3:t<5510?2:t<5650?1:0;
        if (p.pose==TOTORO_POSE_DANCE) lift=3;
        bool blink=(t>=1750 && t<1890)||(t>=4920 && t<5080)||(t>=7290 && t<7420);
        whiteFrame(p,WHITE_STAND+lift,blink?2:0);
      }
    }

    // Ambient sprites use the same dirty rectangles as the pet. The final
    // transparent cell hides a sprite without sweeping it across the display.
    enum MeadowCell { WingsOpen, WingsClosed, Leaf, Nut, Heart, Hidden };
    struct MeadowSprite {
      Avatar *actor = nullptr;
      int frame = Hidden;
      void show(int cell, int x, int y) {
        if (cell != frame) {
          SpriteSheet(&meadow_motion).applyRegion(actor, 16*cell, 0, 16, 16);
          actor->requestRedraw();
          frame = cell;
        }
        actor->setPos(x, y);
      }
      void hide() { show(Hidden, actor->x, actor->y); }
    };
    MeadowSprite butterfly, leaves[2], acorn;
    Avatar *gatherHands = nullptr;
    enum GatherPhase { Waiting, Falling, Approaching, Holding };
    GatherPhase gather = Waiting;
    uint32_t meadowStart, gatherStart, nextDrop;
    int nutX;

    void addMeadowSprite(MeadowSprite &s) {
      s.frame = Hidden;
      s.actor = SpriteSheet(&meadow_motion).createAvatar(0, 0, 16*Hidden, 0, 16, 16);
      appendAvatar(s.actor);
    }

    void initMeadow(uint32_t now) {
      meadowStart = now;
      chase = FreeFlight;
      nextChase = now + random(16000, 23001);
      nextDrop = now + 5200;
      gather = Waiting;
      addMeadowSprite(butterfly);
      for (auto &leaf : leaves) addMeadowSprite(leaf);
      for (auto &h : hearts) addMeadowSprite(h);
      heartsShowing = false;
      if (white()) {
        // Keep the nut above the short hands, just like the food layer.
        gatherHands = SpriteSheet(&meadow_motion).createAvatar(0, 0, 16*Hidden, 0, 16, 11);
        appendAvatar(gatherHands);
        addMeadowSprite(acorn);
      }
      animateMeadow(now);
    }

    enum ChasePhase { FreeFlight, Teasing, Pursuit, Pouncing, FlyingAway };
    ChasePhase chase = FreeFlight;
    uint32_t chaseSince, nextChase;
    int chaseDir, chaseDistance, escapeX, escapeY;

    // Blend with the normal flight path so neither a landing nor an
    // interruption teleports the butterfly across the screen.
    void chaseFlight(uint32_t now, int &x, int &y) {
      if (chase == FreeFlight) return;
      uint32_t age = now - chaseSince;
      if (chase == FlyingAway) {
        if (age >= 1500) {
          chase = FreeFlight;
          return;
        }
        float t = age / 1500.0f;
        x = escapeX + lroundf((x-escapeX)*t);
        y = escapeY + lroundf((y-escapeY)*t - 16*sinf(3.14159f*t));
        return;
      }
      const Pet &p = pets[0];
      int cx = (int)p.avatar->x + p.frameW/2;
      int lead = 30;
      int hover = PET_GROUND_Y - 74 + lroundf(4*sinf(age*0.013f));
      if (chase == Pursuit) {
        // Ease closer as Totoro reaches the end of the run.
        int remaining = abs((int)p.avatar->x - walkTargetX);
        lead = 12 + min(18, remaining);
      } else if (chase == Pouncing) {
        // The approved hop leaves the ground at 920 ms and peaks at 1100 ms.
        float dodge = age < 980 ? 0.0f : (age > 1480 ? 1.0f : (age-980)/500.0f);
        lead = 12 + lroundf(20*dodge);
        hover = PET_GROUND_Y - 74 - lroundf(41*dodge);
      }
      float t = chase == Teasing && age < 1300 ? age/1300.0f : 1.0f;
      t = t*t*(3-2*t);
      x += lroundf((cx + chaseDir*lead - 8 - x)*t);
      y += lroundf((hover - y)*t);
    }

    void finishChase(uint32_t now) {
      if (chase == FreeFlight || chase == FlyingAway) return;
      escapeX = butterfly.actor->x;
      escapeY = butterfly.actor->y;
      chase = FlyingAway;
      chaseSince = now;
      nextChase = now + random(42000, 76001);
      Pet &p = pets[0];
      hasWalkTarget = false;
      p.avatar->setVelocity(0, 0);
      p.avatar->setPos(p.avatar->x, petGroundY(p));
      p.pose = PetTotoroState::isSick() ? TOTORO_POSE_SIT : TOTORO_POSE_STAND;
      setMirrored(p, false);
      applyPoseFrame(p, p.pose == TOTORO_POSE_SIT ? TOTORO_RGN_SIT : TOTORO_RGN_STAND);
      p.nextPoseMs = now + PET_ATTENTION_HOLD_MS;
    }

    bool updateChase(uint32_t now, bool busy) {
      if (!white() || chase == FlyingAway) return false;
      Pet &p = pets[0];
      if (PetTotoroState::isSick() || PetTotoroState::stats().hunger < PET_HUNGRY_POSE_THRESHOLD) {
        finishChase(now);
        return false;
      }
      if (chase == FreeFlight) {
        if (busy || petPressed || hasWalkTarget || gather != Waiting ||
            (int32_t)(now-nextChase) < 0 || (int32_t)(nextDrop-now) < 7000 ||
            (int32_t)(napDueMs-now) < 7000 || bedtime() ||
            (p.pose != TOTORO_POSE_STAND && p.pose != TOTORO_POSE_SIT)) return false;
        chaseDir = p.avatar->x < (PET_WALK_MIN_X+PET_WALK_MAX_X-p.frameW)/2 ? 1 : -1;
        chaseDistance = random(48, 69);
        chaseSince = now;
        chase = Teasing;
        p.pose = TOTORO_POSE_STAND;
        setMirrored(p, false);
      }
      if (chase == Teasing) {
        if (now-chaseSince < 1650) {
          whiteFrame(p, WHITE_STAND + (now-chaseSince >= 980 ? 2 : 0), 0);
        } else {
          chase = Pursuit;
          walkTo((int)p.avatar->x + chaseDir*chaseDistance, now, false);
          p.avatar->setVelocity(chaseDir*2.5f, 0);
        }
      } else if (chase == Pursuit) {
        if (hasWalkTarget) {
          advanceWhite(p, now);
        } else {
          chase = Pouncing;
          chaseSince = now;
          startHop(p, now);
          setMirrored(p, chaseDir < 0);
        }
      } else {
        advanceWhite(p, now);
      }
      return true;
    }

    void animateMeadow(uint32_t now) {
      uint32_t elapsed = now - meadowStart;
      float angle = (elapsed % 15800) * (6.2831853f / 15800);
      int x = 112 + lroundf(92 * sinf(angle));
      int y = 178 + lroundf(25 * sinf(2*angle) + 11 * cosf(5*angle) + 3 * sinf(17*angle));
      chaseFlight(now, x, y);
      butterfly.show(elapsed % 280 < 160 ? WingsOpen : WingsClosed, x, y);
      for (int i = 0; i < 2; ++i) {
        uint32_t age = (elapsed + (i ? 4700 : 0)) % (i ? 11600 : 9100);
        if (age >= 5200) {
          leaves[i].hide();
          continue;
        }
        float t = age / 5200.0f;
        float sway = sinf(15*t);
        int lx = (i ? 190 : 48) + lroundf((i ? -36 : 34)*t + 14*sway);
        int ly = (i ? 103 : 75) + lroundf(134*t + 4*sinf(30*t));
        leaves[i].actor->setFlipX(cosf(15*t) < 0);
        leaves[i].show(Leaf, lx, ly);
      }
      animateHearts(now);
    }

    void dropAcorn(uint32_t now) {
      Pet &p = pets[0];
      if (!white() || gather != Waiting || dragging || dropping || petPressed ||
          PetTotoroState::isSick() || p.pose == TOTORO_POSE_JUMP || p.pose == TOTORO_POSE_SLEEP)
        return;
      // Pick the farther side of the crown so the walk is always visible.
      nutX = p.avatar->x + p.frameW/2 < 84 ? 122 : 50;
      hasWalkTarget = false;
      p.avatar->setVelocity(0, 0);
      p.pose = TOTORO_POSE_STAND;
      setMirrored(p, false);
      gatherStart = now;
      gather = Falling;
      whiteFrame(p, WHITE_STAND, 0);
    }

    void endGather(uint32_t now) {
      if (gather == Waiting) return;
      gather = Waiting;
      nextDrop = now + random(24000, 41000);
      acorn.hide();
      SpriteSheet(&meadow_motion).applyRegion(gatherHands, 16*Hidden, 0, 16, 11);
      gatherHands->requestRedraw();
      hasWalkTarget = false;
      Pet &p = pets[0];
      p.avatar->setVelocity(0, 0);
      p.pose = PetTotoroState::isSick() ? TOTORO_POSE_SIT : TOTORO_POSE_STAND;
      setMirrored(p, false);
      applyPoseFrame(p, p.pose == TOTORO_POSE_SIT ? TOTORO_RGN_SIT : TOTORO_RGN_STAND);
      p.nextPoseMs = now + PET_ATTENTION_HOLD_MS;
    }

    // True while this sequence owns the pet pose. Movement and arrival use
    // the normal walk target code, so slow frames cannot skip the pickup.
    bool updateGather(uint32_t now, bool busy) {
      if (!white()) return false;
      Pet &p = pets[0];
      if (PetTotoroState::isSick()) {
        endGather(now);
        return false;
      }
      if (gather == Waiting && !busy && (int32_t)(now-nextDrop) >= 0 &&
          PetTotoroState::stats().hunger >= PET_HUNGRY_POSE_THRESHOLD &&
          (p.pose == TOTORO_POSE_STAND || p.pose == TOTORO_POSE_SIT))
        dropAcorn(now);
      if (gather == Waiting) return false;

      uint32_t age = now - gatherStart;
      if (gather == Falling) {
        int startX = nutX < 84 ? 38 : 93;
        float t = age < 1050 ? age / 1050.0f : 1.0f;
        int y = 94 + lroundf((PET_GROUND_Y-8-94)*t*t);
        if (age >= 1050 && age < 1450) {
          float u = (age-1050)/400.0f;
          y -= lroundf(4*18*u*(1-u));
        } else if (age >= 1450 && age < 1650) {
          float u = (age-1450)/200.0f;
          y -= lroundf(4*5*u*(1-u));
        }
        acorn.show(Nut, startX + lroundf((nutX-startX)*t) - 8, y-8);
        whiteFrame(p, WHITE_STAND + (age < 900 ? 2 : 0), 0);
        if (age >= 1650) {
          gather = Approaching;
          walkTo(nutX - p.frameW/2, now, false);
        }
      } else if (gather == Approaching) {
        if (hasWalkTarget) {
          advanceWhite(p, now);
        } else {
          gather = Holding;
          gatherStart = now;
          p.pose = TOTORO_POSE_SIT;
          setMirrored(p, false);
          whiteFrame(p, WHITE_SIT, 0);
        }
      } else if (age < 1500) {
        int lift = age < 500 ? age*5/500 : 5;
        int pose = lift < 2 ? 0 : (lift < 4 ? 1 : 2);
        whiteFrame(p, WHITE_SIT + pose, age > 900 ? 1 : 0);
        SpriteSheet(&white_home).applyRegion(gatherHands,
            SpriteSheet::readRegion(white_homeRegions, WHITE_HANDS + pose));
        gatherHands->setPos(nutX-8, PET_GROUND_Y-15-lift);
        gatherHands->requestRedraw();
        acorn.show(Nut, nutX-8, PET_GROUND_Y-16-lift);
      } else if (age < 2350) {
        if (acorn.frame != Heart) {
          SpriteSheet(&meadow_motion).applyRegion(gatherHands, 16*Hidden, 0, 16, 11);
          gatherHands->requestRedraw();
        }
        acorn.show(Heart, nutX-8, PET_GROUND_Y-55-(age-1500)/60);
      } else {
        endGather(now);
      }
      return true;
    }

    void updateWhiteMeal(unsigned long now) {
      if ((int32_t)(now-eatPhaseUntilMs)<0) return;
      if (++eatPhase >= int(sizeof(whiteMeal)/sizeof(whiteMeal[0]))) {
        finishEating(now);
        return;
      }
      const MealKey &key=whiteMeal[eatPhase];
      eatPhaseUntilMs+=key.ms;
      whiteFrame(pets[0],WHITE_SIT+key.body,key.eyes);
      if (key.hands>=0) {
        SpriteSheet(&white_home).applyRegion(paws,SpriteSheet::readRegion(white_homeRegions,WHITE_HANDS+key.hands));
        paws->updatePos(now);
      } else paws->setPos(-100,360);
      if (key.food>=0) {
        SpriteSheet(&white_food).applyRegion(foodAttach,SpriteSheet::readRegion(white_foodRegions,mealRegion[key.food]));
        foodAttach->setAttachOffset(13,key.y);
        foodAttach->updatePos(now);
      } else foodAttach->setPos(-100,360);
      paws->requestRedraw();
      foodAttach->requestRedraw();
    }

    // The approved bath is a 60x80 crop at 4x. Delta spans must be
    // played in order. Each update touches only changed pixels.
    void updateBath(unsigned long now) {
      if (bathFrame>=40) {
        if (now-bathSince>=4000) {
          bathFrame=-1;
          deferNap(now);
          repaintRoom();
        }
        return;
      }
      if (now-bathSince < (unsigned)bathFrame*100) return;
      const uint8_t *ptr=bathChanges+bathStart[bathFrame];
      const uint8_t *end=bathChanges+bathStart[++bathFrame];
      _tft->startWrite();
      while (ptr<end) {
        int pos=ptr[0]+256*ptr[1], len=ptr[2];
        ptr+=3;
        for (int i=0;i<len;++i) {
          uint16_t c=bathColors[*ptr++];
          for (int j=0;j<4;j++) renderbuf[0][4*i+j]=c;
        }
        _tft->setAddrWindow(4*(pos%60),4*(pos/60),4*len,4);
        for (int j=0;j<4;++j) _tft->pushPixels(renderbuf[0],4*len);
      }
      _tft->endWrite();
    }

    void applyPoseFrame(Pet &p, int regionIndex) {
      if (white() && regionIndex<9) {
        idleSince=millis();
        whiteEyes=p.pose==TOTORO_POSE_SLEEP?1:0;
      }
      if (p.avatar == NULL) {
        return;
      }
      if (p.asset != NULL) {
        SpriteSheet sheet(p.asset);
        sheet.applyRegion(p.avatar, SpriteSheet::readRegion(p.regions, regionIndex));
      } else {
        SpriteSheet sheet(p.bitmap, p.mask, p.sheetW, p.sheetH);
        sheet.applyRegion(p.avatar, SpriteSheet::readRegion(p.regions, regionIndex));
      }
      p.faceRegion = regionIndex;
      p.avatar->requestRedraw();
      updateFace(p);
    }

    // ---- eating animation --------------------------------------------------

    void applyFoodFrame(int frame) {
      if (foodAttach == NULL) {
        return;
      }
      SpriteSheet food(sprite_grocery_food, sprite_grocery_foodMask,
                       SPRITE_GROCERY_FOOD_WIDTH, SPRITE_GROCERY_FOOD_HEIGHT);
      food.applyRegion(foodAttach,
                       SpriteSheet::readRegion(sprite_grocery_foodRegions, mealRegion[frame]));
      foodAttach->requestRedraw();
    }

    // Sit Totoro down and attach the just-bought food to it, starting on the
    // "new" frame. Consumes the PendingMeal (its effect lands in finishEating).
    void startEating(unsigned long now) {
      Pet &p = pets[0];
      if (p.avatar == NULL) {
        PendingMeal::clear();
        return;
      }

      mealHunger = PendingMeal::hunger();
      mealHappiness = PendingMeal::happiness();
      for (int i = 0; i < 3; i++) {
        mealRegion[i] = PendingMeal::region(i);
      }
      PendingMeal::clear();

      // Hold still, sitting face-on, while eating.
      p.pose = TOTORO_POSE_SIT;
      p.avatar->setVelocity(0, 0);
      setMirrored(p, false);
      applyPoseFrame(p, TOTORO_RGN_SIT);

      if (white()) {
        paws=new Attachment(12,36,p.avatar,16,11,NULL,NULL);
        foodAttach=new Attachment(13,37,p.avatar,14,12,NULL,NULL);
        appendAvatar(paws);
        appendAvatar(foodAttach);
        eating=true;
        eatPhase=-1;
        eatPhaseUntilMs=now;
        updateWhiteMeal(now);
        addSound(NOTE_E4,noteDurationMs(16,700));
        return;
      }
      SpriteSheetRegion r = SpriteSheet::readRegion(sprite_grocery_foodRegions, mealRegion[0]);
      // Hold the food low-centre (belly/paws), just above the ground.
      int16_t ax = ((int16_t)p.frameW - (int16_t)r.width) / 2;
      int16_t ay = (int16_t)p.frameH - (int16_t)r.height - 6;
      foodAttach = new Attachment(ax, ay, p.avatar, r.width, r.height,
                                  sprite_grocery_food, sprite_grocery_foodMask);
      applyFoodFrame(0);
      foodAttach->updatePos(now);
      appendAvatar(foodAttach);  // appended last -> drawn in front of Totoro

      eating = true;
      eatPhase = 0;
      eatPhaseUntilMs = now + PET_EAT_PHASE_MS;
      addSound(NOTE_E4, noteDurationMs(16, 700));
    }

    void updateEating(unsigned long now) {
      if (white()) { updateWhiteMeal(now); return; }
      if (now >= eatPhaseUntilMs) {
        eatPhase++;
        if (eatPhase >= 3) {
          finishEating(now);
          return;
        }
        applyFoodFrame(eatPhase);  // half, then eaten
        eatPhaseUntilMs = now + (eatPhase == 2 ? PET_EAT_FINAL_MS : PET_EAT_PHASE_MS);
        addSound(NOTE_C4, noteDurationMs(16, 700));  // a little "nom"
      }
      if (foodAttach != NULL) {
        foodAttach->updatePos(now);
      }
      if (eyeAttach != NULL) {
        eyeAttach->updatePos(now);
      }
    }

    void finishEating(unsigned long now) {
      eating = false;
      if (paws) { paws->setPos(-100,360); paws->requestRedraw(); }
      // Park the empty food off-screen so renderScene erases it (it is freed on
      // destroyScene); keep the pointer valid until then.
      if (foodAttach != NULL) {
        foodAttach->x = -100;
        foodAttach->y = SCREENHEIGHT + 40;
        foodAttach->requestRedraw();
      }

      PetTotoroState::adjustHunger(mealHunger);
      if (mealHunger > 0) {
        mealSootAtMs = now + PET_SOOT_AFTER_MEAL_MIN_MS +
                       (unsigned long)random(0, PET_SOOT_AFTER_MEAL_MAX_MS - PET_SOOT_AFTER_MEAL_MIN_MS);
      }
      PetTotoroState::adjustHappiness(mealHappiness);
      PetTotoroState::addCareXP(PET_EAT_CARE_XP);
      PetSave::save();
      mlLogCareState();

      snprintf(rewardToast, sizeof(rewardToast), "Yum! +%d", mealHunger);
      rewardToastUntilMs = now + PET_REWARD_TOAST_MS;

      chooseNewPose(pets[0], now);  // resume wandering
      renderScene(true);            // clear the food + repaint the pet
      drawRewardToast();
      addSound(NOTE_G5, noteDurationMs(10, 900));
      addSound(NOTE_C6, noteDurationMs(10, 900));
    }

    // Pick a random posture and hold it for a few seconds. Walking gets a random
    // left/right velocity and animates its two frames; the other poses sit still.
    void chooseNewPose(Pet &p, unsigned long now) {
      p.nextPoseMs = now + PET_POSE_MIN_MS + random(0, PET_POSE_MAX_MS - PET_POSE_MIN_MS);
      if (p.avatar == NULL) {
        return;
      }

      hasWalkTarget = false;
      const PetTotoroStats &mood = PetTotoroState::stats();

      // An empty stomach beats every other urge: stand still and clutch it.
      if (p.hasEyes && mood.hunger < PET_HUNGRY_POSE_THRESHOLD) {
        p.pose = TOTORO_POSE_HUNGRY;
        p.avatar->setVelocity(0, 0);
        setMirrored(p, false);
        applyPoseFrame(p, TOTORO_RGN_HUNGRY);
        return;
      }

      // Settle before dozing. A nap never interrupts an errand or a meal.
      const bool tired = (int32_t)(now - napDueMs) >= 0;
      if (tired && p.pose == TOTORO_POSE_SIT) {
        p.pose = TOTORO_POSE_SLEEP;
        p.poseFrameB = false;
        p.poseFrameMs = now;
        p.nextPoseMs = now + random(PET_NAP_MIN_MS, PET_NAP_MAX_MS);
        p.avatar->setVelocity(0, 0);
        setMirrored(p, false);
        applyPoseFrame(p, TOTORO_RGN_SIT);
        return;
      }

      bool quiet = mood.happiness < PET_STAT_PER_PIP;
      int pick = random(100);
      if (white() && !tired && !quiet && pick>=85) {
        startHop(p,now);
        return;
      }
      if (!tired && !quiet && pick < 50) {
        // Choose a reachable destination with room for at least a few steps.
        int last = PET_WALK_MAX_X - p.avatar->width;
        int x = (int)p.avatar->x;
        int dest = random(PET_WALK_MIN_X, last + 1);
        if (abs(dest - x) < 24) {
          dest = x < (PET_WALK_MIN_X + last) / 2 ? last : PET_WALK_MIN_X;
        }
        walkTo(dest, now, false, true);
        return;
      }
      p.pose = (tired || quiet || pick < 80) ? TOTORO_POSE_SIT
             : (pick >= 96 && mood.happiness >= 60) ? TOTORO_POSE_DANCE
             : TOTORO_POSE_STAND;
      switch (p.pose) {
        case TOTORO_POSE_SIT:
          p.nextPoseMs = now + (tired ? 4000L : random(6000, 15000));
          p.avatar->setVelocity(0, 0);
          // Half the time it flops down side-on, keeping the way it faced.
          if (!white() && p.hasEyes && random(0, 2) == 0) {
            applyPoseFrame(p, TOTORO_RGN_SIT_SIDE);
          } else {
            setMirrored(p, false);
            applyPoseFrame(p, TOTORO_RGN_SIT);
          }
          break;
        case TOTORO_POSE_DANCE:
          p.avatar->setVelocity(0, 0);
          setMirrored(p, false);
          p.poseFrameB = false;
          p.poseFrameMs = now;
          applyPoseFrame(p, TOTORO_RGN_DANCE);
          break;
        case TOTORO_POSE_STAND:
        default:
          if (white()) p.nextPoseMs=now+8220;
          p.avatar->setVelocity(0, 0);
          setMirrored(p, false);
          applyPoseFrame(p, TOTORO_RGN_STAND);
          break;
      }
    }

    void updatePose(unsigned long now) {
      if (roomState != PET_ROOM_ACTIVE || PetTotoroState::isSick()) {
        return;  // a sick pet just sits there listlessly
      }
      Pet &p = pets[0];
      if (p.avatar == NULL) {
        return;
      }
      // Hunger overrides the timer in both directions, so feeding the pet
      // perks it up straight away instead of after the pose hold expires.
      bool starving = p.hasEyes && PetTotoroState::stats().hunger < PET_HUNGRY_POSE_THRESHOLD;
      bool due = (int32_t)(now - p.nextPoseMs) >= 0;
      if (white() && p.pose==TOTORO_POSE_JUMP) {
        if (!starving) { advanceWhite(p,now); return; }
        p.avatar->setPos(p.avatar->x,petGroundY(p));
      }
      if (!starving && p.pose == TOTORO_POSE_SLEEP) {
        if (due && !bedtime()) {
          wakePet(p, now);
          return;
        }
        if (due) {
          p.nextPoseMs = now + PET_NAP_MAX_MS;  // sleeps on through the night
        }
        if (white()) { advanceWhite(p,now);
        } else if (now - p.poseFrameMs >= 1400) {
          p.poseFrameMs = now;
          p.poseFrameB = !p.poseFrameB;
        }
        return;
      }
      if (due || starving != (p.pose == TOTORO_POSE_HUNGRY)) {
        chooseNewPose(p, now);
        return;
      }
      if (white()) { advanceWhite(p,now); return; }
      if (p.pose == TOTORO_POSE_WALK && (now - p.poseFrameMs) >= PET_WALK_FRAME_MS) {
        p.poseFrameMs = now;
        p.poseFrameB = !p.poseFrameB;
        applyPoseFrame(p, p.poseFrameB ? TOTORO_RGN_WALK_B : TOTORO_RGN_WALK_A);
      }
      if (p.pose == TOTORO_POSE_DANCE && (now - p.poseFrameMs) >= PET_DANCE_FRAME_MS) {
        p.poseFrameMs = now;
        p.poseFrameB = !p.poseFrameB;
        setMirrored(p, p.poseFrameB);
      }
    }

    // Very low happiness -> Totoro may leave after a grace period.
    void updateLifeState(unsigned long now) {
      if (roomState != PET_ROOM_ACTIVE) {
        return;
      }
      const PetTotoroStats &stats = PetTotoroState::stats();
      if (stats.happiness <= PET_ESCAPE_HAPPINESS) {
        if (unhappySinceMs == 0) {
          enterUnhappy(now);
        } else if (now - unhappySinceMs >= PET_UNHAPPY_GRACE_MS) {
          triggerEscape();
        }
      } else if (unhappySinceMs != 0) {
        unhappySinceMs = 0;
        addSound(NOTE_E5, noteDurationMs(16, 900));
        renderFullScreen();
        drawClock(true);
        chooseNewPose(pets[0], now);
      }
    }

    void enterUnhappy(unsigned long now) {
      unhappySinceMs = now;
      if (pets[0].avatar != NULL) {
        pets[0].avatar->setVelocity(0, 0);
      }
      pets[0].pose = TOTORO_POSE_SIT;
      setMirrored(pets[0], false);
      applyPoseFrame(pets[0], TOTORO_RGN_SIT);
      addSound(NOTE_G3, noteDurationMs(10, 500));
      addSound(NOTE_E3, noteDurationMs(10, 500));
      requestRender();
    }

    int activeSootCount() const {
      int count = 0;
      for (int i = 0; i < MAX_SOOT; i++) {
        if (sootSlots[i].active) {
          count++;
        }
      }
      return count;
    }

    void scheduleSoot(unsigned long now) {
      nextSootSpawnMs = now + PET_SOOT_SPAWN_MIN_MS +
                        (unsigned long)random(0, PET_SOOT_SPAWN_MAX_MS - PET_SOOT_SPAWN_MIN_MS);
    }

    void updateSoot(unsigned long now) {
      if (roomState != PET_ROOM_ACTIVE || eating) {
        return;
      }
      if (mealSootAtMs != 0 && (long)(now - mealSootAtMs) >= 0) {
        mealSootAtMs = 0;
        spawnSoot(true);
      }
      if ((long)(now - nextSootSpawnMs) >= 0) {
        scheduleSoot(now);
        spawnSoot();
      }
    }

    // Somewhere along the ground line, clear of the other soot if there is room.
    void pickSootSpot(int16_t *x, int16_t *y) {
      for (int attempt = 0; attempt < 8; attempt++) {
        *x = PET_WALK_MIN_X + random(0, PET_WALK_MAX_X - PET_WALK_MIN_X - PET_SOOT_SIZE);
        *y = PET_GROUND_Y - PET_SOOT_SIZE - random(0, PET_SOOT_GROUND_JITTER);
        bool clear = true;
        for (int i = 0; i < MAX_SOOT && clear; i++) {
          if (sootSlots[i].active && abs((int)sootSlots[i].x - *x) < PET_SOOT_SPACING) {
            clear = false;
          }
        }
        if (clear) {
          return;
        }
      }
    }

    // A soot "pooped out" lands just behind Totoro, on whichever side has room.
    bool pickSootBesidePet(int16_t *x, int16_t *y) {
      const Pet &p = pets[0];
      if (p.avatar == NULL) {
        return false;
      }
      int16_t behind = p.avatar->x - PET_SOOT_SIZE + 4;
      int16_t ahead = p.avatar->x + p.avatar->width - 4;
      int16_t sx = behind >= PET_WALK_MIN_X ? behind : ahead;
      if (sx + PET_SOOT_SIZE > PET_WALK_MAX_X) {
        return false;
      }
      for (int i = 0; i < MAX_SOOT; i++) {
        if (sootSlots[i].active && abs((int)sootSlots[i].x - sx) < PET_SOOT_SPACING) {
          return false;
        }
      }
      *x = sx;
      *y = PET_GROUND_Y - PET_SOOT_SIZE - random(0, PET_SOOT_GROUND_JITTER / 2);
      return true;
    }

    void spawnSoot(bool fromPet = false) {
      for (int i = 0; i < MAX_SOOT; i++) {
        if (sootSlots[i].active) {
          continue;
        }

        int variant = random(0, PET_SOOT_VARIANT_COUNT);
        int16_t spawnX = 0, spawnY = 0;
        if (!fromPet || !pickSootBesidePet(&spawnX, &spawnY)) {
          pickSootSpot(&spawnX, &spawnY);
        }
        if (fromPet) {
          addSound(NOTE_G4, noteDurationMs(16, 700));  // plop
          addSound(NOTE_C4, noteDurationMs(16, 700));
        }

        SpriteSheet sheet(sprite_soot, sprite_sootMask, SPRITE_SOOT_WIDTH, SPRITE_SOOT_HEIGHT);
        sheet.applyRegion(sootSlots[i].avatar, SpriteSheet::readRegion(sprite_sootRegions, variant));
        sootSlots[i].avatar->setPos(spawnX, spawnY);
        sootSlots[i].x = spawnX;
        sootSlots[i].y = spawnY;
        sootSlots[i].avatar->setVelocity(0, 0);
        sootSlots[i].avatar->requestRedraw();
        sootSlots[i].active = true;
        sootSlots[i].variant = variant;

        PetTotoroState::adjustCleanness(-PET_STAT_PER_PIP);
        addSound(NOTE_C4, noteDurationMs(32, 700));
        requestRender();
        return;
      }
    }

    int sootAt(uint16_t touchX, uint16_t touchY) {
      for (int i = 0; i < MAX_SOOT; i++) {
        if (sootSlots[i].active && sootSlots[i].avatar != NULL &&
            sootSlots[i].avatar->contains(touchX, touchY)) {
          return i;
        }
      }
      return -1;
    }

    void cleanSoot(int i) {
      sootSlots[i].active = false;
      sootSlots[i].avatar->setPos(-40, SCREENHEIGHT + 20);
      sootSlots[i].avatar->requestRedraw();
      PetTotoroState::adjustCleanness(PET_STAT_PER_PIP);
      PetTotoroState::addCareXP(PET_CARE_XP_CLEAN);
      addSound(NOTE_E5, noteDurationMs(20, 900));
      requestRender();
    }

    // ---- Broom -----------------------------------------------------------------

    Avatar *broom = NULL;
    Avatar *sparkles[PET_SPARKLE_COUNT] = {NULL};
    int16_t sparkleX[PET_SPARKLE_COUNT] = {0};
    int16_t sparkleY[PET_SPARKLE_COUNT] = {0};
    int sparkleFrame[PET_SPARKLE_COUNT] = {0};
    bool broomOut = false;
    bool sweeping = false;
    int broomFrame = -1;
    int16_t broomX = 0, broomY = 0;
    unsigned long sweepSinceMs = 0, lastSweepTouchMs = 0, broomUsedMs = 0;
    int sweptThisRound = 0;
    bool sparkling = false;
    unsigned long sparkleSinceMs = 0;
    unsigned long nextSootHintMs = 0;

    void initBroom() {
      SpriteSheet sheet(sprite_broom, sprite_broomMask, SPRITE_BROOM_WIDTH, SPRITE_BROOM_HEIGHT);
      broom = sheet.createAvatar(-60, SCREENHEIGHT + 20, SpriteSheet::readRegion(sprite_broomRegions, 1));
      appendAvatar(broom);
      for (int i = 0; i < PET_SPARKLE_COUNT; i++) {
        sparkles[i] = sheet.createAvatar(-30, SCREENHEIGHT + 20,
                                         SpriteSheet::readRegion(sprite_broomRegions, PET_BROOM_RGN_SPARKLE_SMALL));
        sparkleFrame[i] = PET_BROOM_RGN_SPARKLE_SMALL;
        appendAvatar(sparkles[i]);
      }
      broomOut = false;
      sweeping = false;
      broomFrame = 1;
      sparkling = false;
      nextSootHintMs = 0;
    }

    void takeBroom(unsigned long now) {
      if (activeSootCount() == 0) {
        addSound(NOTE_E5, noteDurationMs(16, 900));
        showSpeech("My room is already clean!");
        return;
      }
      broomOut = true;
      sweeping = false;
      sweptThisRound = 0;
      broomUsedMs = now;
      addSound(NOTE_C5, noteDurationMs(16, 900));
      addSound(NOTE_G5, noteDurationMs(16, 900));
      showSpeech("Sweep the soot away!");
    }

    void hideBroom() {
      sweeping = false;
      if (broom != NULL) {
        broom->setPos(-60, SCREENHEIGHT + 20);
        broom->requestRedraw();
      }
    }

    void putBroomAway() {
      hideBroom();
      broomOut = false;
    }

    void hintBroom(unsigned long now) {
      if ((long)(now - nextSootHintMs) < 0) {
        return;
      }
      nextSootHintMs = now + PET_SOOT_HINT_GAP_MS;
      addSound(NOTE_A4, noteDurationMs(16, 800));
      showSpeech("Use the broom to sweep it!");
    }

    // The broom follows the finger, rocking through its three frames; soot under
    // the bristles on any frame is swept up.
    void updateBroom(unsigned long now, bool down, uint16_t touchX, uint16_t touchY) {
      if (broom == NULL) {
        return;
      }
      if (down) {
        if (!sweeping) {
          sweeping = true;
          sweepSinceMs = now;
          broomFrame = -1;
        }
        broomX = (int16_t)touchX;
        broomY = (int16_t)touchY;
        lastSweepTouchMs = now;
        broomUsedMs = now;
      }
      if (sweeping && !down && now - lastSweepTouchMs >= PET_BROOM_LINGER_MS) {
        hideBroom();
      }
      if (!sweeping) {
        if (now - broomUsedMs >= PET_BROOM_IDLE_MS) {
          putBroomAway();
        }
        return;
      }

      static const int8_t SWEEP[4] = {0, 1, 2, 1};
      int frame = SWEEP[((now - sweepSinceMs) / PET_BROOM_FRAME_MS) % 4];
      int16_t sway = (int16_t)((frame - 1) * PET_BROOM_SWAY_PX);
      if (frame != broomFrame) {
        SpriteSheet sheet(sprite_broom, sprite_broomMask, SPRITE_BROOM_WIDTH, SPRITE_BROOM_HEIGHT);
        sheet.applyRegion(broom, SpriteSheet::readRegion(sprite_broomRegions, frame));
        if (frame != 1) {
          addSound(NOTE_C7, noteDurationMs(64, 400));  // swish
        }
        broomFrame = frame;
      }
      // Bristle tips just below the finger, so the broom is not hidden under it.
      broom->setPos(broomX + sway - (int16_t)(broom->width / 2), broomY + 4 - (int16_t)broom->height);
      broom->requestRedraw();
      sweepAt(now, broomX + sway, broomY);
    }

    void sweepAt(unsigned long now, int16_t x, int16_t y) {
      for (int i = 0; i < MAX_SOOT; i++) {
        if (!sootSlots[i].active || sootSlots[i].avatar == NULL) {
          continue;
        }
        int16_t cx = sootSlots[i].x + PET_SOOT_SIZE / 2;
        int16_t cy = sootSlots[i].y + PET_SOOT_SIZE / 2;
        if (abs(cx - x) > PET_BROOM_REACH_X || cy < y - PET_BROOM_REACH_UP ||
            cy > y + PET_BROOM_REACH_DOWN) {
          continue;
        }
        if (sweptThisRound < PET_SPARKLE_COUNT) {
          sparkleX[sweptThisRound] = cx;
        }
        sweptThisRound++;
        cleanSoot(i);
      }
      if (sweptThisRound > 0 && activeSootCount() == 0) {
        celebrateClean(now);
      }
    }

    void celebrateClean(unsigned long now) {
      putBroomAway();
      PetTotoroState::adjustHappiness(PET_CLEAN_ALL_HAPPINESS);
      PetSave::save();
      mlLogCareState();

      // Sparkles where the soot was, the rest scattered along the ground.
      int fromSoot = sweptThisRound < PET_SPARKLE_COUNT ? sweptThisRound : PET_SPARKLE_COUNT;
      for (int i = 0; i < PET_SPARKLE_COUNT; i++) {
        if (i >= fromSoot) {
          sparkleX[i] = PET_WALK_MIN_X + random(0, PET_WALK_MAX_X - PET_WALK_MIN_X);
        }
        sparkleY[i] = PET_GROUND_Y - 10 - random(0, PET_SOOT_GROUND_JITTER + 6);
      }
      sparkling = true;
      sparkleSinceMs = now;
      sweptThisRound = 0;

      commandPose(now, TOTORO_POSE_DANCE, TOTORO_RGN_DANCE, PET_PETTED_HOLD_MS);
      addSound(NOTE_C5, noteDurationMs(16, 900));
      addSound(NOTE_E5, noteDurationMs(16, 900));
      addSound(NOTE_G5, noteDurationMs(16, 900));
      addSound(NOTE_C6, noteDurationMs(8, 900));
      showSpeech("Thank you for cleaning my room!");
    }

    // Each sparkle blinks small - big - small - big - gone, a beat after the last.
    void animateSparkles(unsigned long now) {
      if (!sparkling) {
        return;
      }
      bool any = false;
      for (int i = 0; i < PET_SPARKLE_COUNT; i++) {
        if (sparkles[i] == NULL) {
          continue;
        }
        long t = (long)(now - sparkleSinceMs) - (long)i * PET_SPARKLE_STAGGER_MS;
        int frame = -1;
        if (t >= 0 && t < PET_SPARKLE_LIFE_MS) {
          int step = (int)(t * 5 / PET_SPARKLE_LIFE_MS);  // 0..4
          frame = (step % 2 == 0) ? PET_BROOM_RGN_SPARKLE_SMALL : PET_BROOM_RGN_SPARKLE_BIG;
          if (step == 4) {
            frame = PET_BROOM_RGN_SPARKLE_SMALL;
          }
        }
        if (t < PET_SPARKLE_LIFE_MS) {
          any = true;
        }
        if (frame < 0) {
          if (sparkles[i]->y < SCREENHEIGHT) {
            sparkles[i]->setPos(-30, SCREENHEIGHT + 20);
            sparkles[i]->requestRedraw();
          }
          continue;
        }
        if (frame != sparkleFrame[i]) {
          SpriteSheet sheet(sprite_broom, sprite_broomMask, SPRITE_BROOM_WIDTH, SPRITE_BROOM_HEIGHT);
          sheet.applyRegion(sparkles[i], SpriteSheet::readRegion(sprite_broomRegions, frame));
          sparkleFrame[i] = frame;
        }
        sparkles[i]->setPos(sparkleX[i] - 6, sparkleY[i] - 6);
        sparkles[i]->requestRedraw();
      }
      if (!any) {
        sparkling = false;
      }
    }

    void triggerEscape() {
      if (roomState == PET_ROOM_ESCAPED) {
        return;
      }
      roomState = PET_ROOM_ESCAPED;
      PetTotoroState::setLife(PET_LIFE_ESCAPED);
      if (pets[0].avatar != NULL) {
        pets[0].avatar->setVelocity(0, 0);
      }
      addSound(NOTE_G3, noteDurationMs(8, 500));
      addSound(NOTE_E3, noteDurationMs(8, 500));
      addSound(NOTE_C3, noteDurationMs(8, 500));
      drawEscapedScreen();
      requestRender();
    }

    // ---- Picking Totoro up --------------------------------------------------

    // Where the current sprite's feet rest. Poses differ in height, so this is
    // read off the avatar rather than cached.
    float petGroundY(const Pet &p) const {
      return (float)PET_GROUND_Y - (float)p.avatar->height;
    }

    // Back to wandering (or to sitting, if the pet is too sick to).
    void restPose(Pet &p, unsigned long now) {
      if (PetTotoroState::isSick()) {
        p.pose = TOTORO_POSE_SIT;
        setMirrored(p, false);
        applyPoseFrame(p, TOTORO_RGN_SIT);
        return;
      }
      chooseNewPose(p, now);
    }

    void beginPress(uint16_t touchX, uint16_t touchY) {
      Avatar *a = pets[0].avatar;
      if (a == NULL) {
        return;
      }
      petPressed = true;
      dragging = false;
      dragReleaseTicks = 0;
      pressStartMs = millis();
#if defined(TINYML_GESTURE_INFERENCE)
      pressTravelPx = 0.0f;
      pressLastX = (int16_t)touchX;
      pressLastY = (int16_t)touchY;
#endif
      pressStartX = (int16_t)touchX;
      pressStartY = (int16_t)touchY;
      grabOffsetX = (int16_t)a->x - (int16_t)touchX;
      grabOffsetY = (int16_t)a->y - (int16_t)touchY;
    }

    void startDrag() {
      Pet &p = pets[0];
      dragging = true;
      dropping = false;
#if defined(TINYML_GESTURE_INFERENCE)
      // This contact belongs to the live tier now. Without this the classifier
      // would also get it once the finger lifted and fire a second behaviour on
      // top of the drag.
      TouchSampler::abortEpisode();
#endif
      hasWalkTarget = false;
      p.avatar->setVelocity(0, 0);
      // Held up with its arms out, and it keeps that pose until it is let go.
      p.pose = TOTORO_POSE_DANCE;
      setMirrored(p, false);
      applyPoseFrame(p, p.hasEyes ? TOTORO_RGN_DANCE : TOTORO_RGN_STAND);
      addSound(NOTE_G4, noteDurationMs(20, 800));
    }

    void updateDrag(uint16_t touchX, uint16_t touchY) {
      Avatar *a = pets[0].avatar;
      if (a == NULL) {
        return;
      }
      dragReleaseTicks = 0;
      if (!dragging) {
#if defined(TINYML_GESTURE_INFERENCE)
        // Travel alone must not start a drag here. Picking Totoro up the moment the
        // finger moved 6 px meant every stroke that began on the pet was claimed as a
        // drag before the classifier ever saw it - so a swipe *was* a drag, and a
        // long press only did what a short one already did. A hold is now the one way
        // to pick it up, which leaves a stroke across the pet free to be a swipe or a
        // brush.
        return;
#else
        int16_t dx = (int16_t)touchX - pressStartX;
        int16_t dy = (int16_t)touchY - pressStartY;
        if (abs(dx) < PET_DRAG_THRESHOLD && abs(dy) < PET_DRAG_THRESHOLD) {
          return;  // hasn't moved enough yet - could still be a tap
        }
        startDrag();
#endif
      }

      // The pet keeps the spot on its body that was grabbed under the finger.
      float nx = (float)((int16_t)touchX + grabOffsetX);
      float ny = (float)((int16_t)touchY + grabOffsetY);
      float maxX = (float)PET_WALK_MAX_X - a->width;
      if (nx < PET_WALK_MIN_X) nx = PET_WALK_MIN_X;
      if (nx > maxX) nx = maxX;
      float ground = petGroundY(pets[0]);
      if (ny < PET_DRAG_MIN_Y) ny = PET_DRAG_MIN_Y;
      if (ny > ground) ny = ground;
      a->setPos(nx, ny);
    }

    // Finger lifted. Returns true when the press never turned into a drag, so
    // the caller can treat it as a tap.
    bool releasePress(unsigned long now) {
      petPressed = false;
      dragReleaseTicks = 0;
      if (!dragging) {
        return true;
      }
      dragging = false;

      Pet &p = pets[0];
      if (p.avatar == NULL) {
        return false;
      }
      if (p.avatar->y < petGroundY(p)) {
        dropping = true;  // let go in mid-air: fall back to the floor
        p.avatar->setVelocity(0, PET_DROP_SPEED);
      } else {
        p.avatar->setVelocity(0, 0);
        restPose(p, now);
      }
      return false;
    }

    void settleDrop(Pet &p, unsigned long now) {
      float ground = petGroundY(p);
      if (p.avatar->y < ground) {
        return;
      }
      p.avatar->setPos(p.avatar->x, ground);
      p.avatar->setVelocity(0, 0);
      dropping = false;
      addSound(NOTE_C4, noteDurationMs(24, 700));  // a soft landing thud
      restPose(p, now);
    }

    // ---- Touch-driven behaviour ---------------------------------------------

    // Hold one pose for a while instead of the usual random cycling. Expressed as
    // a pose deadline rather than a separate "commanded" flag so that hunger and
    // sickness still take precedence, exactly as they do over an idle pose.
    void commandPose(unsigned long now, TotoroPose pose, int region,
                     unsigned long holdMs) {
      Pet &p = pets[0];
      if (p.avatar == NULL || PetTotoroState::isSick()) {
        // updatePose leaves a sick pet alone entirely, so a pose forced on it here
        // would be held for good rather than for holdMs.
        return;
      }
      hasWalkTarget = false;
      p.pose = pose;
      p.avatar->setVelocity(0, 0);
      p.poseFrameB = false;
      p.poseFrameMs = now;
      setMirrored(p, false);
      // The expressive regions only exist on all growth sheets.
      applyPoseFrame(p, p.hasEyes ? region : TOTORO_RGN_STAND);
      p.nextPoseMs = now + holdMs;
      p.avatar->requestRedraw();
    }

    // Poked: stop, stand up, look at whoever did it. Deliberately no stat change -
    // petting is the action that buys happiness, and a free tap that raised it
    // would make every other care action pointless.
    void petAttention(unsigned long now, int16_t towardX) {
      Pet &p = pets[0];
      if (p.avatar == NULL) {
        return;
      }
      commandPose(now, TOTORO_POSE_STAND, TOTORO_RGN_STAND, PET_ATTENTION_HOLD_MS);
      // The white sheet is drawn facing right, the others facing left.
      const bool right = towardX > (int16_t)(p.avatar->x + p.avatar->width / 2);
      setMirrored(p, white() ? !right : right);
      addSound(NOTE_E5, noteDurationMs(20, 900));
      addSound(NOTE_A5, noteDurationMs(20, 900));
    }

    // Held still on Totoro: a pat. Once the petting session is used up it turns
    // its back instead, so a refused pat never looks like a successful one.
    void patPet(unsigned long now) {
      endGather(now);
      if (petSession <= 0) {
        doPet();  // just the refusal blip
        commandPose(now, TOTORO_POSE_SIT,
                    white() ? TOTORO_RGN_SIT : TOTORO_RGN_SIT_SIDE, PET_ATTENTION_HOLD_MS);
        return;
      }
      doPet();
      commandPose(now, TOTORO_POSE_DANCE, TOTORO_RGN_DANCE, PET_PETTED_HOLD_MS);
      heartsSince = now;
      heartsShowing = true;
    }

    MeadowSprite hearts[2];
    unsigned long heartsSince = 0;
    bool heartsShowing = false;

    // Two hearts rise from Totoro's head, the second a beat behind the first.
    void animateHearts(unsigned long now) {
      if (!heartsShowing) return;
      const Pet &p = pets[0];
      unsigned long age = now - heartsSince;
      if (p.avatar == NULL || age >= PET_HEART_RISE_MS + 300) {
        for (auto &h : hearts) h.hide();
        heartsShowing = false;
        return;
      }
      for (int i = 0; i < 2; ++i) {
        long t = (long)age - i * 300;
        if (t < 0 || t >= PET_HEART_RISE_MS) {
          hearts[i].hide();
          continue;
        }
        int x = (int)p.avatar->x + p.frameW / 2 - 8 + (i ? 9 : -9) +
                lroundf(3 * sinf(t * 0.012f));
        int y = (int)p.avatar->y + 2 - (int)(t * 30 / PET_HEART_RISE_MS);
        hearts[i].show(Heart, x, y);
      }
    }

    // Walk to a spot and stop there.
    void walkTo(int16_t destX, unsigned long now, bool flee, bool idle = false) {
      Pet &p = pets[0];
      if (p.avatar == NULL || PetTotoroState::isSick()) {
        return;  // a sick pet stays where it is, as it does for every other pose
      }

      const float maxX = (float)PET_WALK_MAX_X - p.avatar->width;
      if (destX < PET_WALK_MIN_X) {
        destX = PET_WALK_MIN_X;
      }
      if ((float)destX > maxX) {
        destX = (int16_t)maxX;
      }

      wandering = idle;
      walkTargetX = destX;
      walkTargetFlee = flee;
      // Which way it ends up facing. For a flee that is the wall it is heading for,
      // not the direction it travels, so that being swiped toward the wall it is
      // already standing at still turns its back on you.
      walkTargetRight = flee ? (destX >= (int16_t)maxX) : ((float)destX > p.avatar->x);
      hasWalkTarget = true;

      if (fabs(p.avatar->x - (float)destX) <= PET_WALK_ARRIVE_PX) {
        arriveAtTarget(p, now);  // poked where it already stands
        return;
      }

      p.pose = TOTORO_POSE_WALK;
      const float speed = idle ? (white()?2.0f:PET_WALK_SPEED) : (flee ? PET_FLEE_SPEED : PET_WALK_TO_SPEED);
      p.avatar->setVelocity(walkTargetRight ? speed : -speed, 0);
      setMirrored(p, white() ? !walkTargetRight : walkTargetRight);
      p.poseFrameB = false;
      p.poseFrameMs = now;
      applyPoseFrame(p, TOTORO_RGN_WALK_A);
      // Far enough out that the idle timer cannot interrupt the walk; arriving
      // sets its own, shorter deadline.
      p.nextPoseMs = now + 12000;
    }

    void updateWalkTarget(Pet &p, unsigned long now) {
      if (!hasWalkTarget || p.avatar == NULL) {
        return;
      }
      // Hunger, sickness or a newer command took the pose over: the errand is off.
      if (p.pose != TOTORO_POSE_WALK) {
        hasWalkTarget = false;
        return;
      }

      const float remaining = (float)walkTargetX - p.avatar->x;
      const bool overshot = walkTargetRight ? (remaining <= 0.0f) : (remaining >= 0.0f);
      if (fabs(remaining) > PET_WALK_ARRIVE_PX && !overshot) {
        return;
      }
      arriveAtTarget(p, now);
    }

    void arriveAtTarget(Pet &p, unsigned long now) {
      hasWalkTarget = false;
      p.avatar->setPos((float)walkTargetX, p.avatar->y);
      p.avatar->setVelocity(0, 0);

      if (walkTargetFlee) {
        // Sulking in the corner with its back to the room. SIT_SIDE faces left
        // unmirrored, so facing away means mirroring only at the right-hand wall.
        p.pose = TOTORO_POSE_SIT;
        setMirrored(p, walkTargetRight);
        applyPoseFrame(p, p.hasEyes ? TOTORO_RGN_SIT_SIDE : TOTORO_RGN_SIT);
        p.nextPoseMs = now + PET_SULK_HOLD_MS;
        addSound(NOTE_A3, noteDurationMs(24, 600));
      } else {
        p.pose = TOTORO_POSE_STAND;
        setMirrored(p, false);
        applyPoseFrame(p, TOTORO_RGN_STAND);
        p.nextPoseMs = now + (wandering ? random(2500, 6000) : PET_ATTENTION_HOLD_MS);
      }
      p.avatar->requestRedraw();
    }

#if defined(TINYML_GESTURE_INFERENCE)
    // Swiped off: trots to the far wall and sulks there. No happiness penalty -
    // the gesture says "go away", and stats already fall on their own when the pet
    // is left alone, so charging for it would punish the player twice.
    void sendAway(bool right, unsigned long now) {
      Pet &p = pets[0];
      if (p.avatar == NULL) {
        return;
      }
      const int16_t dest =
          right ? (int16_t)((float)PET_WALK_MAX_X - p.avatar->width) : (int16_t)PET_WALK_MIN_X;
      walkTo(dest, now, true);
      addSound(NOTE_D4, noteDurationMs(24, 700));
    }

    void commandDance(unsigned long now) {
      commandPose(now, TOTORO_POSE_DANCE, TOTORO_RGN_DANCE, PET_DANCE_HOLD_MS);
      addSound(NOTE_C5, noteDurationMs(24, 900));
      addSound(NOTE_E5, noteDurationMs(24, 900));
      addSound(NOTE_G5, noteDurationMs(24, 900));
    }

    // True when the gesture was aimed at Totoro. Both the centroid and the first
    // point count, because a brush wanders off the body and a swipe deliberately
    // ends far from where it started.
    bool gestureHitPet(const GestureEpisode &ep, int16_t centroidX, int16_t centroidY) {
      if (tapOnPet((uint16_t)centroidX, (uint16_t)centroidY)) {
        return true;
      }
      if (ep.sampleCount == 0) {
        return false;
      }
      return tapOnPet((uint16_t)ep.samples[0].x, (uint16_t)ep.samples[0].y);
    }

    // Every gesture here is something Totoro does in the room. None of them opens a
    // modal overlay, deliberately: the menu is on a hold, handled live, so that the
    // one interaction the player cannot work around does not depend on the model
    // reading a gesture correctly.
    void handleGesture(const GestureEpisode &ep, unsigned long now) {
      GesturePrediction gesture = GesturePredictor::classify(ep);
      if (!gesture.recognised) {
        return;  // unknown, or not confident enough to be worth acting on
      }

      int16_t gx = 0;
      int16_t gy = 0;
      gestureEpisodeCentroid(ep, &gx, &gy);
      const bool onPet = gestureHitPet(ep, gx, gy);

      finishChase(now);
      endGather(now);
      switch (gesture.label) {
        case GESTURE_DOUBLE_POKE:
          if (onPet) {
            // The first tap already got its own reaction, so Totoro is looking at
            // you by now and the greeting lands on top of that.
            showGreeting(now);
          }
          break;

        case GESTURE_POKE:
          if (onPet) {
            petAttention(now, gx);
          } else if (pets[0].avatar != NULL) {
            // Aim to stand on the spot that was poked, not to put its left edge
            // there.
            walkTo((int16_t)(gx - (int16_t)(pets[0].avatar->width / 2)), now, false);
          }
          break;

        case GESTURE_BRUSH:
          if (onPet) {
            doPet();  // silently a no-op once the petting session is used up
            // Wiggle first, speech bubble second: the bubble is drawn immediately
            // and sits just above the pet, so it wants to be the last thing down.
            commandPose(now, TOTORO_POSE_DANCE, TOTORO_RGN_DANCE, PET_PETTED_HOLD_MS);
            showLoveMessage();
          }
          break;

        case GESTURE_SWIPE:
          if (onPet) {
            sendAway(gestureEpisodeNetDx(ep) >= 0, now);
          }
          break;

        case GESTURE_CIRCLE:
        case GESTURE_ZIGZAG:
          commandDance(now);
          break;

        case GESTURE_LONG_PRESS:
          // Never arrives: a hold on Totoro is claimed by the live tier, which
          // aborts the episode. A hold on empty floor means nothing.
          break;

        default:
          break;
      }

      requestRender();
    }
#endif  // TINYML_GESTURE_INFERENCE

    // Put the pet back down wherever it is: used when an overlay takes over
    // mid-drag, so it never stays frozen in the air.
    void cancelDrag() {
      petPressed = false;
      dragging = false;
      dropping = false;
      dragReleaseTicks = 0;
      hasWalkTarget = false;
      Pet &p = pets[0];
      if (p.avatar != NULL) {
        p.avatar->setVelocity(0, 0);
        p.avatar->setPos(p.avatar->x, petGroundY(p));
        if (white() && (p.pose==TOTORO_POSE_WALK || p.pose==TOTORO_POSE_JUMP)) wakePet(p,millis());
      }
    }

    // ---- Carousel action menu -------------------------------------------------

    bool tapOnPet(uint16_t x, uint16_t y) {
      Avatar *a = pets[0].avatar;
      if (a == NULL) {
        return false;
      }
      return (x >= a->x - PET_TAP_PADDING && x <= a->x + a->width + PET_TAP_PADDING &&
              y >= a->y - PET_TAP_PADDING && y <= a->y + a->height + PET_TAP_PADDING);
    }

    void refillPetSession(unsigned long now) {
      if (petSession == 0 && now >= petCooldownUntilMs) {
        petSession = PET_PET_MAX_SESSION;
      }
    }

    // Which ring icon a care action points at. Info and Settings are not care
    // actions, so they are never suggested.
    static int menuItemForCareAction(CareAction action) {
      switch (action) {
        case CARE_ACTION_EAT: return PET_MENU_EAT;
        case CARE_ACTION_PLAY: return PET_MENU_PLAY;
        case CARE_ACTION_PET: return PET_MENU_PET;
        case CARE_ACTION_BATH: return PET_MENU_BATHE;
        default: return -1;
      }
    }

    // Ask on every open rather than caching: stats drift while the menu is shut.
    void refreshCareHint() {
      careHint = CareActionPredictor::predict(MLDataLogger::buildHubSample());
      hintedMenuItem = menuItemForCareAction(careHint.action);
    }

    int menuIndex = 0, menuSteps = 0, menuPhase = 0;
    bool menuContact = false;
    int pressX = 0, pressY = 0, lastX = 0, lastY = 0;

    // A five-position window onto a cyclic action list. Composite one row
    // at a time so slides need neither a framebuffer nor a full-room redraw.
    void drawMenu() {
      struct Item { int x, y, size, id; } visible[5];
      for (int i = -2; i <= 2; ++i) {
        int q = 4*i - menuPhase;
        int size = 70 - min(abs(q),4)*3 - max(0,abs(q)-4)*2;
        visible[i+2] = {120 + q*58/4 - size/2, 50 + 9*q*q/16 - size/2,
                        size, (menuIndex+i+PET_MENU_ITEMS)%PET_MENU_ITEMS};
      }
      _tft->startWrite();
      _tft->setAddrWindow(0,0,240,136);
      uint16_t *line = renderbuf[0];
      for (int y=0;y<136;++y) {
        drawBg2Buffer(0,y,240,line);
        for (const Item &it : visible) {
          if (y<it.y || y>=it.y+it.size) continue;
          int sy=(y-it.y)*70/it.size;
          for (int x=max(0,it.x);x<min(240,it.x+it.size);++x) {
            int sx=it.id*70+(x-it.x)*70/it.size;
            if (spriteAssetMaskBit(&home_menu,sx,sy)) {
              uint16_t color=spriteAssetPixelRgb565(&home_menu,sx,sy);
              if (it.id==hintedMenuItem && sy<14 && abs(sx%70-35)<4)
                color=TFT_GREEN;
              line[x]=color;
            }
          }
        }
        if (y>=10 && y<=17)
          for (int x=120-(17-y);x<=120+(17-y);++x) line[x]=TFT_YELLOW;
        if (y>=87 && y<119) {
          int sy=70+32*(menuIndex/3)+y-87;
          for (int x=0;x<114;++x) {
            int sx=114*(menuIndex%3)+x;
            if (spriteAssetMaskBit(&home_menu,sx,sy))
              line[63+x]=spriteAssetPixelRgb565(&home_menu,sx,sy);
          }
        }
        _tft->pushPixels(line,240);
      }
      _tft->endWrite();
    }

    void updateCarousel(bool down, const GameInput &input, boolean *change, int *scene) {
      if (input.leftPressed) --menuSteps;
      if (input.rightPressed) ++menuSteps;
      bool select=input.homePressed;
      if (down) {
#if defined(TINYML_GESTURE_INFERENCE)
        TouchSampler::abortEpisode();
#endif
        uint16_t x,y;
        if (getTouchPoint(_tft,&x,&y)) {
          if (!menuContact && !wasTouching) {
            pressX=x; pressY=y; menuContact=true;
          }
          lastX=x; lastY=y;
        }
      } else if (menuContact) {
        menuContact=false;
        int dx=lastX-pressX;
        if (abs(dx)>=18 && abs(dx)>abs(lastY-pressY)) menuSteps+=dx<0?1:-1;
        else if (pressY>=120 || lastY>=120) { closeOverlays(); return; }
        else if (pressX<91) menuSteps-=pressX<32?2:1;
        else if (pressX>149) menuSteps+=pressX>208?2:1;
        else select=true;
      }
      if (menuSteps || menuPhase) {
        // Finish the current step even if another input reverses direction.
        int dir=menuPhase ? (menuPhase>0?1:-1) : (menuSteps>0?1:-1);
        menuPhase+=dir;
        if (abs(menuPhase)==4) {
          menuIndex=(menuIndex+dir+PET_MENU_ITEMS)%PET_MENU_ITEMS;
          menuPhase=0;
          menuSteps-=dir;
        }
        drawMenu();
      } else if (select) activateMenuItem(menuIndex,change,scene);
    }

    // Full repaint of the room beneath any overlay (background + pet).
    void repaintRoom() {
      renderFullScreen();
      if (PetTotoroState::isSick()) {
        drawSickBanner();
      }
      drawClock(true);
    }

    void openMenu() {
      finishChase(millis());
      endGather(millis());
      menuSteps=menuPhase=0;
      menuContact=false;
      menuOpen = true;
      SoundPlayer::setGameMusic(0);
      playOpen = false;
      refreshCareHint();
      cancelDrag();  // the menu is modal, so never leave the pet hanging mid-air
      repaintRoom();
      drawMenu();
      SoundPlayer::play(Buzzer::Select);
    }

    void openPlayMenu() {
      playOpen = true;
      menuOpen = false;
      playPicker.open(millis());
      SoundPlayer::setGameMusic(playPicker.scene(), true);
      drawPlayMenu();
      SoundPlayer::play(Buzzer::Select);
    }

    void closeOverlays() {
      menuOpen = false;
      SoundPlayer::setGameMusic(0);
      playOpen = false;
      repaintRoom();
    }

    void activateMenuItem(int i, boolean *needChangeScene, int *nextSceneIndex) {
      (void)needChangeScene;
      (void)nextSceneIndex;
      switch (i) {
        case PET_MENU_PLAY:
          openPlayMenu();
          break;
        case PET_MENU_SETTINGS:
          addSound(NOTE_G5, noteDurationMs(8, 800));
          *needChangeScene = true;
          *nextSceneIndex = SCENE_SETTINGS;
          break;
        case PET_MENU_STATUS:
          addSound(NOTE_G5, noteDurationMs(8, 800));
          *needChangeScene = true;
          *nextSceneIndex = SCENE_STATUS;
          break;
        case PET_MENU_PET:
          doPet();
          closeOverlays();
          showLoveMessage();
          break;
        case PET_MENU_BATHE:
          doBathe();
          if (white()) {
            menuOpen=false;
            bathFrame=0;
            bathSince=millis();
            updateBath(bathSince);
          } else closeOverlays();
          break;
        case PET_MENU_CLEAN:
          closeOverlays();
          takeBroom(millis());
          break;
        case PET_MENU_EAT:
          addSound(NOTE_G5, noteDurationMs(8, 800));
          *needChangeScene = true;
          *nextSceneIndex = SCENE_GROCERY;
          break;
        default:
          // Unknown item: a soft blip acknowledges the tap and keeps the menu open.
          addSound(NOTE_A3, noteDurationMs(24, 600));
          break;
      }
    }

    // ---- Play sub-menu (game picker) ---------------------------------------

    PlayCarousel playPicker;
    int launchedGame=-1;

    void drawPlayMenu(bool full = true, bool selected = false) {
      int y0 = full ? 0 : PlayCarousel::top;
      int y1 = full ? 320 : PlayCarousel::top + PlayArt::height;
      if (selected) y1 = 240; // include the selection dots
      bool wide = full || selected;
      int width = wide ? 240 : PlayArt::width;
      _tft->startWrite();
      _tft->setAddrWindow(wide ? 0 : PlayCarousel::left, y0, width, y1-y0);
      for (int y=y0; y<y1; ++y) {
        playPicker.row(y, renderbuf[0], wide);
        _tft->pushPixels(renderbuf[0], width);
      }
      _tft->endWrite();
    }

    void updatePlayMenu(bool down, const GameInput &input, uint32_t now,
                        boolean *change, int *scene) {
#if defined(TINYML_GESTURE_INFERENCE)
      if (down) TouchSampler::abortEpisode();
#endif
      uint16_t x=0, y=0;
      bool valid = down && getTouchPoint(_tft, &x, &y);
      auto action = playPicker.contact(down, wasTouching, valid, x, y);
      if (action==PlayCarousel::Back) {
        openMenu();
        return;
      }
      if (input.leftPressed || action==PlayCarousel::Previous) playPicker.step(-1);
      if (input.rightPressed || action==PlayCarousel::Next) playPicker.step(1);
      auto refresh = playPicker.tick(now);
      if (playPicker.shouldStart(input.homePressed, action)) {
        SoundPlayer::play(Buzzer::Select);
        *change = true;
        *scene = playPicker.scene();
        launchedGame = *scene;
        return;
      }
      if (playPicker.turning()) SoundPlayer::setGameMusic(0);
      else if (refresh == PlayCarousel::Selected) {
        SoundPlayer::play(Buzzer::Select);
        SoundPlayer::setGameMusic(playPicker.scene(), true);
      }
      if (refresh!=PlayCarousel::Idle)
        drawPlayMenu(false, refresh==PlayCarousel::Selected);
    }

    // Pick a random sweet nothing and pop it in a speech bubble above Totoro.
#if defined(TINYML_GESTURE_INFERENCE)
    // Double-poked: Totoro says hello. Shares the one speech bubble with the love
    // note, so the two can never overlap on screen.
    void showGreeting(unsigned long now) {
      static const char *const kGreetings[] = {
        "Hi there, how are you",
        "How are you doing",
        "Totoro loves you",
        "Hello, hello!",
        "Nice to see you",
        "I missed you today",
        "Hope your day is good",
        "Totoro is happy now",
      };
      const int count = sizeof(kGreetings) / sizeof(kGreetings[0]);
      // Stand up and look pleased first: the bubble sits just above the pet, so it
      // wants to be the last thing drawn.
      commandPose(now, TOTORO_POSE_STAND, TOTORO_RGN_STAND, PET_ATTENTION_HOLD_MS);
      addSound(NOTE_G5, noteDurationMs(16, 900));
      addSound(NOTE_E5, noteDurationMs(16, 900));
      addSound(NOTE_G5, noteDurationMs(16, 900));
      showSpeech(kGreetings[random(0, count)]);
    }
#endif

    // Puts a line in the bubble and draws it. Callers pick their own sounds so a
    // greeting and a love note still sound different.
    void showSpeech(const char *msg) {
      if (speechSprite != NULL) {
        int16_t oldX = speechX, oldY = speechY;
        int16_t oldW = speechSprite->width(), oldH = speechSprite->height();
        freeSpeechBubble();
        renderRegion(oldX, oldY, oldW, oldH);
      }
      strncpy(speechText, msg, sizeof(speechText) - 1);
      speechText[sizeof(speechText) - 1] = '\0';
      speechUntilMs = millis() + PET_SPEECH_HOLD_MS;
      buildSpeechBubble();
      if (speechSprite != NULL) {
        renderRegion(speechX, speechY, speechSprite->width(), speechSprite->height());
      }
    }

    void freeSpeechBubble() {
      if (speechSprite != NULL) {
        speechSprite->deleteSprite();
        delete speechSprite;
        speechSprite = NULL;
      }
    }

    void showLoveMessage() {
      static const char *const kLoveLines[] = {
        "I love you",
        "Happy Anniversary",
        "You're my forever",
        "Forever & always",
        "My heart is yours",
        "You complete me",
        "My favorite person",
        "You're my sunshine",
        "Always choose you",
        "Cutest wife ever",
        "My best friend",
        "Love you more",
      };
      const int count = sizeof(kLoveLines) / sizeof(kLoveLines[0]);
      addSound(NOTE_E5, noteDurationMs(16, 900));
      addSound(NOTE_G5, noteDurationMs(16, 900));
      addSound(NOTE_C6, noteDurationMs(16, 900));
      showSpeech(kLoveLines[random(0, count)]);
    }

    // A rounded speech bubble with a little downward tail, floated above the pet.
    // Wraps onto a second line when one line would be wider than the screen, which
    // is what lets a greeting be a whole sentence instead of two words.
    void buildSpeechBubble() {
      freeSpeechBubble();
      if (speechText[0] == '\0') {
        return;
      }
      enum { CLEAR = SPEECH_CLEAR, PAPER = 1, BORDER = 2, INK = 3 };
      speechPalette[PAPER] = rgb565(255, 255, 255);
      speechPalette[BORDER] = rgb565(70, 74, 70);
      speechPalette[INK] = rgb565(210, 60, 110);

      const int16_t maxBw = SCREENWIDTH - 16;
      char line1[sizeof(speechText)];
      char line2[sizeof(speechText)];
      splitSpeechLines(line1, line2, sizeof(line1), maxBw - 26);

      int16_t textW = _tft->textWidth(line1, 2);
      if (line2[0] != '\0') {
        const int16_t w2 = _tft->textWidth(line2, 2);
        if (w2 > textW) textW = w2;
      }
      int16_t bw = textW + 26;
      if (bw > maxBw) bw = maxBw;
      if (bw < 90) bw = 90;
      const int16_t lineH = 18;
      int16_t bh = (line2[0] != '\0') ? (34 + lineH) : 34;
      speechX = (SCREENWIDTH - bw) / 2;
      // Grow upward, so the tail stays pinned just above Totoro's head.
      speechY = 184 - bh;

      speechSprite = new TFT_eSprite(_tft);
      speechSprite->setColorDepth(4);
      if (speechSprite->createSprite(bw, bh + 12) == NULL) {
        delete speechSprite;
        speechSprite = NULL;
        return;
      }
      TFT_eSprite &b = *speechSprite;
      b.fillSprite(CLEAR);
      b.fillRoundRect(0, 0, bw, bh, 8, PAPER);
      b.drawRoundRect(0, 0, bw, bh, 8, BORDER);
      // Tail pointing down toward Totoro.
      int16_t tailCx = SCREENWIDTH / 2 - speechX;
      b.fillTriangle(tailCx - 7, bh - 1, tailCx + 7, bh - 1, tailCx, bh + 11, PAPER);
      b.drawLine(tailCx - 7, bh - 1, tailCx, bh + 11, BORDER);
      b.drawLine(tailCx + 7, bh - 1, tailCx, bh + 11, BORDER);

      b.setTextDatum(MC_DATUM);
      b.setTextColor(INK, PAPER);
      if (line2[0] == '\0') {
        b.drawString(line1, tailCx, bh / 2, 2);
      } else {
        b.drawString(line1, tailCx, bh / 2 - lineH / 2, 2);
        b.drawString(line2, tailCx, bh / 2 + lineH / 2, 2);
      }
    }

    // Breaks speechText at the word boundary that leaves the two halves most even,
    // among those that let the first half fit. Leaves line2 empty when the whole
    // string already fits, so short notes keep their single-line bubble.
    void splitSpeechLines(char *line1, char *line2, size_t cap, int16_t maxTextW) {
      line1[0] = '\0';
      line2[0] = '\0';
      strncpy(line1, speechText, cap - 1);
      line1[cap - 1] = '\0';
      if (_tft->textWidth(line1, 2) <= maxTextW) {
        return;
      }

      const int len = (int)strlen(speechText);
      int best = -1;
      int bestImbalance = 0;
      for (int i = 0; i < len; i++) {
        if (speechText[i] != ' ') {
          continue;
        }
        char head[sizeof(speechText)];
        memcpy(head, speechText, i);
        head[i] = '\0';
        if (_tft->textWidth(head, 2) > maxTextW) {
          break;  // every later break point is wider still
        }
        const int imbalance = abs((len - i - 1) - i);
        if (best < 0 || imbalance < bestImbalance) {
          best = i;
          bestImbalance = imbalance;
        }
      }
      if (best < 0) {
        return;  // one long word: let it be clipped rather than broken mid-word
      }

      memcpy(line1, speechText, best);
      line1[best] = '\0';
      strncpy(line2, speechText + best + 1, cap - 1);
      line2[cap - 1] = '\0';
    }

    void doPet() {
      if (petSession <= 0) {
        addSound(NOTE_A3, noteDurationMs(24, 600));  // Totoro has had enough pets for now
        return;
      }
      PetTotoroState::adjustHappiness(PET_PET_HAPPINESS);
      PetTotoroState::recordPetting();
      PetTotoroState::addCareXP(PET_CARE_XP_PET);
      petSession--;
      if (petSession == 0) {
        petCooldownUntilMs = millis() + PET_PET_COOLDOWN_MS;
      }
      mlLogCareState();
      addSound(NOTE_E5, noteDurationMs(16, 900));
      addSound(NOTE_G5, noteDurationMs(16, 900));
    }

    void doBathe() {
      PetTotoroState::setCleanness(PET_STAT_MAX);
      for (int i = 0; i < MAX_SOOT; i++) {
        if (sootSlots[i].active) {
          sootSlots[i].active = false;
          if (sootSlots[i].avatar != NULL) {
            sootSlots[i].avatar->setPos(-40, SCREENHEIGHT + 20);
          }
        }
      }
      PetTotoroState::addCareXP(PET_CARE_XP_BATHE);
      mlLogCareState();
      addSound(NOTE_C5, noteDurationMs(16, 900));
      addSound(NOTE_E5, noteDurationMs(16, 900));
      addSound(NOTE_G5, noteDurationMs(16, 900));
    }

    // Consume a pending mini-game result: grant happiness and care-XP (a win
    // pays more; a loss still gives a small consolation) and queue a brief
    // toast. Safe to call every entry; it no-ops without a pending result.
    //
    // Coins are normally already banked and announced by the coin reward screen,
    // so takeCoins() usually returns 0 here and the toast is just the verdict.
    // It still pays out if a game ever hands back without that screen.
    void applyGameReward() {
      if (!GameResult::pending()) {
        return;
      }
      GameOutcome outcome = GameResult::outcome();
      int reportedHappiness = GameResult::happiness();
      int coins = GameResult::takeCoins();
      int happiness;
      const char *label;
      if (outcome == GAME_RESULT_WIN) {
        happiness = (reportedHappiness >= 0) ? reportedHappiness : GAME_WIN_HAPPINESS;
        PetTotoroState::addCareXP(GAME_WIN_CARE_XP);
        PetTotoroState::adjustExcitement(PET_GAME_WIN_EXCITEMENT);
        label = "Win!";
        addSound(NOTE_E5, noteDurationMs(10, 900));
        addSound(NOTE_G5, noteDurationMs(10, 900));
        addSound(NOTE_C6, noteDurationMs(10, 900));
      } else if (outcome == GAME_RESULT_NEUTRAL) {
        happiness = GAME_LOSS_HAPPINESS;
        PetTotoroState::addCareXP(GAME_LOSS_CARE_XP);
        PetTotoroState::adjustExcitement(PET_GAME_CASUAL_EXCITEMENT);
        label = "Good game!";
        addSound(NOTE_C5, noteDurationMs(12, 700));
        addSound(NOTE_E5, noteDurationMs(12, 700));
      } else {
        happiness = (reportedHappiness >= 0) ? reportedHappiness : GAME_LOSS_HAPPINESS;
        PetTotoroState::addCareXP(GAME_LOSS_CARE_XP);
        PetTotoroState::adjustExcitement(-PET_GAME_LOSE_EXCITEMENT);
        label = "Nice try!";
        addSound(NOTE_C5, noteDurationMs(12, 700));
        addSound(NOTE_E5, noteDurationMs(12, 700));
      }
      PetTotoroState::adjustHappiness(happiness);
      PetTotoroState::adjustHunger(-PET_GAME_PLAY_HUNGER_COST);
      PetTotoroState::adjustCleanness(-PET_GAME_PLAY_CLEAN_COST);
      if (coins > 0) {
        GameProgress::addCoins(coins);
        snprintf(rewardToast, sizeof(rewardToast), "%s +%d coins", label, coins);
      } else {
        snprintf(rewardToast, sizeof(rewardToast), "%s", label);
      }
      rewardToastUntilMs = millis() + PET_REWARD_TOAST_MS;
      GameResult::clear();
    }

    void drawRewardToast() {
      int16_t y = PET_BANNER_Y;
      uint16_t bg = rgb565(40, 95, 55);
      _tft->fillRect(0, y, SCREENWIDTH, 22, bg);
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(TFT_WHITE, bg);
      _tft->drawString(rewardToast, SCREENWIDTH / 2, y + 11, 2);
      _tft->setTextDatum(TL_DATUM);
    }

    void drawSickBanner() {
      int16_t y = PET_BANNER_Y;
      _tft->fillRect(0, y, SCREENWIDTH, 20, rgb565(150, 40, 40));
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(TFT_WHITE, rgb565(150, 40, 40));
      _tft->drawString("Totoro is unhappy - care for it!", SCREENWIDTH / 2, y + 10, 2);
      _tft->setTextDatum(TL_DATUM);
    }

    int clockShownMinute = -1;
    ForestSkyMix skyMix = {0, 0};
    unsigned long skyCheckedMs = 0;

    ForestSkyMix currentSkyMix() {
      if (!PetClock::isSet()) {
        return {0, 0};
      }
      CivilTime t = PetClock::now();
      return ForestSky::mixAt(t.hour * 60 + t.minute);
    }

    // Steps the forest's colours along as evening and night fall (a few
    // minutes per step during a transition), repainting the room each step.
    void updateSkyPeriod() {
      unsigned long now = millis();
      if (now - skyCheckedMs < 1000) {
        return;
      }
      skyCheckedMs = now;
      ForestSkyMix mix = currentSkyMix();
      if (mix == skyMix) {
        return;
      }
      bool wasBedtime = bedtime();
      skyMix = mix;
      if (bedtime() && !wasBedtime) {
        deferNap(now);  // get sleepy now rather than after a daytime stretch
      }
      setBackgroundAsset(ForestSky::apply(skyMix));
      invalidateBackgroundCache();
      repaintRoom();
    }

    // Repaints only when the minute changes, unless forced after something has
    // painted over it.
    void drawClock(bool force) {
      if (!PetClock::isSet()) {
        return;
      }
      CivilTime t = PetClock::now();
      int minuteOfDay = t.hour * 60 + t.minute;
      if (!force && minuteOfDay == clockShownMinute) {
        return;
      }
      clockShownMinute = minuteOfDay;

      char timeText[6];
      char dateText[18];
#if PET_CLOCK_24H
      snprintf(timeText, sizeof(timeText), "%02u:%02u", t.hour, t.minute);
#else
      snprintf(timeText, sizeof(timeText), "%u:%02u", t.hour % 12 == 0 ? 12 : t.hour % 12,
               t.minute);
#endif
      snprintf(dateText, sizeof(dateText), "%s %s %u",
               civilWeekdayShort(civilWeekday(PetClock::nowEpoch())), civilMonthShort(t.month),
               t.day);

#if !PET_CLOCK_24H
      // AM/PM rides on the date line so the digits can use the full width.
      size_t len = strlen(dateText);
      snprintf(dateText + len, sizeof(dateText) - len, "  %s", t.hour < 12 ? "AM" : "PM");
#endif

      uint8_t (*cover)[SCREENWIDTH] = clockCover();
      memset(cover, 0, PET_CLOCK_BAND_H * SCREENWIDTH);
      stampClockText(cover, clockDateFont, dateText, PET_CLOCK_DATE_TOP);
      stampClockText(cover, clockTimeFont, timeText, PET_CLOCK_TIME_TOP);
      renderRegion(0, 0, SCREENWIDTH, PET_CLOCK_BAND_H);
    }

    // Per pixel: outline coverage in the high nibble, fill in the low one.
    static uint8_t (*clockCover())[SCREENWIDTH] {
      static uint8_t cover[PET_CLOCK_BAND_H][SCREENWIDTH];
      return cover;
    }

    // Fill, outline, and a soft drop shadow, like the toy's screen digits.
    void blendClockRow(uint16_t x, uint16_t y, uint16_t width, uint16_t *dest) {
      const uint16_t outlineColor = rgb565(112, 88, 184);
      const uint16_t fillColor = rgb565(250, 248, 255);
      const uint16_t shadowColor = rgb565(58, 70, 60);
      uint8_t (*cover)[SCREENWIDTH] = clockCover();
      for (uint16_t i = 0; i < width; ++i) {
        uint16_t px = x + i;
        uint8_t here = cover[y][px];
        uint8_t shadow = y >= PET_CLOCK_SHADOW_DY ? cover[y - PET_CLOCK_SHADOW_DY][px] >> 4 : 0;
        if (!here && !shadow) {
          continue;
        }
        uint16_t c = dest[i];
        if (shadow) c = _tft->alphaBlend(shadow * 17, shadowColor, c);
        if (here >> 4) c = _tft->alphaBlend((here >> 4) * 17, outlineColor, c);
        if (here & 15) c = _tft->alphaBlend((here & 15) * 17, fillColor, c);
        dest[i] = c;
      }
    }

    // Lays text out centred on the screen with its digit tops on row `top`,
    // merging each glyph's coverage into `cover` (neighbouring outlines overlap).
    void stampClockText(uint8_t (*cover)[SCREENWIDTH], const ClockFont &font, const char *text,
                        int16_t top) {
      int16_t width = 0;
      for (const char *p = text; *p; ++p) {
        const char *slot = strchr(font.chars, *p);
        if (slot) width += pgm_read_byte(&font.glyphs[slot - font.chars].advance);
      }
      int16_t penX = (SCREENWIDTH - width) / 2;
      for (const char *p = text; *p; ++p) {
        const char *slot = strchr(font.chars, *p);
        if (!slot) continue;
        ClockGlyph g;
        memcpy_P(&g, &font.glyphs[slot - font.chars], sizeof(g));
        const uint8_t *bits = font.bits + g.offset;
        for (int16_t gy = 0; gy < g.h; ++gy) {
          int16_t y = top + g.y + gy;
          if (y < 0 || y >= PET_CLOCK_BAND_H) continue;
          for (int16_t gx = 0; gx < g.w; ++gx) {
            int16_t x = penX + g.x + gx;
            if (x < 0 || x >= SCREENWIDTH) continue;
            uint8_t v = pgm_read_byte(bits + gy * g.w + gx);
            uint8_t cur = cover[y][x];
            uint8_t o = max(v >> 4, cur >> 4);
            uint8_t f = max(v & 15, cur & 15);
            cover[y][x] = (o << 4) | f;
          }
        }
        penX += g.advance;
      }
    }

    void drawEscapedScreen() {
      uint16_t bg = rgb565(24, 28, 24);
      _tft->fillScreen(bg);

      int16_t cardX = 24;
      int16_t cardY = 74;
      int16_t cardW = SCREENWIDTH - 48;
      int16_t cardH = 150;
      uint16_t paper = rgb565(240, 232, 205);
      _tft->fillRoundRect(cardX, cardY, cardW, cardH, 10, paper);
      _tft->drawRoundRect(cardX, cardY, cardW, cardH, 10, rgb565(120, 110, 80));

      int16_t cx = SCREENWIDTH / 2;
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(rgb565(70, 58, 44), paper);
      _tft->drawString("Totoro ran away", cx, cardY + 26, 2);
      _tft->drawString("\"Please take better", cx, cardY + 62, 2);
      _tft->drawString("care of me...\"", cx, cardY + 84, 2);
      _tft->drawString("- Totoro", cx, cardY + 120, 2);

      _tft->setTextColor(rgb565(235, 175, 175), bg);
      _tft->drawString("Factory Reset in Settings", cx, cardY + cardH + 24, 2);
      _tft->drawString("to raise a new Totoro", cx, cardY + cardH + 44, 2);
      _tft->setTextColor(rgb565(170, 185, 205), bg);
      _tft->drawString("HOME -> Settings", cx, cardY + cardH + 72, 2);
      _tft->setTextDatum(TL_DATUM);
    }
};

#endif
