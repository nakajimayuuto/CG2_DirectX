#pragma once
#include "Satlib.h"
#include "Fade.h"
class PauseMenu{
public:
	void Initialize();

	void Update();

	void Draw();

	void ShowMenu();

	bool GetIsActive() { return isActive_; };
private:
	bool TriggerUp();
	bool TriggerDown(); 
	bool TriggerSubmit();
	void CheckCurrentPhase();
private:
	bool isActive_;
	float preGameTimeSpeed_;

	float startTimer_;
	static inline float kStartTimerMax = 0.1f;

	bool isFinish_;
	float finishTimer_;
	static inline float kFinishTimerMax = 0.2f;

	int32_t currentSelect_ = 0;
	int32_t maxSelect_ = 0;
	
	std::unique_ptr<Fade> fade_;
};

class GameOverMenu{
public:
	void Initialize();

	void Update();

	void Draw();

	void ShowMenu();

	bool GetIsActive() { return isActive_; };

	bool GetCanGameUpdate() { return canGameUpdate_; };
private:
	bool TriggerUp();
	bool TriggerDown(); 
	bool TriggerSubmit();
	void CheckCurrentPhase();
private:
	bool isActive_;
	bool canGameUpdate_;
	float preGameTimeSpeed_;

	bool isFinish_;
	float finishTimer_;
	static inline float kFinishTimerMax = 0.2f;

	int32_t currentSelect_ = 0;
	int32_t maxSelect_ = 0;
	
	std::unique_ptr<Fade> fade_;

	float gameoverTimer_;
	float gameoverTimerMax_ = 1.0f;
	float gameoverMenuTimerMax_ = 1.5f;

	float menuTimer_;
	float menuTimerMax_ = 1.0f;

	Vector3 menuPos_;
	Vector3 gameOverPos_;
};

/// <summary>
/// ゲームクリアのメニュー(GameOverMenuと同じ演出でゲームクリアを出し、リトライ / タイトルへを選ぶ).
/// ボスの討伐時間も表示する.
/// </summary>
class GameClearMenu {
public:
	void Initialize();

	void Update();

	void Draw();

	/// <summary>
	/// メニューを出す.
	/// </summary>
	/// <param name="bossDefeatTime">ボスの討伐時間(秒)</param>
	void ShowMenu(float bossDefeatTime);

	bool GetIsActive() { return isActive_; };
private:
	bool TriggerUp();
	bool TriggerDown();
	bool TriggerSubmit();
private:
	bool isActive_ = false;
	bool isFinish_ = false;

	int32_t currentSelect_ = 0;
	static inline const int32_t kSelectMax = 1; // 0 : リトライ, 1 : タイトルへ.

	std::unique_ptr<Fade> fade_;

	// 「ゲームクリア」が出てくるまでの時間.
	float clearTimer_ = 0.0f;
	float clearTimerMax_ = 1.0f;
	// 出てからメニューが出始めるまでの時間.
	float clearMenuTimerMax_ = 1.5f;

	float menuTimer_ = 0.0f;
	float menuTimerMax_ = 1.0f;

	Vector3 menuPos_;
	Vector3 gameClearPos_;

	// ボスの討伐時間(秒).
	float bossDefeatTime_ = 0.0f;
};

