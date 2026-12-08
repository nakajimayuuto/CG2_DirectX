#include "GameScene.h"
#include <algorithm>
#include <cmath>
#include <format>
#include "Satlib.h"
#include "../ProjectileManager.h"
#include "../UpgradeManager.h"

GameScene::~GameScene() {
}

void GameScene::Initialize() {
	tutorialTimer_ = 0.0f;

	SoundManager::GetInstance()->ResetBGM();

	DeltaTime::GetInstance()->SetGameTimeSpeed(1.0f);
	LightManager::GetInstance()->GetDirectionalLightData()->intensity = 1.0f;
	LightManager::GetInstance()->GetDirectionalLightData()->direction = { 0.0f,-1.0f,0.0f };
	LightManager::GetInstance()->GetDirectionalLightData()->color = { 0.5f,0.5f,1.0f,1.0f };
	ParticleManager::GetInstance()->ClearParticles();


	LightManager::GetInstance()->ClearLight();
	Camera::GetInstance()->SetPosition({ 0.0f,2.0f,-30.0f });
	GameCamera::GetInstance()->Initialize();
	player_ = std::make_unique<Player>();
	player_->Initialize();
	player_->SetStartPosition({ 0.0f,1.0f,10.0f });

	// 移動できる範囲を決めて、カメラにも範囲外を映さないように渡す.
	// (Player::Initialize で GameCamera のターゲットが設定された後に呼ぶ)
	CalculateFieldRange();
	//player_->SetInspectorName("Player");
	//if (gGamePhase == GamePhase::kGameStartAnim || gGamePhase == GamePhase::kBossPhase1) {
	//	SoundManager::GetInstance()->SoundPlay("mus_phase1_intro", 1.0f, 0.25f, kBGM, false, "mus_phase1_intro");
	//} else if (gGamePhase == GamePhase::kBossPhaseChangeAnim || gGamePhase == GamePhase::kBossPhase2) {
	//	SoundManager::GetInstance()->SoundPlay("mus_phase2_intro", 1.0f, 0.25f, kBGM, false, "mus_phase2_intro");
	//}

	skydome_ = std::make_unique<Skydome>();
	skydome_->Initialize();

	ground_ = std::make_unique<Ground>();
	ground_->Initialize();

	ProjectileManager::GetInstance()->Initialize();
	ProjectileManager::GetInstance()->SetFieldRange(fieldRange_);

	worldFrameEmitter_ = std::make_unique<Emitter>();
	worldFrameEmitter_->SetParticle(ParticleManager::GetInstance()->GetParticles("fire"));
	// 第一形態.
	//worldFrameEmitter_->Initialize(Transform::GetInitialValue({ 150.0f,10.0f,150.0f }, { 0.0f,0.0f,0.0f }, {0.0f,5.0f,0.0f}), 10, 0.1f);
	// 第二形態.
	worldFrameEmitter_->Initialize(Transform::GetInitialValue({ 150.0f,20.0f,150.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,10.0f,0.0f }), 30, 0.1f);

	worldBigFrameEmitter_ = std::make_unique<Emitter>();
	worldBigFrameEmitter_->SetParticle(ParticleManager::GetInstance()->GetParticles("big_fire"));
	worldBigFrameEmitter_->Initialize(Transform::GetInitialValue({ 150.0f,20.0f,150.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,10.0f,0.0f }), 5, 0.2f);

	Player::RegisterGlobalVariables();


	fade_ = std::make_unique<Fade>();
	fade_->Initialize();
	fade_->SetColor({ 0.0f,0.0f,0.0f });
	fade_->Start(Fade::Status::FadeIn, 1.0f);
	useSkipStart_ = false;
	useSkipEnd_ = false;

	pauseMenu_ = std::make_unique<PauseMenu>();
	pauseMenu_->Initialize();

	gameOverMenu_ = std::make_unique<GameOverMenu>();
	gameOverMenu_->Initialize();

	gameClearMenu_ = std::make_unique<GameClearMenu>();
	gameClearMenu_->Initialize();

	bossDefeatPhase_ = BossDefeatPhase::kNone;
	bossDefeatCutscene_.reset();
	introBoss_ = nullptr;
	letterboxPhase_ = LetterboxPhase::kHidden;
	letterboxTimer_ = 0.0f;
	bossBattleTime_ = 0.0f;

	startBannerPhase_ = StartBannerPhase::kWait;
	startBannerTimer_ = 0.0f;
	//gGamePhase = GamePhase::kBossLastJarona;

	isBossDeath_ = false;

	MapChipManager::GetInstance()->Initialize();

	// 強化レベル・所持財貨をリセット.
	UpgradeManager::GetInstance()->DataClear();
	EnemyManager::GetInstance()->Initialize();
	EnemyManager::GetInstance()->SetTargetTransform(player_->GetTransform());
	EnemyManager::GetInstance()->SetFieldRange(fieldRange_);

	upgradeTimer_ = kUpgradeTimeMax;
	upgradeCountdown_.Reset();
	isBossSpawn_ = false;
	bossCutscene_.reset();
	bossIntroPhase_ = BossIntroPhase::kNone;
	timerGauge_ = std::make_unique<HPGauge>();
	timerGauge_->Initialize(&upgradeTimer_, kUpgradeTimeMax, { 1000.0f,20.0f });
	timerGauge_->SetPosition({ 0.0f,-320.0f });
	timerGauge_->SetColor({ 1.0f,0.3f,0.3f });
	timerGauge_->SetBackColor({ 0.0f,0.0f,0.0f });

	//SoundManager::GetInstance()->SoundPause("mus_phase1");
	SoundManager::GetInstance()->SoundPlay("mus_battle", 1.0f, kBGMVolume, kBGM, true, "mus_battle");
}

void GameScene::Update() {
	DifficultyManager::GetInstance()->Update();
	CollisionManager::GetInstance()->ClearColliderList();
	Player::ApplyGlobalVariables();

	skydome_->Update();
#ifdef _DEBUG


	if (InputManager::GetInstance()->TriggerKey(DIK_L)) {
		SceneManager::GetInstance()->ReloadScene();
	}

	if (InputManager::GetInstance()->TriggerKey(DIK_F3)) {
		Camera::GetInstance()->ChangeCameraMode();
	}

	if (InputManager::GetInstance()->TriggerKey(DIK_F4)) {
		Renderer::GetInstance()->ChangeUseDebugLine();
	}

	// 強化画面のテスト用 : F5で表示切替、F6で財貨を増やす.
	if (InputManager::GetInstance()->TriggerKey(DIK_F5)) {
		UpgradeManager::GetInstance()->ChangeUIActive();
	}
	if (InputManager::GetInstance()->TriggerKey(DIK_F6)) {
		UpgradeManager::GetInstance()->AddGold(GoldType::kGold, 500);
		UpgradeManager::GetInstance()->AddGold(GoldType::kXP, 5);
	}
	if (InputManager::GetInstance()->TriggerKey(DIK_F7)) {
		UpgradeManager::GetInstance()->SetLevel3();
	}
	if (InputManager::GetInstance()->TriggerKey(DIK_F8) && bossIntroPhase_ == BossIntroPhase::kNone) {
		StartBossBattle(BossType::kGrazer);
	}
	if (InputManager::GetInstance()->TriggerKey(DIK_F9)) {
		upgradeTimer_ = 10.0f;
		for (size_t i = 0; i < EnemyManager::GetInstance()->GetEnemyCount(); i++) {
			if (EnemyManager::GetInstance()->GetEnemy(i)->GetIsBoss()) {
				IBoss* boss = reinterpret_cast<IBoss*>(EnemyManager::GetInstance()->GetEnemy(i));
				boss->SetRageTimer(10.0f);
			}
		}
	}
#endif // _DEBUG

	// ゲームクリア中はクリアメニューだけ動かす.
	if (gameClearMenu_->GetIsActive()) {
		gameClearMenu_->Update();
		worldFrameEmitter_->Update();
		worldBigFrameEmitter_->Update();
		fade_->Update();

		Camera::GetInstance()->Update();
		return;
	}

	if (gameOverMenu_->GetIsActive()) {
		if (gameOverMenu_->GetCanGameUpdate()) {
			gameOverMenu_->Update();
			worldFrameEmitter_->Update();
			worldBigFrameEmitter_->Update();
			fade_->Update();

			Camera::GetInstance()->Update();
			return;
		} else {
			gameOverMenu_->Update();
		}
	}

	if (pauseMenu_->GetIsActive()) {
		pauseMenu_->Update();
		worldFrameEmitter_->Update();
		worldBigFrameEmitter_->Update();
		fade_->Update();

		Camera::GetInstance()->Update();
		return;
	} else {
		if (!useSkipStart_) {
			// ボス撃破演出中はポーズできない.
			if (!gameOverMenu_->GetIsActive() && bossDefeatPhase_ == BossDefeatPhase::kNone) {
				if (InputManager::GetInstance()->TriggerPadButton(INPUT_START) || InputManager::GetInstance()->TriggerKey(DIK_P)) {
					pauseMenu_->ShowMenu();
				}

			}
		}
	}

	// ゲーム開始時の「強化しろ！」.
	StartBannerUpdate();
	// 黒帯を画面外へ送るEasing.
	LetterboxUpdate();

	// ボス登場演出中(暗転〜カットシーン)はボスとカメラ以外を止める.
	if (bossIntroPhase_ != BossIntroPhase::kNone) {
		BossIntroUpdate();
		if (SoundManager::GetInstance()->IsFinishedSound("mus_phase1_intro")) {
			SoundManager::GetInstance()->SoundPlay("mus_phase1", 1.0f, kBGMVolume, kBGM, true, "mus_phase1");
		}
		return;
	}

	// ボス撃破演出中(暗転〜カットシーン)はボスとカメラ以外を止める.
	if (bossDefeatPhase_ != BossDefeatPhase::kNone) {
		BossDefeatUpdate();
		return;
	}

	if (isBossSpawn_) {
		if (SoundManager::GetInstance()->IsFinishedSound("mus_phase1_intro")) {
			SoundManager::GetInstance()->SoundPlay("mus_phase1", 1.0f, kBGMVolume, kBGM, true, "mus_phase1");
		}
		// ボス戦中は討伐時間を記録する.
		bossBattleTime_ += DeltaTime::GetInstance()->GetGameTime();
	} else {
		upgradeTimer_ -= DeltaTime::GetInstance()->GetGameTime();
		upgradeCountdown_.Update(upgradeTimer_);
		if (upgradeTimer_ <= 0.0f) {
			upgradeTimer_ = 0.0f;
			StartBossBattle(BossType::kGrazer);
			// 暗転が始まったら、このフレームからプレイヤーたちを止める.
			BossIntroUpdate();
			return;
		}
	}

	tutorialTimer_ += DeltaTime::GetInstance()->GetGameTime();

	//if (tutorialTimer_ >= tutorialTimerMax_) {
	//	tutorialTimer_ -= tutorialTimerMax_;
	//	ProjectileManager::GetInstance()->CreateDiffusionBullet(Transform::GetInitialValue(),
	//		{ 0.0f,0.0f,-10.0f },
	//		BulletType::kNormal,
	//		CollisionAttributeName::kCollisionEnemyAttack,
	//		10.0f,
	//		3.0f,
	//		Radian(15.0f),
	//		5
	//	);
	//}

	EnemyManager::GetInstance()->Update();
	if (!isBossSpawn_) {
		EnemyManager::GetInstance()->SpawnUpdate();
	}

	// ボスが倒されたら撃破演出を始める(次のフレームからプレイヤーたちを止める).
	if (EnemyManager::GetInstance()->GetDefeatedBoss() && bossDefeatPhase_ == BossDefeatPhase::kNone) {
		StartBossDefeat();
	}
	player_->Update();
	ClampPlayerInField();

	ProjectileManager::GetInstance()->Update();

	GameCamera::GetInstance()->Update();


	worldFrameEmitter_->Update();
	worldBigFrameEmitter_->Update();

	AnimSkipUpdate();
	fade_->Update();
	TutorialUpdate();

	if (player_->GetIsDeath()) {
		if ((!gameOverMenu_->GetIsActive())) {
			gameOverMenu_->ShowMenu();

			SoundManager::GetInstance()->SoundPause("mus_phase1_intro");
			SoundManager::GetInstance()->SoundPause("mus_phase1");
			//SoundManager::GetInstance()->SoundPause("mus_phase2_intro");
			//SoundManager::GetInstance()->SoundPause("mus_phase2");
		}
	}

	Camera::GetInstance()->Update();
	CheckAllCollisions();

	UpgradeManager::GetInstance()->Update();
}

void GameScene::Draw() {
	ground_->Draw();
	Renderer* renderer = Renderer::GetInstance();

	ProjectileManager::GetInstance()->Draw();

	player_->InspectorUpdate();
	// 撃破演出(暗転しきってから)とゲームクリア表示中はプレイヤーを描画しない.
	const bool isHidePlayer = bossDefeatPhase_ != BossDefeatPhase::kNone && bossDefeatPhase_ != BossDefeatPhase::kFadeOut;
	if (!isHidePlayer) {
		player_->Draw();
	}

	TutorialDraw();


	//if (gGamePhase != GamePhase::kTutorial && gGamePhase != GamePhase::kBossLastJarona && gGamePhase != GamePhase::kGameClearStage && gGamePhase != GamePhase::kBossLastJaronaAnim) {

	ParticleManager::GetInstance()->Draw();

	EnemyManager::GetInstance()->Draw();
	// 撃破演出中のボス.
	EnemyManager::GetInstance()->DrawDefeatedBoss();

	DrawFieldRangeDebug();

	// ボスの登場・撃破演出中の上下の黒帯.
	DrawLetterbox();
	//renderer->DrawSprite(Transform::GetInitialValue({ 1.0f,1.0f ,1.0f }, { 0.0f,0.0f,0.0f }, { 500.0f,200.0f,0.0f }), "play_guid", { 1.0f,1.0f,1.0f,1.0f });




	//renderer->DrawSprite(Transform::GetInitialValue({ 1.0f,1.0f ,1.0f }, { 0.0f,0.0f,0.0f }, { 265.0f,300.0f,0.0f }), "pause_to_hamburger", { 1.0f,1.0f,1.0f,1.0f });


	if (player_->GetIsDeath()) {
		if (!DeltaTime::GetInstance()->GetIsHitStop()) {
			renderer->DrawSprite(Transform::GetInitialValue(Easing({ 100.0f,100.0f,100.0f }, { 1.0f,1.0f,1.0f }, gameoverTimer_, gameoverTimerMax_, EaseType::kEaseOut), { 0.0f,0.0f,0.0f }, { 0.0f,0.0f,0.0f }), "gameover", { 1.0f,1.0f,1.0f,Easing(0.0f,1.0f, gameoverTimer_, gameoverTimerMax_, EaseType::kEaseOut) });
		}
	}

	const bool isCutscene = bossIntroPhase_ != BossIntroPhase::kNone || bossDefeatPhase_ != BossDefeatPhase::kNone;

	// ボスが出るまでは強化の残り時間ゲージと、ボス出現までの残り時間を出す.
	if (!isBossSpawn_) {
		timerGauge_->Draw();
		DrawBossSpawnCountdown();
		// 残り10秒からの1秒ごとのカウントダウン(画面中央).
		upgradeCountdown_.Draw({ 0.0f,-100.0f }, { 1.0f,0.3f,0.2f });
	}

	DrawStartBanner();

	// 右下の操作説明(演出中・ショップを開いている間は出さない).
	if (!isCutscene && !UpgradeManager::GetInstance()->GetIsActive() && !gameOverMenu_->GetIsActive()) {
		ControlGuide::Draw();
	}

	UpgradeManager::GetInstance()->Draw();

	fade_->Draw();
	pauseMenu_->Draw();
	gameOverMenu_->Draw();
	gameClearMenu_->Draw();
}

/*=============================================================
ゲーム開始時の「強化しろ！」.
=============================================================*/
void GameScene::StartBannerUpdate() {
	const float deltaTime = DeltaTime::GetInstance()->GetDeltaTime();
	switch (startBannerPhase_) {
	case StartBannerPhase::kWait:
		// 開始時の明転が終わったら出す.
		if (fade_->isFinished()) {
			startBannerPhase_ = StartBannerPhase::kIn;
			startBannerTimer_ = 0.0f;
			SoundManager::GetInstance()->SoundPlay("snd_near_attack", 1.0f, 1.0f, kSoundEffect);
		}
		break;
	case StartBannerPhase::kIn:
		startBannerTimer_ += deltaTime;
		if (startBannerTimer_ >= kStartBannerInTime) {
			startBannerPhase_ = StartBannerPhase::kHold;
			startBannerTimer_ = 0.0f;
		}
		break;
	case StartBannerPhase::kHold:
		// 表示されてから1秒後にフェードアウトを始める.
		startBannerTimer_ += deltaTime;
		if (startBannerTimer_ >= kStartBannerHoldTime) {
			startBannerPhase_ = StartBannerPhase::kFadeOut;
			startBannerTimer_ = 0.0f;
		}
		break;
	case StartBannerPhase::kFadeOut:
		startBannerTimer_ += deltaTime;
		if (startBannerTimer_ >= kStartBannerFadeOutTime) {
			startBannerPhase_ = StartBannerPhase::kFinish;
			startBannerTimer_ = 0.0f;
		}
		break;
	default:
		break;
	}
}

void GameScene::DrawStartBanner() {
	float scale = 1.0f;
	float alpha = 1.0f;
	switch (startBannerPhase_) {
	case StartBannerPhase::kIn:
		// GameOverと同じ : 大きい所から縮みながら出てくる(半透明にはしない).
		scale = Easing(kStartBannerStartScale, 1.0f, startBannerTimer_, kStartBannerInTime, EaseType::kEaseOut);
		break;
	case StartBannerPhase::kHold:
		break;
	case StartBannerPhase::kFadeOut:
		alpha = Easing(1.0f, 0.0f, startBannerTimer_, kStartBannerFadeOutTime, EaseType::kEaseIn);
		break;
	default:
		return;
	}

	const std::string text = "強化しろ！";
	const float fontSize = kStartBannerFontSize * scale;
	FontManager* font = FontManager::GetInstance();

	// 枠線付きの文字(枠線の太さも文字と一緒に縮む).
	TextOutline outline;
	outline.thickness = kStartBannerOutlineThickness * scale;
	outline.color = { 0.0f,0.0f,0.0f,alpha };
	font->DrawStringWithOutline("main", text, { 0.0f,-100.0f }, fontSize, outline, { 1.0f,0.3f,0.2f,alpha }, TextAlign::kCenter, TextVerticalAlign::kMiddle);
}

void GameScene::DrawBossSpawnCountdown() {
	// upgradeTimerゲージ(y = -320、高さ20)のすぐ下.
	const int remain = static_cast<int>(std::ceil((std::max)(upgradeTimer_, 0.0f)));
	const std::string text = std::format("ボス出現まで {}秒", remain);
	TextOutline outline;
	outline.thickness = kTimerTextOutlineThickness;
	outline.color = { 0.0f,0.0f,0.0f,1.0f };
	FontManager::GetInstance()->DrawStringWithOutline("main", text, { 0.0f,-290.0f }, 26.0f, outline,
		{ 1.0f,0.6f,0.6f,1.0f }, TextAlign::kCenter, TextVerticalAlign::kMiddle);
}

void GameScene::CheckAllCollisions() {
	CollisionManager::GetInstance()->CheckAllCollision();
}

void GameScene::AnimSkipUpdate() {

	//if (!fade_->isFinished()) {
	return;
	//}

	if (!useSkipStart_) {
		if (InputManager::GetInstance()->IsGamePadConnect()) {
			if (InputManager::GetInstance()->PressPadButton(INPUT_L1) && InputManager::GetInstance()->PressPadButton(INPUT_L1)) {
				fade_->SetColor({ 0.0f,0.0f,0.0f });
				fade_->Start(Fade::Status::FadeOut, 1.0f);
				useSkipStart_ = true;
			}
		} else {
			if (InputManager::GetInstance()->TriggerKey(DIK_LSHIFT) || InputManager::GetInstance()->TriggerKey(DIK_Q)) {
				fade_->SetColor({ 0.0f,0.0f,0.0f });
				fade_->Start(Fade::Status::FadeOut, 1.0f);
				useSkipStart_ = true;
			}
		}
	}

	AnimSkipFadeUpdate();
}

void GameScene::AnimSkipFadeUpdate() {
}

/*=============================================================
移動できる範囲.
=============================================================*/
void GameScene::CalculateFieldRange() {
	GameCamera* gameCamera = GameCamera::GetInstance();

	// 追従カメラに映る地面の範囲(横幅・奥行き)の2倍を移動できる範囲にする.
	const Vector2 cameraRange = gameCamera->CalculateViewRange(kFieldGroundY);
	fieldRange_ = { cameraRange.x * kFieldRangeRate,cameraRange.y * kFieldRangeRate };

	// カメラが範囲の外を映さないようにする(上下の端では kCameraOverflowZ の分だけ外を映す).
	gameCamera->SetFieldRange(fieldRange_, kFieldGroundY, kCameraOverflowZ);
	gameCamera->Update();
}

void GameScene::ClampPlayerInField() {
	Vector3& position = player_->GetTransform()->translate;

	const float halfX = (std::max)(fieldRange_.x * 0.5f - kFieldPlayerMargin, 0.0f);
	const float halfZ = (std::max)(fieldRange_.y * 0.5f - kFieldPlayerMargin, 0.0f);

	position.x = std::clamp(position.x, -halfX, halfX);
	position.z = std::clamp(position.z, -halfZ, halfZ);
}

void GameScene::DrawFieldRangeDebug() {
#ifdef _DEBUG
	Renderer* renderer = Renderer::GetInstance();

	// 地面に埋もれないように少し浮かせる.
	const float lineY = kFieldGroundY + 0.05f;
	const float halfX = fieldRange_.x * 0.5f;
	const float halfZ = fieldRange_.y * 0.5f;

	// 移動できる範囲(赤).
	const Vector4 fieldColor = { 1.0f,0.2f,0.2f,1.0f };
	const Vector3 leftFar = { -halfX,lineY,halfZ };
	const Vector3 rightFar = { halfX,lineY,halfZ };
	const Vector3 rightNear = { halfX,lineY,-halfZ };
	const Vector3 leftNear = { -halfX,lineY,-halfZ };
	renderer->DrawLine(leftFar, rightFar, fieldColor);
	renderer->DrawLine(rightFar, rightNear, fieldColor);
	renderer->DrawLine(rightNear, leftNear, fieldColor);
	renderer->DrawLine(leftNear, leftFar, fieldColor);

	// 中心の十字(範囲の中心がわかるように).
	renderer->DrawLine({ -halfX,lineY,0.0f }, { halfX,lineY,0.0f }, { 1.0f,0.2f,0.2f,0.4f });
	renderer->DrawLine({ 0.0f,lineY,-halfZ }, { 0.0f,lineY,halfZ }, { 1.0f,0.2f,0.2f,0.4f });

	// 今のカメラに映っている範囲(黄. 台形). 下端(手前)の左右と上下の端が赤い枠からはみ出さなければOK.
	// (上端(奥)の左右は赤い枠の外に出てもよい)
	GameCamera* gameCamera = GameCamera::GetInstance();
	const GameCamera::GroundViewArea viewArea = gameCamera->CalculateGroundViewArea(gameCamera->GetTransform().translate, kFieldGroundY);
	const Vector4 viewColor = { 1.0f,1.0f,0.2f,1.0f };
	const float viewY = lineY + 0.01f;
	const Vector3 viewFarLeft = { viewArea.farMinX,viewY,viewArea.maxZ };
	const Vector3 viewFarRight = { viewArea.farMaxX,viewY,viewArea.maxZ };
	const Vector3 viewNearRight = { viewArea.nearMaxX,viewY,viewArea.minZ };
	const Vector3 viewNearLeft = { viewArea.nearMinX,viewY,viewArea.minZ };
	renderer->DrawLine(viewFarLeft, viewFarRight, viewColor);
	renderer->DrawLine(viewFarRight, viewNearRight, viewColor);
	renderer->DrawLine(viewNearRight, viewNearLeft, viewColor);
	renderer->DrawLine(viewNearLeft, viewFarLeft, viewColor);
#endif // _DEBUG
}

/*=============================================================
ボス登場カットシーン.
=============================================================*/
void GameScene::StartBossBattle(BossType type) {
	SoundManager::GetInstance()->SoundStop("mus_battle");
	SoundManager::GetInstance()->SoundPlay("mus_phase1_intro", 1.0f, kBGMVolume, kBGM, false, "mus_phase1_intro");
	// ボスは暗転しきってから出す.
	pendingBossType_ = type;
	isBossSpawn_ = true;
	bossIntroPhase_ = BossIntroPhase::kFadeOut;

	fade_->SetColor({ 0.0f,0.0f,0.0f });
	fade_->Start(Fade::Status::FadeOut, kBossIntroFadeOutTime);
}

void GameScene::BossIntroUpdate() {
	GameCamera* gameCamera = GameCamera::GetInstance();

	// プレイヤー・敵・弾・当たり判定は更新しない(完全に止める).
	switch (bossIntroPhase_) {
	case BossIntroPhase::kFadeOut:
		// 暗転中. カメラは追従のまま.
		gameCamera->Update();
		fade_->Update();
		if (fade_->isFinished()) {
			// 真っ暗な間にボスを出して、カメラをカットシーンの最初の位置へ切り替える.
			SpawnBossAndSetupCutscene();
			ApplyCutsceneCamera();
			// 演出中は上下に黒帯を出す(暗転中に出すので切り替わりは見えない).
			ShowLetterbox();
			fade_->Start(Fade::Status::FadeIn, kBossIntroFadeInTime);
			bossIntroPhase_ = BossIntroPhase::kFadeIn;
		}
		break;

	case BossIntroPhase::kFadeIn:
		// 暗転が開けるまでカットシーンは最初のキーで止めておく.
		ApplyCutsceneCamera();
		fade_->Update();
		if (fade_->isFinished()) {
			if (bossCutscene_) {
				bossIntroPhase_ = BossIntroPhase::kCutscene;
			} else {
				// カットシーンが無いボスはここで戦闘開始.
				bossIntroPhase_ = BossIntroPhase::kNone;
				FinishBossIntro();
			}
		}
		break;

	case BossIntroPhase::kCutscene:
		// ボスの Transform とカメラの Transform はカットシーンが決める.
		// 戻り先にはプレイヤー追従カメラの Transform を渡す(プレイヤーは止まっているので動かない).
		bossCutscene_->Update(gameCamera->GetTransform());
		ApplyCutsceneCamera();
		fade_->Update();

		if (bossCutscene_->GetIsFinished()) {
			// 最後のフレームで追従カメラの位置に戻っているので、そのまま追従に切り替える.
			gameCamera->ClearOverrideTransform();
			bossCutscene_.reset();
			bossIntroPhase_ = BossIntroPhase::kNone;
			FinishBossIntro();
		}
		break;

	default:
		break;
	}

	// 背景の演出は動かす.
	worldFrameEmitter_->Update();
	worldBigFrameEmitter_->Update();

	Camera::GetInstance()->Update();
}

void GameScene::FinishBossIntro() {
	// 戦闘開始 : 黒帯だけを画面外へ送り、隠していたボスのUIを出す.
	HideLetterbox();
	if (introBoss_) {
		introBoss_->ShowUI();
		introBoss_ = nullptr;
	}
}

/*=============================================================
黒帯(演出中に上下に出す).
=============================================================*/
void GameScene::ShowLetterbox() {
	letterboxPhase_ = LetterboxPhase::kShown;
	letterboxTimer_ = 0.0f;
}

void GameScene::HideLetterbox() {
	if (letterboxPhase_ != LetterboxPhase::kShown) {
		return;
	}
	letterboxPhase_ = LetterboxPhase::kHiding;
	letterboxTimer_ = 0.0f;
}

void GameScene::LetterboxUpdate() {
	if (letterboxPhase_ != LetterboxPhase::kHiding) {
		return;
	}
	letterboxTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
	if (letterboxTimer_ >= kLetterboxHideTime) {
		letterboxTimer_ = 0.0f;
		letterboxPhase_ = LetterboxPhase::kHidden;
	}
}

void GameScene::DrawLetterbox() {
	if (letterboxPhase_ == LetterboxPhase::kHidden) {
		return;
	}
	// 画面外へ送る量(隠している途中だけEasingで増える).
	const float offset = (letterboxPhase_ == LetterboxPhase::kHiding) ?
		Easing(0.0f, kLetterboxHeight + 10.0f, letterboxTimer_, kLetterboxHideTime, EaseType::kEaseIn) : 0.0f;
	const float y = 360.0f - kLetterboxHeight * 0.5f + offset;

	// タイトルシーンと同じ黒帯.
	Renderer* renderer = Renderer::GetInstance();
	renderer->DrawSprite(Transform::GetInitialValue({ 1.0f,1.0f ,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,-y,0.0f }),
		Vector2(1280.0f, kLetterboxHeight), "white_template", { 0.0f,0.0f,0.0f,1.0f });
	renderer->DrawSprite(Transform::GetInitialValue({ 1.0f,1.0f ,1.0f }, { 0.0f,0.0f,0.0f }, { 0.0f,y,0.0f }),
		Vector2(1280.0f, kLetterboxHeight), "white_template", { 0.0f,0.0f,0.0f,1.0f });
}

void GameScene::SpawnBossAndSetupCutscene() {
	// 演出が始まる前に、プレイヤーを決まった位置へ移動させ、残っている弾と敵を消す.
	// (ボスを出す前に消すので、ボスは消えない. 高さはプレイヤーの通常の高さになる)
	player_->SetStartPosition(kBossIntroPlayerPosition);
	ProjectileManager::GetInstance()->ClearAll();
	EnemyManager::GetInstance()->ClearAllEnemies();

	IBoss* boss = EnemyManager::GetInstance()->SpawnBoss(kStageCenter, pendingBossType_);
	introBoss_ = boss;
	if (!boss) {
		return;
	}

	// ボスごとの専用カットシーンを作ってもらう(Start で最初のキーの状態になる).
	bossCutscene_ = boss->CreateCutscene();
	if (bossCutscene_) {
		// 追従カメラへ戻る間に、ボスの向きを正面({0,0,0})へなめらかに戻す.
		bossCutscene_->SetReturnBossRotate({ 0.0f,0.0f,0.0f });
		bossCutscene_->Start(boss->GetTransformPointer());
	}
}

void GameScene::ApplyCutsceneCamera() {
	GameCamera* gameCamera = GameCamera::GetInstance();
	if (bossCutscene_) {
		gameCamera->SetOverrideTransform(bossCutscene_->GetCameraTransform());
	} else if (bossDefeatCutscene_) {
		gameCamera->SetOverrideTransform(bossDefeatCutscene_->GetCameraTransform());
	}
	gameCamera->Update();
}

/*=============================================================
ボス撃破演出.
=============================================================*/
void GameScene::StartBossDefeat() {

	SoundManager::GetInstance()->SoundPause("mus_phase1_intro");
	SoundManager::GetInstance()->SoundPause("mus_phase1");
	// 登場と同じように、暗転しきってから撃破カットシーンを始める.
	bossDefeatPhase_ = BossDefeatPhase::kFadeOut;
	// ショップが開いていたら閉じる.
	UpgradeManager::GetInstance()->CloseImmediately();
	DeltaTime::GetInstance()->SetGameTimeSpeed(1.0f);

	fade_->SetColor({ 0.0f,0.0f,0.0f });
	fade_->Start(Fade::Status::FadeOut, kBossIntroFadeOutTime);
}

void GameScene::BossDefeatUpdate() {
	GameCamera* gameCamera = GameCamera::GetInstance();
	EnemyManager* enemyManager = EnemyManager::GetInstance();

	// プレイヤー・敵・弾・当たり判定は更新しない(完全に止める).
	switch (bossDefeatPhase_) {
	case BossDefeatPhase::kFadeOut:
		gameCamera->Update();
		fade_->Update();
		if (fade_->isFinished()) {
			// 真っ暗な間に残っている敵と弾を消し、カメラを撃破カットシーンの最初の位置へ切り替える.
			enemyManager->ClearAllEnemies();
			ProjectileManager::GetInstance()->ClearAll();

			IBoss* boss = enemyManager->GetDefeatedBoss();
			if (boss) {
				// 撃破演出はステージの中心で行う.
				boss->GetTransformPointer()->translate = kStageCenter;
				bossDefeatCutscene_ = boss->CreateDefeatCutscene();
				if (bossDefeatCutscene_) {
					bossDefeatCutscene_->Start(boss->GetTransformPointer());
				}
			}
			ApplyCutsceneCamera();
			// 演出中は上下に黒帯を出す(暗転中に出す. ゲームクリアの表示中もそのまま).
			ShowLetterbox();
			fade_->Start(Fade::Status::FadeIn, kBossIntroFadeInTime);
			bossDefeatPhase_ = BossDefeatPhase::kFadeIn;
		}
		break;

	case BossDefeatPhase::kFadeIn:
		ApplyCutsceneCamera();
		fade_->Update();
		if (fade_->isFinished()) {
			bossDefeatPhase_ = BossDefeatPhase::kCutscene;
		}
		break;

	case BossDefeatPhase::kCutscene:
		if (bossDefeatCutscene_) {
			bossDefeatCutscene_->Update(gameCamera->GetTransform());
			ApplyCutsceneCamera();
		}
		fade_->Update();

		if (!bossDefeatCutscene_ || bossDefeatCutscene_->GetIsFinished()) {
			// 演出が終わったらボスを消して、ゲームクリアを出す.
			// カメラは追従に戻さず、カットシーンの最後の位置のままにする(override はシーンの Initialize で解除される).
			bossDefeatCutscene_.reset();
			enemyManager->ClearDefeatedBoss();
			gameClearMenu_->ShowMenu(bossBattleTime_);
			bossDefeatPhase_ = BossDefeatPhase::kClear;
		}
		break;

	default:
		break;
	}

	// 背景の演出は動かす.
	worldFrameEmitter_->Update();
	worldBigFrameEmitter_->Update();

	Camera::GetInstance()->Update();
}

void GameScene::TutorialInitialize() {
	for (uint32_t i = 0; i < 7; i++) {

		ProjectileManager::GetInstance()->CreateTutorialObstacle({ (static_cast<float>(i) - 3.0f) * 2.0f,2.0f,-310.0f }, TutorialObstaclesType::kBullet);
	}
	for (uint32_t i = 0; i < 9; i++) {

		ProjectileManager::GetInstance()->CreateTutorialObstacle({ (static_cast<float>(i) - 4.0f),2.0f,-260.0f }, TutorialObstaclesType::kSpike);
	}

	for (uint32_t i = 0; i < 7; i++) {

		ProjectileManager::GetInstance()->CreateTutorialObstacle({ (static_cast<float>(i) - 3.0f) * 2.0f,2.0f,-140.0f }, TutorialObstaclesType::kBullet);
	}
	for (uint32_t i = 0; i < 9; i++) {

		ProjectileManager::GetInstance()->CreateTutorialObstacle({ (static_cast<float>(i) - 4.0f),2.0f,-90.0f }, TutorialObstaclesType::kSpike);
	}
}

void GameScene::TutorialUpdate() {
}

void GameScene::TutorialDraw() {
}
