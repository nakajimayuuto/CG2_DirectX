#pragma once
#include <list>
#include "IScene.h"
#include "Satlib.h"
#include "Skydome.h"
#include "Ground.h"
#include "Player.h"
#include "GameCamera.h"
#include "Fade.h"
#include "PauseMenu.h"
#include "MapChipManager.h"
#include "EnemyManager.h"
#include "ControlGuide.h"
#include "CountdownBanner.h"

class GameScene : public IScene {
public:
	~GameScene();
	void Initialize() override;

	void Update() override;

	void Draw() override;
private:
	void CheckAllCollisions();

	void AnimSkipUpdate();
	void AnimSkipFadeUpdate();

	// プレイヤーの移動できる範囲を求める(カメラに映る範囲の2倍).
	void CalculateFieldRange();
	// プレイヤーを移動できる範囲の中に収める.
	void ClampPlayerInField();
	// 移動できる範囲をデバッグ用の線で描画する.
	void DrawFieldRangeDebug();

	// 暗転を始めて、暗転しきったらボスを出して登場カットシーンを始める.
	void StartBossBattle(BossType type);
	// ボス登場演出中(暗転〜カットシーン終了)の更新. ボスとカメラ以外は止める.
	void BossIntroUpdate();
	// 暗転しきった時にボスを出してカットシーンを準備する.
	void SpawnBossAndSetupCutscene();
	// カットシーンのカメラを実際のカメラに反映する(登場 / 撃破のどちらか再生中の方).
	void ApplyCutsceneCamera();

	// 登場演出が終わって戦闘を始める時に呼ぶ(黒帯を画面外へ送り、ボスのUIを出す).
	void FinishBossIntro();

	// 上下の黒帯(タイトルシーンと同じもの).
	void ShowLetterbox();   // すぐに出す.
	void HideLetterbox();   // Easingで画面外へ送る.
	void LetterboxUpdate();
	void DrawLetterbox();

	// ボス撃破演出を始める(暗転 → 撃破カットシーン → ゲームクリア).
	void StartBossDefeat();
	// ボス撃破演出中の更新. ボスとカメラ以外は止める.
	void BossDefeatUpdate();

	// ゲーム開始時の「強化しろ！」の更新・描画.
	void StartBannerUpdate();
	void DrawStartBanner();

	// ボス出現までの残り時間(upgradeTimerゲージの下に出す).
	void DrawBossSpawnCountdown();
private:
	// ボス撃破演出の段階.
	enum class BossDefeatPhase {
		kNone,     // 演出していない.
		kFadeOut,  // 暗転中.
		kFadeIn,   // 暗転が開けている途中(カットシーンは最初のキーで待機).
		kCutscene, // 撃破カットシーン再生中.
		kClear,    // ゲームクリア表示中.
	};
	BossDefeatPhase bossDefeatPhase_ = BossDefeatPhase::kNone;
	// 再生中のボス撃破カットシーン.
	std::unique_ptr<IBossCutscene> bossDefeatCutscene_;
	std::unique_ptr<GameClearMenu> gameClearMenu_;

	// ボス戦の経過時間(= ボスの討伐時間. 登場演出が終わってから撃破されるまで).
	float bossBattleTime_ = 0.0f;

	// 登場演出中のボス(演出が終わった時にUIを出すため. 演出が終わったら nullptr).
	IBoss* introBoss_ = nullptr;
private:
	// 上下の黒帯.
	enum class LetterboxPhase {
		kHidden, // 出していない.
		kShown,  // 出している.
		kHiding, // 画面外へ送っている途中.
	};
	LetterboxPhase letterboxPhase_ = LetterboxPhase::kHidden;
	float letterboxTimer_ = 0.0f;
	static inline const float kLetterboxHeight = 50.0f;
	static inline const float kLetterboxHideTime = 0.5f;
private:
	// ゲーム開始時の「強化しろ！」.
	enum class StartBannerPhase {
		kWait,    // 開始時の明転が終わるのを待つ.
		kIn,      // 大きい所から縮みながら出てくる(GameOverと同じ演出).
		kHold,    // 表示したまま待つ.
		kFadeOut, // フェードアウト.
		kFinish,
	};
	StartBannerPhase startBannerPhase_ = StartBannerPhase::kWait;
	float startBannerTimer_ = 0.0f;
	static inline const float kStartBannerInTime = 0.5f;
	// 表示されてからフェードアウトを始めるまでの時間.
	static inline const float kStartBannerHoldTime = 1.0f;
	static inline const float kStartBannerFadeOutTime = 0.5f;
	static inline const float kStartBannerFontSize = 96.0f;
	// 出てくる時の最初の大きさ(倍率).
	static inline const float kStartBannerStartScale = 4.0f;
	// 「強化しろ！」の文字の枠線の太さ(px. 等倍の時).
	static inline const float kStartBannerOutlineThickness = 5.0f;
	// 「ボス出現まで」の文字の枠線の太さ(px).
	static inline const float kTimerTextOutlineThickness = 3.0f;
private:
	// ボス登場演出の段階.
	enum class BossIntroPhase {
		kNone,     // 演出していない.
		kFadeOut,  // 暗転中.
		kFadeIn,   // 暗転が開けている途中(カットシーンは最初のキーで待機).
		kCutscene, // カットシーン再生中.
	};
	BossIntroPhase bossIntroPhase_ = BossIntroPhase::kNone;
	// 暗転しきった時に出すボス.
	BossType pendingBossType_ = BossType::kGrazer;
	// 再生中のボス登場カットシーン(再生していない時は nullptr).
	std::unique_ptr<IBossCutscene> bossCutscene_;
	// 暗転・明転にかける時間.
	static inline float kBossIntroFadeOutTime = 0.6f;
	static inline float kBossIntroFadeInTime = 0.6f;
	// ボス登場演出の前にプレイヤーを移動させる位置.
	static inline const Vector3 kBossIntroPlayerPosition = { 0.0f,0.0f,-10.0f };
	// ステージの中心(ボスの出現位置. 撃破演出もここで行う).
	static inline const Vector3 kStageCenter = { 0.0f,0.0f,0.0f };
private:
	// プレイヤーの移動できる範囲(原点中心. x = 横幅, y = 奥行き(Z)).
	Vector2 fieldRange_;
	// カメラに映る範囲に対する移動できる範囲の倍率.
	static inline float kFieldRangeRate = 1.3f;
	// 移動範囲の基準にする地面の高さ.
	static inline float kFieldGroundY = 0.0f;
	// 上下の端に着いた時にカメラがフィールドの外を映す奥行きの幅.
	static inline float kCameraOverflowZ = 3.0f;
	// 壁際でプレイヤーの体がはみ出さないようにする余白.
	static inline float kFieldPlayerMargin = 1.5f;
private:
	std::unique_ptr<Player> player_;
	std::unique_ptr<Skydome> skydome_;
	std::unique_ptr<Ground> ground_;

	std::unique_ptr<Emitter> worldFrameEmitter_;
	std::unique_ptr<Emitter> worldBigFrameEmitter_;

	std::unique_ptr<PauseMenu> pauseMenu_;
	std::unique_ptr<GameOverMenu> gameOverMenu_;
	std::unique_ptr<Fade> fade_;
	float startFade_;
	bool useSkipStart_;
	bool useSkipEnd_;
private:
	void TutorialInitialize();
	void TutorialUpdate();
	void TutorialDraw();
private:
	float tutorialTimer_;
	float tutorialTimerMax_ = 1.0f;

	float gameclearTimer_;
	float gameclearTimerMax_ = 0.5f;

	float gameoverTimer_;
	float gameoverTimerMax_ = 0.5f;
	float gameoverMenuTimerMax_ = 1.5f;

	bool isBossDeath_;
	bool isBGMStart_;

	std::unique_ptr<HPGauge> timerGauge_;
	float kUpgradeTimeMax = 180.0f;
	float upgradeTimer_ = 0.0f;
	bool isBossSpawn_ = false;
	// upgradeTimerの残り10秒からの1秒ごとのカウントダウン表示.
	CountdownBanner upgradeCountdown_;
private:
	static inline const float kBGMVolume = 0.3f;
	SoundData musPhase1_;
	SoundData musPhase1Intro_;
	SoundData musPhase2_;
	SoundData musPhase2Intro_;
};