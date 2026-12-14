#pragma once
#include <string>
#include "IScene.h"
#include "Satlib.h"
#include "Skydome.h"
#include "Ground.h"
#include "Player.h"
#include "GameCamera.h"
#include "Fade.h"
#include "EnemyManager.h"
#include "PauseMenu.h"
#include "ControlGuide.h"

/// <summary>
/// チュートリアルシーン.
/// ・カメラは固定。プレイヤーはカメラに映る範囲の外へは出られない.
/// ・プレイヤーはダメージを受けない.
/// ・TutorialStepの順に進み、最後に決定ボタンでGameSceneへ移行する.
/// </summary>
class TutorialScene : public IScene {
public:
	/// <summary>
	/// チュートリアルの段階(この順番で進む).
	/// 段階を増やす時は kCount より前に追加し、
	/// TutorialScene.cpp の「段階ごとの処理」に Initialize / Update と文字列を追加する.
	/// </summary>
	enum class TutorialStep {
		kMove,        // 「うごいてみよう！」     : 移動のみ可能. 一定距離移動したら次へ.
		kAttack,      // 「攻撃してみよう！」     : ショット解禁. 的の敵を倒したら次へ.
		kGoldExplain, // 説明 : 敵を倒すとゴールドを落とす. 決定ボタンで次へ.
		kGraze,       // 「弾にかすってみよう！」 : 無敵の敵が弾を1発ずつ撃つ. EXPが最大になったら次へ.
		kLevelPointExplain, // 説明 : 緑のゲージがたまるとレベルポイントがもらえる. 決定ボタンで次へ.
		kAbsorb,      // 「弾を吸収してみよう！」 : 無敵の敵が遅い弾を撃つ. かすり続けて弾を吸収したら次へ.
		kAbsorbExplain, // 説明 : 吸収すると通常の5倍EXPがもらえる. 決定ボタンで次へ.
		kShopOpen,    // 「ショップを開いてみよう！」: ショップを開いたら次へ.
		kShopExplain, // ショップの説明 : 今は処理なしで次へ.
		kFinish,      // チュートリアル終了 : 決定ボタンでGameSceneへ.

		kCount,
	};

public:
	~TutorialScene();
	void Initialize() override;

	void Update() override;

	void Draw() override;

private:
	/*=============================================================
	段階の管理.
	=============================================================*/
	// 指定した段階に切り替える(その段階のInitializeを呼ぶ).
	void ChangeStep(TutorialStep step);
	// 今の段階のクリア条件を満たした時に呼ぶ(少し待ってから次の段階へ進む).
	void ClearStep();
	// クリア後の待ち時間を進め、終わったら次の段階へ.
	void StepClearUpdate();

	/*=============================================================
	段階ごとの処理.
	=============================================================*/
	void StepMoveInitialize();
	void StepMoveUpdate();

	void StepAttackInitialize();
	void StepAttackUpdate();

	// 説明だけを出す段階(kGoldExplain / kLevelPointExplain / kAbsorbExplain)の共通処理.
	// 少し待ってから決定ボタンで次の段階へ進む.
	void StepExplainInitialize();
	void StepExplainUpdate();
	// 説明だけを出す段階か.
	bool IsExplainStep(TutorialStep step) const;

	void StepGrazeInitialize();
	void StepGrazeUpdate();

	void StepAbsorbInitialize();
	void StepAbsorbUpdate();

	void StepShopOpenInitialize();
	void StepShopOpenUpdate();

	void StepShopExplainInitialize();
	void StepShopExplainUpdate();

	void StepFinishInitialize();
	void StepFinishUpdate();

	/*=============================================================
	カメラ・移動範囲.
	=============================================================*/
	// カメラを固定位置にする.
	void SetFixedCamera();
	// カメラに映る地面の範囲から、プレイヤーの移動範囲を求める.
	void CalculateMovableArea();
	// プレイヤーを移動範囲の中に押し戻す.
	void ClampPlayerInArea();

	/*=============================================================
	UI.
	=============================================================*/
	// 画面上部に出す課題の文字列(「うごいてみよう！」など).
	std::string GetStepTitle(TutorialStep step) const;
	// 課題の下に出す操作説明.
	std::string GetStepHint(TutorialStep step) const;
	// 課題・操作説明(ショップを開いている間は出さない).
	void DrawStepUI();
	// 「クリア！」の表示(ショップより手前に描画する).
	void DrawStepClearUI();
	// チュートリアル終了のUI.
	void DrawFinishUI();

	// 決定ボタン(Space / Enter / Z / パッドA).
	bool TriggerDecide() const;

	void CheckAllCollisions();

private:
	std::unique_ptr<Player> player_;
	std::unique_ptr<Skydome> skydome_;
	std::unique_ptr<Ground> ground_;
	std::unique_ptr<Fade> fade_;
	// ポーズメニュー(パッド : START、キーボード : P).
	std::unique_ptr<PauseMenu> pauseMenu_;

	TutorialStep currentStep_ = TutorialStep::kMove;

	// 今の段階のクリア条件を満たしたか(trueの間はクリア表示を出して待つ).
	bool isStepClear_ = false;
	float stepClearTimer_ = 0.0f;
	// クリアしてから次の段階に進むまでの時間(秒).
	static inline const float kStepClearWaitTime = 1.0f;

	// 段階が始まってからの時間(秒、実時間).
	float stepTimer_ = 0.0f;

	/*=============================================================
	カメラ・移動範囲.
	=============================================================*/
	// 固定カメラの位置・角度(GameCameraと同じ見え方).
	static inline const Vector3 kCameraPosition = { 0.0f,40.0f,-23.0f };
	static inline const Vector3 kCameraRotate = { Radian(60.0f),0.0f,0.0f };

	// プレイヤーの開始位置.
	static inline const Vector3 kPlayerStartPosition = { 0.0f,0.0f,-5.0f };

	// 画面端からの余白(ワールド座標). モデルが画面からはみ出さないようにする.
	static inline const float kAreaMargin = 1.5f;

	// 移動範囲(カメラが斜め上から見下ろすので、奥ほど広い台形になる).
	float areaNearZ_ = 0.0f;         // 手前(画面下端)のZ.
	float areaFarZ_ = 0.0f;          // 奥(画面上端)のZ.
	float areaNearHalfWidth_ = 0.0f; // 手前での横幅の半分.
	float areaFarHalfWidth_ = 0.0f;  // 奥での横幅の半分.

	/*=============================================================
	kMove.
	=============================================================*/
	// この距離だけ移動したらクリア.
	static inline const float kMoveClearDistance = 20.0f;
	float moveDistance_ = 0.0f;
	Vector3 prePlayerPosition_ = {};

	/*=============================================================
	kAttack / kGraze.
	=============================================================*/
	// 敵の出現位置.
	// 上部のダイアログ(下端は地面上で z≒7 付近)に隠れないよう手前に置く.
	static inline const Vector3 kTargetEnemyPosition = { 0.0f,0.0f,3.0f };
	static inline const Vector3 kGrazeEnemyPosition = { 0.0f,0.0f,4.0f };

	// kGraze開始時のレベルアップ回数(これより増えたらクリア).
	uint32_t startLevelUpCount_ = 0;

	/*=============================================================
	説明の段階(kGoldExplain / kLevelPointExplain).
	=============================================================*/
	// 説明が出てから決定を受け付けるまでの時間(秒). 読まずに飛ばさないようにする.
	static inline const float kExplainInputDelay = 0.75f;

	/*=============================================================
	kAbsorb.
	=============================================================*/
	static inline const Vector3 kAbsorbEnemyPosition = { 0.0f,0.0f,4.0f };
	// この数だけ弾を吸収したらクリア.
	static inline const uint32_t kAbsorbClearCount = 1;
	// kAbsorb開始時に吸収済みだった弾の数.
	uint32_t startAbsorbedBulletCount_ = 0;

	/*=============================================================
	kFinish.
	=============================================================*/
	// 終了UIが出てから決定を受け付けるまでの時間(秒). 誤操作で飛ばさないようにする.
	static inline const float kFinishInputDelay = 0.5f;
	// 終了UIを表示しているか(ショップを閉じてから表示する).
	bool isShowFinishUI_ = false;
	float finishUITimer_ = 0.0f;
	// 決定ボタンが押されてGameSceneへのフェードを始めたか.
	bool isSceneChanging_ = false;

	/*=============================================================
	UIのレイアウト(UI座標 : 画面の中心が(0,0)、右が+X、下が+Y).
	=============================================================*/
	Vector2 titleBoxPosition_ = { -320.0f,-340.0f }; // 課題の枠の左上.
	Vector2 titleBoxSize_ = { 640.0f,80.0f };
	float titleFontSize_ = 44.0f;

	Vector2 hintBoxPosition_ = { -320.0f,-252.0f };  // 操作説明の枠の左上.
	Vector2 hintBoxSize_ = { 640.0f,56.0f };
	float hintFontSize_ = 26.0f;

	Vector2 explainBoxSize_ = { 640.0f,120.0f };     // 説明の段階での操作説明の枠(複数行を出すので大きくする).

	Vector2 clearTextPosition_ = { 0.0f,-150.0f };   // 「クリア！」の中心.
	float clearFontSize_ = 56.0f;

	Vector2 finishBoxPosition_ = { -320.0f,-130.0f }; // 終了UIの枠の左上.
	Vector2 finishBoxSize_ = { 640.0f,260.0f };
	float finishFontSize_ = 40.0f;

	Vector2 closeShopBoxPosition_ = { -240.0f,290.0f }; // 「Escキーでショップを閉じる」の枠の左上.
	Vector2 closeShopBoxSize_ = { 480.0f,50.0f };
};
