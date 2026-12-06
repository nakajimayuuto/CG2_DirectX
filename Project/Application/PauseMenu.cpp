#include "PauseMenu.h"
#include <algorithm>
#include <format>
void PauseMenu::Initialize() {
	fade_ = std::make_unique<Fade>();
	fade_->Initialize();
	fade_->SetColor({ 0.0f,0.0f,0.0f });
	currentSelect_ = 0;
	startTimer_ = 0.0f;
	finishTimer_ = 0.0f;
	isActive_ = false;
	isFinish_;
	maxSelect_ = 0;
	//switch (gGameProgress) {
	//case kPhase1Clear:
	//	maxSelect_ = 0;
	//	break;
	//case kPhase2Clear:
	//	maxSelect_ = 1;
	//	break;
	//}
}

void PauseMenu::Update() {
	if (!isActive_) {
		return;
	}
	InputManager* input = InputManager::GetInstance();
	CheckCurrentPhase();

	startTimer_ += DeltaTime::GetInstance()->GetDeltaTime();

	if (startTimer_ < kStartTimerMax) {
		return;
	}

	if (!isFinish_) {
		if (input->TriggerKey(DIK_P) || input->TriggerPadButton(PadButtons::INPUT_START)) {
			SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
			DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
			isActive_ = false;
		}
	}

	if (isFinish_) {
		if (fade_->isFinished()) {
			switch (currentSelect_) {
			case 0:
				finishTimer_ += DeltaTime::GetInstance()->GetDeltaTime();

				if (startTimer_ < kStartTimerMax) {
					isActive_ = false;
				}
				break;
			case 1:
				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ReloadScene();
				break;
			case 2:
				//if (maxSelect_ == 2) {
				//	gGamePhase = GamePhase::kBossPhaseChangeAnim;
				//} else if (maxSelect_ == 1) {
				//	gGamePhase = GamePhase::kGameStartAnim;
				//} else {
				//	gGamePhase = GamePhase::kTutorial;
				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ChengeScene(SceneName::kTitleScene);
				break;
				//}
				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ReloadScene();
				break;
			case 3:
				//if (maxSelect_ == 2) {
				//	gGamePhase = GamePhase::kGameStartAnim;
				//} else {
				//	gGamePhase = GamePhase::kTutorial;
				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ChengeScene(SceneName::kTitleScene);
				break;
				//}

				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ReloadScene();
				break;
			case 4:
				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ChengeScene(SceneName::kTitleScene);
				break;
			}
		}

		fade_->Update();
		return;
	}

	if (TriggerDown()) {
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		currentSelect_++;
		if (currentSelect_ > maxSelect_ + 2) {
			currentSelect_ = maxSelect_ + 2;
		}
	}
	if (TriggerUp()) {
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		currentSelect_--;

		if (currentSelect_ < 0) {
			currentSelect_ = 0;
		}
	}

	if (TriggerSubmit()) {
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		isFinish_ = true;

		switch (currentSelect_) {
		case 0:
			DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
			isActive_ = false;
			break;
		case 1:
		case 2:
		case 3:
		case 4:
			fade_->Start(Fade::Status::FadeOut, 1.0f);
			break;
		default:
			break;
		}
	}

	fade_->Update();
}

void PauseMenu::Draw() {
	if (!isActive_) {
		return;
	}

	Renderer::GetInstance()->DrawSprite(
		Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,0.0f,0.0f }), Vector2(1280.0f, 720.0f),
		"white_template",
		{ 0.0f,0.0f,0.0f,Easing(0.0f,0.5f,startTimer_,kStartTimerMax,EaseType::kEaseIn) }
	);

	Renderer::GetInstance()->DrawSprite(
		Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,-300.0f,0.0f }),
		"pause",
		{ 1.0f,1.0f,1.0f,1.0f }
	);

	Renderer::GetInstance()->DrawSprite(
		Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,-150.0f,0.0f }),
		"return_to_game",
		currentSelect_ == 0 ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
	);

	Renderer::GetInstance()->DrawSprite(
		Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,-50.0f + (maxSelect_ * 100.0f),0.0f }),
		"retry",
		currentSelect_ == (1 + maxSelect_) ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
	);

	Renderer::GetInstance()->DrawSprite(
		Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,50.0f + (maxSelect_ * 100.0f),0.0f }),
		"return_to_title",
		currentSelect_ == (2 + maxSelect_) ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
	);

	switch (maxSelect_) {
	case 1:
		Renderer::GetInstance()->DrawSprite(
			Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,-50.0f,0.0f }),
			"retry_phase2",
			currentSelect_ == (maxSelect_) ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
		);
		break;
	case 2:
		Renderer::GetInstance()->DrawSprite(
			Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,50.0f,0.0f }),
			"retry_phase2",
			currentSelect_ == (maxSelect_) ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
		);
		Renderer::GetInstance()->DrawSprite(
			Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,-50.0f,0.0f }),
			"retry_last_jarona",
			currentSelect_ == (maxSelect_ - 1) ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
		);
		break;
	default:
		break;
	}

	fade_->Draw();
}

void PauseMenu::ShowMenu() {
	isActive_ = true;
	isFinish_ = false;
	currentSelect_ = 0;
	startTimer_ = 0.0f;
	finishTimer_ = 0.0f;
	preGameTimeSpeed_ = DeltaTime::GetInstance()->GetGameTimeSpeed();
	DeltaTime::GetInstance()->SetGameTimeSpeed(0.0f);
}

void PauseMenu::CheckCurrentPhase() {
}
bool PauseMenu::TriggerUp() {
	if (InputManager::GetInstance()->IsGamePadConnect()) {
		if (InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_UP) || InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_LSTICK_UP)) {
			return true;
		}
	} else {
		if (InputManager::GetInstance()->TriggerKey(DIK_UP) || InputManager::GetInstance()->TriggerKey(DIK_W)) {
			return true;
		}
	}

	return false;
}

bool PauseMenu::TriggerDown() {
	if (InputManager::GetInstance()->IsGamePadConnect()) {
		if (InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_DOWN) || InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_LSTICK_DOWN)) {
			return true;
		}
	} else {
		if (InputManager::GetInstance()->TriggerKey(DIK_DOWN) || InputManager::GetInstance()->TriggerKey(DIK_S)) {
			return true;
		}
	}

	return false;
}

bool PauseMenu::TriggerSubmit() {
	if (InputManager::GetInstance()->IsGamePadConnect()) {
		if (InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_A) || InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_B)) {
			return true;
		}
	} else {
		if (InputManager::GetInstance()->TriggerKey(DIK_SPACE) || InputManager::GetInstance()->TriggerKey(DIK_Z)) {
			return true;
		}
	}

	return false;
}

void GameOverMenu::Initialize() {
	fade_ = std::make_unique<Fade>();
	fade_->Initialize();
	fade_->SetColor({ 0.0f,0.0f,0.0f });
	currentSelect_ = 0;
	menuTimer_ = 0.0f;
	finishTimer_ = 0.0f;
	isActive_ = false;
	canGameUpdate_ = false;
	isFinish_;
	maxSelect_ = 0;
}

void GameOverMenu::Update() {
	if (!isActive_) {
		return;
	}
	InputManager* input = InputManager::GetInstance();
	CheckCurrentPhase();

	//startTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
	//
	//if (startTimer_ < kStartTimerMax) {
	//	return;
	//}

	//if (input->TriggerKey(DIK_P) || input->TriggerPadButton(PadButtons::INPUT_START)) {
	//	DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
	//	isActive_ = false;
	//}

	if (!DeltaTime::GetInstance()->GetIsHitStop()) {
		if (gameoverTimer_ >= gameoverMenuTimerMax_) {
			gameoverTimer_ = gameoverMenuTimerMax_;

			if (menuTimer_ >= menuTimerMax_) {
				menuTimer_ = menuTimerMax_;
			} else {
				menuTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
			}
			DeltaTime::GetInstance()->SetGameTimeSpeed(0.0f);
		} else if (gameoverTimer_ >= gameoverMenuTimerMax_) {
			gameoverTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
			DeltaTime::GetInstance()->SetGameTimeSpeed(0.0f);
			return;
		} else {
			gameoverTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
			DeltaTime::GetInstance()->SetGameTimeSpeed(Easing(1.0f, 0.0f, gameoverTimer_, gameoverTimerMax_, EaseType::kConstant));
			return;
		}
	}

	menuPos_ = Easing({ 0.0f,1000.0f,0.0f }, { 0.0f,100.0f,0.0f }, menuTimer_, menuTimerMax_, EaseType::kEaseOut);
	gameOverPos_ = Easing({ 0.0f,0.0f,0.0f }, { 0.0f,-200.0f,0.0f }, menuTimer_, menuTimerMax_, EaseType::kEaseOut);

	if (isFinish_) {
		if (fade_->isFinished()) {
			switch (currentSelect_) {
				//case 0:
				//	finishTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
				//
				//	if (startTimer_ < kStartTimerMax) {
				//		isActive_ = false;
				//	}
				//	break;
			case 0:
				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ReloadScene();
				break;
			case 1:
				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ChengeScene(SceneName::kTitleScene);
				break;

				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ReloadScene();
				break;
			case 2:
				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ChengeScene(SceneName::kTitleScene);
				break;


				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ReloadScene();
				break;
			case 3:
				DeltaTime::GetInstance()->SetGameTimeSpeed(preGameTimeSpeed_);
				SceneManager::GetInstance()->ChengeScene(SceneName::kTitleScene);
				break;
			}
		}

		fade_->Update();
		return;
	}

	if (TriggerDown()) {
		currentSelect_++;
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		if (currentSelect_ > maxSelect_ + 1) {
			currentSelect_ = maxSelect_ + 1;
		}
	}
	if (TriggerUp()) {
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		currentSelect_--;

		if (currentSelect_ < 0) {
			currentSelect_ = 0;
		}
	}

	if (TriggerSubmit()) {
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		isFinish_ = true;

		switch (currentSelect_) {
		case 0:
		case 1:
		case 2:
		case 3:
			fade_->Start(Fade::Status::FadeOut, 1.0f);
			break;
		default:
			break;
		}
	}

	fade_->Update();
}

void GameOverMenu::Draw() {
	if (!isActive_) {
		return;
	}

	//Renderer::GetInstance()->DrawSprite(
	//	Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,-300.0f,0.0f }),
	//	"pause",
	//	{ 1.0f,1.0f,1.0f,1.0f }
	//);
	//
	//Renderer::GetInstance()->DrawSprite(
	//	Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,-150.0f,0.0f }),
	//	"return_to_game",
	//	currentSelect_ == 0 ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
	//);

	if (!DeltaTime::GetInstance()->GetIsHitStop()) {

		Renderer::GetInstance()->DrawSprite(
			Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,0.0f,0.0f }), Vector2(1280.0f, 720.0f),
			"white_template",
			{ 0.0f,0.0f,0.0f,Easing(0.0f,0.5f,menuTimer_,menuTimerMax_,EaseType::kEaseIn) }
		);

		Renderer::GetInstance()->DrawSprite(Transform::GetInitialValue(Easing({ 100.0f,100.0f,100.0f }, { 1.0f,1.0f,1.0f }, gameoverTimer_, gameoverTimerMax_, EaseType::kEaseOut), { 0.0f,0.0f,0.0f }, gameOverPos_), "gameover", { 1.0f,1.0f,1.0f,Easing(0.0f,1.0f, gameoverTimer_, gameoverTimerMax_, EaseType::kEaseOut) });


		Renderer::GetInstance()->DrawSprite(
			Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, menuPos_ + Vector3(0.0f, -50.0f + (maxSelect_ * 100.0f), 0.0f)),
			"retry",
			currentSelect_ == (0 + maxSelect_) ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
		);

		Renderer::GetInstance()->DrawSprite(
			Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, menuPos_ + Vector3(0.0f, 50.0f + (maxSelect_ * 100.0f), 0.0f)),
			"return_to_title",
			currentSelect_ == (1 + maxSelect_) ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
		);

		switch (maxSelect_) {
		case 1:
			Renderer::GetInstance()->DrawSprite(
				Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, menuPos_ + Vector3(0.0f, -50.0f, 0.0f)),
				"retry_phase2",
				currentSelect_ == (maxSelect_ - 1) ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
			);
			break;
		case 2:
			Renderer::GetInstance()->DrawSprite(
				Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, menuPos_ + Vector3(0.0f, 50.0f, 0.0f)),
				"retry_phase2",
				currentSelect_ == (maxSelect_ - 1) ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
			);
			Renderer::GetInstance()->DrawSprite(
				Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, menuPos_ + Vector3(0.0f, -50.0f, 0.0f)),
				"retry_last_jarona",
				currentSelect_ == (maxSelect_ - 2) ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
			);
			break;
		default:
			break;
		}
	}

	fade_->Draw();
}

void GameOverMenu::ShowMenu() {
	SoundManager::GetInstance()->SoundPlay("snd_near_attack", 1.0f, 1.0f, kSoundEffect);
	isActive_ = true;
	isFinish_ = false;
	canGameUpdate_ = false;
	currentSelect_ = 0;
	gameoverTimer_ = 0.0f;
	menuTimer_ = 0.0f;
	finishTimer_ = 0.0f;
	preGameTimeSpeed_ = DeltaTime::GetInstance()->GetGameTimeSpeed();
	DeltaTime::GetInstance()->SetGameTimeSpeed(0.0f);
}

void GameOverMenu::CheckCurrentPhase() {

}
bool GameOverMenu::TriggerUp() {
	if (InputManager::GetInstance()->IsGamePadConnect()) {
		if (InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_UP) || InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_LSTICK_UP)) {
			return true;
		}
	} else {
		if (InputManager::GetInstance()->TriggerKey(DIK_UP) || InputManager::GetInstance()->TriggerKey(DIK_W)) {
			return true;
		}
	}

	return false;
}

bool GameOverMenu::TriggerDown() {
	if (InputManager::GetInstance()->IsGamePadConnect()) {
		if (InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_DOWN) || InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_LSTICK_DOWN)) {
			return true;
		}
	} else {
		if (InputManager::GetInstance()->TriggerKey(DIK_DOWN) || InputManager::GetInstance()->TriggerKey(DIK_S)) {
			return true;
		}
	}

	return false;
}

/*=============================================================
GameClearMenu.
=============================================================*/
void GameClearMenu::Initialize() {
	fade_ = std::make_unique<Fade>();
	fade_->Initialize();
	fade_->SetColor({ 0.0f,0.0f,0.0f });
	currentSelect_ = 0;
	clearTimer_ = 0.0f;
	menuTimer_ = 0.0f;
	isActive_ = false;
	isFinish_ = false;
	bossDefeatTime_ = 0.0f;
	menuPos_ = { 0.0f,1000.0f,0.0f };
	gameClearPos_ = { 0.0f,0.0f,0.0f };
}

void GameClearMenu::Update() {
	if (!isActive_) {
		return;
	}

	// ゲームオーバーと同じ流れ : 「ゲームクリア」が出る → 少し待つ → メニューが下から出てくる.
	if (clearTimer_ < clearMenuTimerMax_) {
		clearTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
		return;
	}
	if (menuTimer_ < menuTimerMax_) {
		menuTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
		if (menuTimer_ > menuTimerMax_) {
			menuTimer_ = menuTimerMax_;
		}
	}

	menuPos_ = Easing({ 0.0f,1000.0f,0.0f }, { 0.0f,100.0f,0.0f }, menuTimer_, menuTimerMax_, EaseType::kEaseOut);
	gameClearPos_ = Easing({ 0.0f,0.0f,0.0f }, { 0.0f,-200.0f,0.0f }, menuTimer_, menuTimerMax_, EaseType::kEaseOut);

	if (isFinish_) {
		if (fade_->isFinished()) {
			DeltaTime::GetInstance()->SetGameTimeSpeed(1.0f);
			switch (currentSelect_) {
			case 0:
				SceneManager::GetInstance()->ReloadScene();
				break;
			case 1:
			default:
				SceneManager::GetInstance()->ChengeScene(SceneName::kTitleScene);
				break;
			}
		}
		fade_->Update();
		return;
	}

	// メニューが出きるまでは選択させない.
	if (menuTimer_ < menuTimerMax_) {
		fade_->Update();
		return;
	}

	if (TriggerDown()) {
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		currentSelect_ = (std::min)(currentSelect_ + 1, kSelectMax);
	}
	if (TriggerUp()) {
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		currentSelect_ = (std::max)(currentSelect_ - 1, 0);
	}

	if (TriggerSubmit()) {
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		isFinish_ = true;
		fade_->Start(Fade::Status::FadeOut, 1.0f);
	}

	fade_->Update();
}

void GameClearMenu::Draw() {
	if (!isActive_) {
		return;
	}

	Renderer::GetInstance()->DrawSprite(
		Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,0.0f,0.0f }), Vector2(1280.0f, 720.0f),
		"white_template",
		{ 0.0f,0.0f,0.0f,Easing(0.0f,0.5f,menuTimer_,menuTimerMax_,EaseType::kEaseIn) }
	);

	// ゲームオーバーと同じ演出(大きい所から縮みながらフェードイン).
	Renderer::GetInstance()->DrawSprite(
		Transform::GetInitialValue(Easing({ 100.0f,100.0f,100.0f }, { 1.0f,1.0f,1.0f }, clearTimer_, clearTimerMax_, EaseType::kEaseOut), { 0.0f,0.0f,0.0f }, gameClearPos_),
		"gameclear",
		{ 1.0f,1.0f,1.0f,Easing(0.0f,1.0f, clearTimer_, clearTimerMax_, EaseType::kEaseOut) });

	// ボスの討伐時間(分:秒.小数2桁).
	const int totalCentiSeconds = static_cast<int>(bossDefeatTime_ * 100.0f);
	const int minutes = totalCentiSeconds / 6000;
	const int seconds = (totalCentiSeconds / 100) % 60;
	const int centiSeconds = totalCentiSeconds % 100;
	const std::string timeText = std::format("ボス討伐時間  {:02}:{:02}.{:02}", minutes, seconds, centiSeconds);
	FontManager::GetInstance()->DrawString("main", timeText,
		{ menuPos_.x, menuPos_.y - 170.0f }, 40.0f,
		{ 1.0f,1.0f,0.6f,Easing(0.0f,1.0f,menuTimer_,menuTimerMax_,EaseType::kEaseOut) }, TextAlign::kCenter, TextVerticalAlign::kMiddle);

	Renderer::GetInstance()->DrawSprite(
		Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, menuPos_ + Vector3(0.0f, -50.0f, 0.0f)),
		"retry",
		currentSelect_ == 0 ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
	);

	Renderer::GetInstance()->DrawSprite(
		Transform::GetInitialValue({ 1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f }, menuPos_ + Vector3(0.0f, 50.0f, 0.0f)),
		"return_to_title",
		currentSelect_ == 1 ? Vector4{ 1.0f,1.0f,0.0f,1.0f } : Vector4{ 1.0f,1.0f,1.0f,1.0f }
	);

	fade_->Draw();
}

void GameClearMenu::ShowMenu(float bossDefeatTime) {
	SoundManager::GetInstance()->SoundPlay("snd_shine", 1.0f, 1.0f, kSoundEffect);
	isActive_ = true;
	isFinish_ = false;
	currentSelect_ = 0;
	clearTimer_ = 0.0f;
	menuTimer_ = 0.0f;
	menuPos_ = { 0.0f,1000.0f,0.0f };
	gameClearPos_ = { 0.0f,0.0f,0.0f };
	bossDefeatTime_ = bossDefeatTime;
	// ゲームの時間は止める(メニューは実時間で動く).
	DeltaTime::GetInstance()->SetGameTimeSpeed(0.0f);
}

bool GameClearMenu::TriggerUp() {
	InputManager* input = InputManager::GetInstance();
	if (input->IsGamePadConnect()) {
		return input->TriggerPadButton(PadButtons::INPUT_UP) || input->TriggerPadButton(PadButtons::INPUT_LSTICK_UP);
	}
	return input->TriggerKey(DIK_UP) || input->TriggerKey(DIK_W);
}

bool GameClearMenu::TriggerDown() {
	InputManager* input = InputManager::GetInstance();
	if (input->IsGamePadConnect()) {
		return input->TriggerPadButton(PadButtons::INPUT_DOWN) || input->TriggerPadButton(PadButtons::INPUT_LSTICK_DOWN);
	}
	return input->TriggerKey(DIK_DOWN) || input->TriggerKey(DIK_S);
}

bool GameClearMenu::TriggerSubmit() {
	InputManager* input = InputManager::GetInstance();
	if (input->IsGamePadConnect()) {
		return input->TriggerPadButton(PadButtons::INPUT_A) || input->TriggerPadButton(PadButtons::INPUT_B);
	}
	return input->TriggerKey(DIK_SPACE) || input->TriggerKey(DIK_Z);
}

bool GameOverMenu::TriggerSubmit() {
	if (InputManager::GetInstance()->IsGamePadConnect()) {
		if (InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_A) || InputManager::GetInstance()->TriggerPadButton(PadButtons::INPUT_B)) {
			return true;
		}
	} else {
		if (InputManager::GetInstance()->TriggerKey(DIK_SPACE) || InputManager::GetInstance()->TriggerKey(DIK_Z)) {
			return true;
		}
	}

	return false;
}