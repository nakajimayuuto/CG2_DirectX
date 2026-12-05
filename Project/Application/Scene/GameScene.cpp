#include "GameScene.h"
#include <algorithm>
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
	LightManager::GetInstance()->GetDirectionalLightData()->color = { 1.0f,1.0f,1.0f,1.0f };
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
	//gGamePhase = GamePhase::kBossLastJarona;

	isBossDeath_ = false;

	MapChipManager::GetInstance()->Initialize();

	// 強化レベル・所持財貨をリセット.
	UpgradeManager::GetInstance()->DataClear();
	EnemyManager::GetInstance()->Initialize();
	EnemyManager::GetInstance()->SetTargetTransform(player_->GetTransform());
	EnemyManager::GetInstance()->SetFieldRange(fieldRange_);

	upgradeTimer_ = kUpgradeTimeMax;
	isBossSpawn_ = false;
	timerGauge_ = std::make_unique<HPGauge>();
	timerGauge_->Initialize(&upgradeTimer_, kUpgradeTimeMax, { 1000.0f,20.0f });
	timerGauge_->SetPosition({ 0.0f,-320.0f });
	timerGauge_->SetColor({ 1.0f,0.3f,0.3f });
	timerGauge_->SetBackColor({ 0.0f,0.0f,0.0f });
}

void GameScene::Update() {
	DifficultyManager::GetInstance()->Update();
	CollisionManager::GetInstance()->ClearColliderList();
	Player::ApplyGlobalVariables();

	skydome_->Update();
#ifdef _DEBUG

	if (InputManager::GetInstance()->TriggerKey(DIK_R)) {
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
		EnemyManager::GetInstance()->SpawnEnemy({ 0.0f,0.0f,0.0f }, EnemyType::kShotEnemy);
	}
	if (InputManager::GetInstance()->TriggerKey(DIK_F8)) {
		EnemyManager::GetInstance()->SpawnBoss({ 0.0f,0.0f,0.0f }, BossType::kGrazer);
		isBossSpawn_ = true;
		//ProjectileManager::GetInstance()->CreateBullet(Transform::GetInitialValue(), {0.0f,0.0f,0.0f},BulletType::kExplode,kCollisionEnemyAttack,10.0f,0.5f);
	}
	if (InputManager::GetInstance()->TriggerKey(DIK_F9)) {
		upgradeTimer_ = 10.0f;
		//ProjectileManager::GetInstance()->CreateBullet(Transform::GetInitialValue(), {0.0f,0.0f,0.0f},BulletType::kExplode,kCollisionEnemyAttack,10.0f,0.5f);
	}
#endif // _DEBUG

	ImGui::Begin("directionalLightBug");

	DirectionalLightData* dData = LightManager::GetInstance()->GetDirectionalLightData();

	ImGui::Text("c%f,%f,%f,%f", dData->color.x, dData->color.y, dData->color.z, dData->color.w);
	ImGui::Text("d%f,%f,%f", dData->direction.x, dData->direction.y, dData->direction.z);
	ImGui::Text("i%f", dData->intensity);

	ImGui::End();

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
			if (!gameOverMenu_->GetIsActive()) {
				if (InputManager::GetInstance()->TriggerPadButton(INPUT_START) || InputManager::GetInstance()->TriggerKey(DIK_P)) {
					pauseMenu_->ShowMenu();
				}

			}
		}
	}

	upgradeTimer_ -= DeltaTime::GetInstance()->GetGameTime();
	if (!isBossSpawn_) {
		if (upgradeTimer_ <= 0.0f) {
			EnemyManager::GetInstance()->SpawnBoss({ 0.0f,0.0f,0.0f }, BossType::kGrazer);
			isBossSpawn_ = true;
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

			//SoundManager::GetInstance()->SoundPause("mus_phase1_intro");
			//SoundManager::GetInstance()->SoundPause("mus_phase1");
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
	player_->Draw();

	TutorialDraw();


	//if (gGamePhase != GamePhase::kTutorial && gGamePhase != GamePhase::kBossLastJarona && gGamePhase != GamePhase::kGameClearStage && gGamePhase != GamePhase::kBossLastJaronaAnim) {

	ParticleManager::GetInstance()->Draw();

	EnemyManager::GetInstance()->Draw();

	DrawFieldRangeDebug();
	//renderer->DrawSprite(Transform::GetInitialValue({ 1.0f,1.0f ,1.0f }, { 0.0f,0.0f,0.0f }, { 500.0f,200.0f,0.0f }), "play_guid", { 1.0f,1.0f,1.0f,1.0f });




	//renderer->DrawSprite(Transform::GetInitialValue({ 1.0f,1.0f ,1.0f }, { 0.0f,0.0f,0.0f }, { 265.0f,300.0f,0.0f }), "pause_to_hamburger", { 1.0f,1.0f,1.0f,1.0f });


	if (player_->GetIsDeath()) {
		if (!DeltaTime::GetInstance()->GetIsHitStop()) {
			renderer->DrawSprite(Transform::GetInitialValue(Easing({ 100.0f,100.0f,100.0f }, { 1.0f,1.0f,1.0f }, gameoverTimer_, gameoverTimerMax_, EaseType::kEaseOut), { 0.0f,0.0f,0.0f }, { 0.0f,0.0f,0.0f }), "gameover", { 1.0f,1.0f,1.0f,Easing(0.0f,1.0f, gameoverTimer_, gameoverTimerMax_, EaseType::kEaseOut) });
		}
	}

	UpgradeManager::GetInstance()->Draw();
	timerGauge_->Draw();
	fade_->Draw();
	pauseMenu_->Draw();
	gameOverMenu_->Draw();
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

	// カメラが範囲の外を映さないようにする.
	gameCamera->SetFieldRange(fieldRange_, kFieldGroundY);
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
