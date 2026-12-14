#include "TutorialScene.h"
#include <algorithm>
#include "../ProjectileManager.h"
#include "../UpgradeManager.h"

TutorialScene::~TutorialScene() {
}

/*=============================================================
初期化.
=============================================================*/
void TutorialScene::Initialize() {
	SoundManager::GetInstance()->ResetBGM();

	DeltaTime::GetInstance()->SetGameTimeSpeed(1.0f);
	LightManager::GetInstance()->GetDirectionalLightData()->intensity = 1.0f;
	LightManager::GetInstance()->GetDirectionalLightData()->direction = { 0.0f,-1.0f,0.0f };
	LightManager::GetInstance()->GetDirectionalLightData()->color = { 0.5f,0.5f,1.0f,1.0f };
	ParticleManager::GetInstance()->ClearParticles();
	LightManager::GetInstance()->ClearLight();

	GameCamera::GetInstance()->Initialize();

	player_ = std::make_unique<Player>();
	player_->Initialize();
	player_->SetStartPosition(kPlayerStartPosition);
	// チュートリアル中はダメージを受けない.
	player_->SetIsImmune(true);
	Player::RegisterGlobalVariables();

	skydome_ = std::make_unique<Skydome>();
	skydome_->Initialize();

	ground_ = std::make_unique<Ground>();
	ground_->Initialize();

	ProjectileManager::GetInstance()->Initialize();

	// 強化レベル・所持財貨をリセット(GameScene開始時にもう一度リセットされる).
	UpgradeManager::GetInstance()->DataClear();
	EnemyManager::GetInstance()->Initialize();
	EnemyManager::GetInstance()->SetTargetTransform(player_->GetTransform());

	// カメラを固定し、カメラに映る範囲をプレイヤーの移動範囲にする.
	// (Player::InitializeでGameCameraがカメラを動かすので、その後で設定する)
	SetFixedCamera();
	Camera::GetInstance()->Update();
	CalculateMovableArea();

	fade_ = std::make_unique<Fade>();
	fade_->Initialize();
	fade_->SetColor({ 0.0f,0.0f,0.0f });
	fade_->Start(Fade::Status::FadeIn, 1.0f);

	pauseMenu_ = std::make_unique<PauseMenu>();
	pauseMenu_->Initialize();

	isShowFinishUI_ = false;
	finishUITimer_ = 0.0f;
	isSceneChanging_ = false;

	ChangeStep(TutorialStep::kMove);
}

/*=============================================================
更新.
=============================================================*/
void TutorialScene::Update() {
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
#endif // _DEBUG

	// ポーズ中はポーズメニューだけ動かす.
	if (pauseMenu_->GetIsActive()) {
		pauseMenu_->Update();
		fade_->Update();
		SetFixedCamera();
		Camera::GetInstance()->Update();
		return;
	}
	// START / P でポーズ(GameSceneへ移るフェード中は開かない).
	if (!isSceneChanging_) {
		InputManager* input = InputManager::GetInstance();
		if (input->TriggerPadButton(PadButtons::INPUT_START) || input->TriggerKey(DIK_P)) {
			pauseMenu_->ShowMenu();
			SetFixedCamera();
			Camera::GetInstance()->Update();
			return;
		}
	}

	EnemyManager::GetInstance()->Update();
	player_->Update();
	// カメラの外に出ないように押し戻す.
	ClampPlayerInArea();

	ProjectileManager::GetInstance()->Update();

	fade_->Update();

	// カメラは固定(GameCamera::Updateは呼ばない).
	SetFixedCamera();
	Camera::GetInstance()->Update();

	CheckAllCollisions();

	// チュートリアルの段階ごとの処理.
	stepTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
	if (isStepClear_) {
		StepClearUpdate();
	} else {
		switch (currentStep_) {
		case TutorialStep::kMove:        StepMoveUpdate();        break;
		case TutorialStep::kAttack:      StepAttackUpdate();      break;
		case TutorialStep::kGoldExplain: StepExplainUpdate();     break;
		case TutorialStep::kGraze:       StepGrazeUpdate();       break;
		case TutorialStep::kLevelPointExplain: StepExplainUpdate(); break;
		case TutorialStep::kAbsorb:      StepAbsorbUpdate();      break;
		case TutorialStep::kAbsorbExplain: StepExplainUpdate();   break;
		case TutorialStep::kShopOpen:    StepShopOpenUpdate();    break;
		case TutorialStep::kShopExplain: StepShopExplainUpdate(); break;
		case TutorialStep::kFinish:      StepFinishUpdate();      break;
		default: break;
		}
	}

	UpgradeManager::GetInstance()->Update();
}

/*=============================================================
描画.
=============================================================*/
void TutorialScene::Draw() {
	ground_->Draw();

	ProjectileManager::GetInstance()->Draw();

	player_->InspectorUpdate();
	player_->Draw();

	ParticleManager::GetInstance()->Draw();

	EnemyManager::GetInstance()->Draw();

	const bool isShopActive = UpgradeManager::GetInstance()->GetIsActive();

	// 課題と操作説明の枠(ショップを開いている間はショップと重なるので出さない).
	if (!isShopActive) {
		DrawStepUI();
	}

	// 右下の操作説明(ショップ・終了UIを出している間は出さない).
	if (!isShopActive && !isShowFinishUI_) {
		ControlGuide::Draw();
	}

	UpgradeManager::GetInstance()->Draw();

	// ショップより手前に出すUI(「クリア！」、ショップの閉じ方、終了UI).
	DrawStepClearUI();
	DrawFinishUI();

	fade_->Draw();
	pauseMenu_->Draw();
}

void TutorialScene::CheckAllCollisions() {
	CollisionManager::GetInstance()->CheckAllCollision();
}

/*=============================================================
段階の管理.
=============================================================*/
void TutorialScene::ChangeStep(TutorialStep step) {
	currentStep_ = step;
	isStepClear_ = false;
	stepClearTimer_ = 0.0f;
	stepTimer_ = 0.0f;

	// 新しい段階のUIが表示される.
	SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);

	switch (currentStep_) {
	case TutorialStep::kMove:        StepMoveInitialize();        break;
	case TutorialStep::kAttack:      StepAttackInitialize();      break;
	case TutorialStep::kGoldExplain: StepExplainInitialize();     break;
	case TutorialStep::kGraze:       StepGrazeInitialize();       break;
	case TutorialStep::kLevelPointExplain: StepExplainInitialize(); break;
	case TutorialStep::kAbsorb:      StepAbsorbInitialize();      break;
	case TutorialStep::kAbsorbExplain: StepExplainInitialize();   break;
	case TutorialStep::kShopOpen:    StepShopOpenInitialize();    break;
	case TutorialStep::kShopExplain: StepShopExplainInitialize(); break;
	case TutorialStep::kFinish:      StepFinishInitialize();      break;
	default: break;
	}
}

void TutorialScene::ClearStep() {
	if (isStepClear_) {
		return;
	}
	isStepClear_ = true;
	stepClearTimer_ = 0.0f;
	SoundManager::GetInstance()->SoundPlay("snd_shine", 1.0f, 1.0f, SoundType::kSoundEffect);
}

void TutorialScene::StepClearUpdate() {
	// ショップを開いている間はゲーム内の時間が止まるので、実時間で数える.
	stepClearTimer_ += DeltaTime::GetInstance()->GetDeltaTime();
	if (stepClearTimer_ < kStepClearWaitTime) {
		return;
	}

	// 次の段階へ.
	TutorialStep next = static_cast<TutorialStep>(static_cast<int>(currentStep_) + 1);
	if (next == TutorialStep::kCount) {
		return;
	}
	ChangeStep(next);
}

/*=============================================================
段階ごとの処理.
=============================================================*/

/// ------------------------------------------------------------
/// kMove : 「うごいてみよう！」
/// 移動のみ可能. kMoveClearDistance だけ移動したらクリア.
/// ------------------------------------------------------------
void TutorialScene::StepMoveInitialize() {
	player_->SetTutorialUsableMove(true);
	player_->SetTutorialUsableShot(false);
	player_->SetTutorialUsableShop(false);

	moveDistance_ = 0.0f;
	prePlayerPosition_ = player_->GetTransform()->translate;
}

void TutorialScene::StepMoveUpdate() {
	// 1フレームで動いた距離(XZ平面)を足していく.
	Vector3 position = player_->GetTransform()->translate;
	Vector3 move = position - prePlayerPosition_;
	move.y = 0.0f;
	moveDistance_ += move.Length();
	prePlayerPosition_ = position;

	if (moveDistance_ >= kMoveClearDistance) {
		ClearStep();
	}
}

/// ------------------------------------------------------------
/// kAttack : 「攻撃してみよう！」
/// ショット解禁. 攻撃も移動もしない敵を出し、倒したらクリア.
/// ------------------------------------------------------------
void TutorialScene::StepAttackInitialize() {
	player_->SetTutorialUsableMove(true);
	player_->SetTutorialUsableShot(true);
	player_->SetTutorialUsableShop(false);

	EnemyManager::GetInstance()->SpawnEnemy(kTargetEnemyPosition, EnemyType::kTutorialTarget);
}

void TutorialScene::StepAttackUpdate() {
	// 敵がいなくなったら(倒したら)クリア.
	if (EnemyManager::GetInstance()->GetEnemyCount() == 0) {
		ClearStep();
	}
}

/// ------------------------------------------------------------
/// kGoldExplain       : 「ゴールドを落とした！」     (kAttackの後)
/// kLevelPointExplain : 「レベルポイントをゲット！」 (kGrazeの後)
/// kAbsorbExplain     : 「吸収でEXP5倍！」         (kAbsorbの後)
/// 説明を出すだけの段階. kExplainInputDelay 秒たったら決定ボタンで次へ.
/// 説明の文章は GetStepTitle / GetStepHint で変更できる.
/// ------------------------------------------------------------
void TutorialScene::StepExplainInitialize() {
	// 説明中も動けるようにしておく(落ちたゴールドを拾えるように).
	// 決定ボタン(Space / A)でショップが開かないように、ショップは使えなくする.
	player_->SetTutorialUsableMove(true);
	player_->SetTutorialUsableShot(true);
	player_->SetTutorialUsableShop(false);
}

void TutorialScene::StepExplainUpdate() {
	if (stepTimer_ < kExplainInputDelay) {
		return;
	}

	// 決定ボタンで次の段階へ(説明なので「クリア！」は出さない).
	if (TriggerDecide()) {
		ChangeStep(static_cast<TutorialStep>(static_cast<int>(currentStep_) + 1));
	}
}

bool TutorialScene::IsExplainStep(TutorialStep step) const {
	return step == TutorialStep::kGoldExplain ||
		step == TutorialStep::kLevelPointExplain ||
		step == TutorialStep::kAbsorbExplain;
}

/// ------------------------------------------------------------
/// kGraze : 「弾にかすってみよう！」
/// 止まって弾を1発ずつ撃つ無敵の敵を出す.
/// プレイヤーの currentEXP_ が maxEXP_ 以上になったらクリアし、敵は自動で倒す.
/// ------------------------------------------------------------
void TutorialScene::StepGrazeInitialize() {
	player_->SetTutorialUsableMove(true);
	player_->SetTutorialUsableShot(true);
	player_->SetTutorialUsableShop(false);

	EnemyManager::GetInstance()->SpawnEnemy(kGrazeEnemyPosition, EnemyType::kTutorialGrazer);

	// Player側で currentEXP_ >= maxEXP_ になった回数を覚えておく.
	// (currentEXP_ は maxEXP_ に達したフレームで0に戻るため、回数の増加で判定する)
	startLevelUpCount_ = player_->GetLevelUpCount();

	// ここに「かすり」の解説文を出す処理を追加できる.
	// 例 : 解説用のフラグ・タイマーをこの関数で初期化し、
	//      DrawStepUI() の中で kGraze の時だけ解説のダイアログを描画する.
}

void TutorialScene::StepGrazeUpdate() {
	// ここに「かすり」の解説の進行(ページ送りなど)を追加できる.
	// 解説を読み終えるまでクリアさせたくない場合は、下の判定の前で return する.

	// currentEXP_ が maxEXP_ 以上になったらクリア.
	if (player_->GetLevelUpCount() > startLevelUpCount_) {
		// 無敵の敵はここで自動的に倒す(ゴールドは落とす).
		EnemyManager::GetInstance()->KillAllEnemies(true);
		ClearStep();
	}
}

/// ------------------------------------------------------------
/// kAbsorb : 「弾を吸収してみよう！」
/// 通常より遅い弾を撃つ無敵の敵を出す.
/// 弾にかすり続けると弾のHPが減り、0になると弾を吸収できる(Bullet::OnCollision).
/// 弾を kAbsorbClearCount 発吸収したらクリアし、敵は自動で倒す.
/// ------------------------------------------------------------
void TutorialScene::StepAbsorbInitialize() {
	player_->SetTutorialUsableMove(true);
	player_->SetTutorialUsableShot(true);
	player_->SetTutorialUsableShop(false);

	// kGrazeで撃たれた速い弾が残っていると練習しづらいので消す.
	ProjectileManager::GetInstance()->ClearAll();

	EnemyManager::GetInstance()->SpawnEnemy(kAbsorbEnemyPosition, EnemyType::kTutorialSlowGrazer);

	startAbsorbedBulletCount_ = ProjectileManager::GetInstance()->GetAbsorbedBulletCount();

	// ここに「吸収」の解説文を出す処理を追加できる.
	// 例 : 解説用のフラグ・タイマーをこの関数で初期化し、
	//      DrawStepUI() の中で kAbsorb の時だけ解説のダイアログを描画する.
}

void TutorialScene::StepAbsorbUpdate() {
	// ここに「吸収」の解説の進行(ページ送りなど)を追加できる.
	// 解説を読み終えるまでクリアさせたくない場合は、下の判定の前で return する.

	const uint32_t absorbedCount = ProjectileManager::GetInstance()->GetAbsorbedBulletCount() - startAbsorbedBulletCount_;
	if (absorbedCount >= kAbsorbClearCount) {
		// 無敵の敵はここで自動的に倒す(ゴールドは落とす).
		EnemyManager::GetInstance()->KillAllEnemies(true);
		ClearStep();
	}
}

/// ------------------------------------------------------------
/// kShopOpen : 「ショップを開いてみよう！」
/// ショップ(UpgradeManager)が開いたらクリア.
/// ------------------------------------------------------------
void TutorialScene::StepShopOpenInitialize() {
	player_->SetTutorialUsableMove(true);
	player_->SetTutorialUsableShot(true);
	player_->SetTutorialUsableShop(true);
}

void TutorialScene::StepShopOpenUpdate() {
	if (UpgradeManager::GetInstance()->GetIsActive()) {
		ClearStep();
	}
}

/// ------------------------------------------------------------
/// kShopExplain : ショップの説明.
/// 今は特に処理なく、すぐ次の段階(kFinish)へ進む.
/// ------------------------------------------------------------
void TutorialScene::StepShopExplainInitialize() {
	// ここにショップの解説文を出す処理を追加できる.
	// 例 : 解説のページ番号をここで0にし、
	//      StepShopExplainUpdate() で決定ボタンが押されるたびにページを進め、
	//      DrawStepUI() の中で kShopExplain の時だけ解説のダイアログを描画する.
	//      (ショップを開いている間はゲーム内の時間が止まるので、タイマーは実時間(GetDeltaTime)を使う)
}

void TutorialScene::StepShopExplainUpdate() {
	// ここにショップの解説の進行(ページ送りなど)を追加できる.
	// 解説を読み終えるまで次へ進ませたくない場合は、ここで return する.

	// 今は処理なしで次へ.
	ChangeStep(TutorialStep::kFinish);
}

/// ------------------------------------------------------------
/// kFinish : チュートリアル終了.
/// ショップを閉じたら終了UIを表示し、決定ボタンでGameSceneへ移行する.
/// ------------------------------------------------------------
void TutorialScene::StepFinishInitialize() {
	// 決定ボタン(Space / A)でショップが開かないようにする.
	player_->SetTutorialUsableShot(false);
	player_->SetTutorialUsableShop(false);

	isShowFinishUI_ = false;
	finishUITimer_ = 0.0f;
	isSceneChanging_ = false;
}

void TutorialScene::StepFinishUpdate() {
	// GameSceneへのフェード中.
	if (isSceneChanging_) {
		if (fade_->isFinished()) {
			SceneManager::GetInstance()->ChengeScene(SceneName::kGameScene);
		}
		return;
	}

	// ショップが開いている間は終了UIを出さない(閉じるのを待つ).
	if (UpgradeManager::GetInstance()->GetIsActive()) {
		return;
	}

	if (!isShowFinishUI_) {
		isShowFinishUI_ = true;
		finishUITimer_ = 0.0f;
		// 終了UIの表示.
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		return;
	}

	finishUITimer_ += DeltaTime::GetInstance()->GetDeltaTime();
	if (finishUITimer_ < kFinishInputDelay) {
		return;
	}

	// 決定ボタンでGameSceneへ.
	if (TriggerDecide()) {
		SoundManager::GetInstance()->SoundPlay("snd_select", 1.0f, 1.0f, SoundType::kSoundEffect);
		InputManager::GetInstance()->SetVibration(0.1f, 0.1f, 0.5f);
		player_->SetTutorialUsableMove(false);
		fade_->SetColor({ 0.0f,0.0f,0.0f });
		fade_->Start(Fade::Status::FadeOut, 1.0f);
		isSceneChanging_ = true;
	}
}

/*=============================================================
カメラ・移動範囲.
=============================================================*/
void TutorialScene::SetFixedCamera() {
	Camera::GetInstance()->SetPosition(kCameraPosition);
	Camera::GetInstance()->SetRotate(kCameraRotate);
}

void TutorialScene::CalculateMovableArea() {
	Camera* camera = Camera::GetInstance();
	const Vector2 halfSize = camera->GetWindowSize() * 0.5f;
	const float posY = player_->GetTransform()->translate.y;

	// 画面の四隅から地面(プレイヤーの高さ)に向けた視線の交点を求める.
	// UI座標は画面の中心が(0,0)、下が+Y なので、上端(奥) = -Y、下端(手前) = +Y.
	const Vector3 farLeft = camera->UIToWorld({ -halfSize.x,-halfSize.y }, posY);
	const Vector3 farRight = camera->UIToWorld({ halfSize.x,-halfSize.y }, posY);
	const Vector3 nearLeft = camera->UIToWorld({ -halfSize.x,halfSize.y }, posY);
	const Vector3 nearRight = camera->UIToWorld({ halfSize.x,halfSize.y }, posY);

	areaFarZ_ = (farLeft.z + farRight.z) * 0.5f - kAreaMargin;
	areaNearZ_ = (nearLeft.z + nearRight.z) * 0.5f + kAreaMargin;
	areaFarHalfWidth_ = (std::max)((farRight.x - farLeft.x) * 0.5f - kAreaMargin, 0.0f);
	areaNearHalfWidth_ = (std::max)((nearRight.x - nearLeft.x) * 0.5f - kAreaMargin, 0.0f);
}

void TutorialScene::ClampPlayerInArea() {
	Vector3& position = player_->GetTransform()->translate;

	// 奥行き.
	position.z = std::clamp(position.z, areaNearZ_, areaFarZ_);

	// 横(奥行きに合わせて台形の幅を補間する).
	float t = 0.0f;
	if (areaFarZ_ > areaNearZ_) {
		t = (position.z - areaNearZ_) / (areaFarZ_ - areaNearZ_);
	}
	const float halfWidth = areaNearHalfWidth_ + (areaFarHalfWidth_ - areaNearHalfWidth_) * t;
	position.x = std::clamp(position.x, -halfWidth, halfWidth);
}

/*=============================================================
UI.
=============================================================*/
std::string TutorialScene::GetStepTitle(TutorialStep step) const {
	switch (step) {
	case TutorialStep::kMove:        return "うごいてみよう！";
	case TutorialStep::kAttack:      return "攻撃してみよう！";
	case TutorialStep::kGoldExplain: return "ゴールドを落とした！";
	case TutorialStep::kGraze:       return "弾にかすってみよう！";
	case TutorialStep::kLevelPointExplain: return "レベルポイントをゲット！";
	case TutorialStep::kAbsorb:      return "弾を吸収してみよう！";
	case TutorialStep::kAbsorbExplain: return "吸収でEXP5倍！";
	case TutorialStep::kShopOpen:    return "ショップを開いてみよう！";
	case TutorialStep::kShopExplain: return "";
	case TutorialStep::kFinish:      return "";
	default:                         return "";
	}
}

std::string TutorialScene::GetStepHint(TutorialStep step) const {
	const bool isPad = InputManager::GetInstance()->IsGamePadConnect();
	switch (step) {
	case TutorialStep::kMove:
		return isPad ? "Lスティックで移動" : "WASDで移動";
	case TutorialStep::kAttack:
		return isPad ? "Rスティックでねらって ZRでショット" : "マウスでねらって 左クリックでショット";
	// 説明の段階は複数行で書ける(最後の行に「〜で次へ」を自動で付ける. DrawStepUI).
	case TutorialStep::kGoldExplain:
		return "敵を倒すとゴールドを落とす\nゴールドを拾うとショップで強化に使える";
	case TutorialStep::kLevelPointExplain:
		return "かすって左下の緑のゲージがたまると\nレベルポイントがもらえる";
	case TutorialStep::kAbsorbExplain:
		return "弾を吸収すると\nふつうにかするより5倍のEXPがもらえる";
	case TutorialStep::kGraze:
		return isPad ? "Lスティックで弾の近くを通るとEXPがたまる" : "WASDで弾の近くを通るとEXPがたまる";
	case TutorialStep::kAbsorb:
		return "弾の近くにい続けると弾を吸収できる";
	case TutorialStep::kShopOpen:
		return isPad ? "Aボタンでショップを開く" : "Spaceキーでショップを開く";
	default:
		return "";
	}
}

void TutorialScene::DrawStepUI() {
	const std::string title = GetStepTitle(currentStep_);
	if (title.empty()) {
		return;
	}

	DialogBoxManager* dialog = DialogBoxManager::GetInstance();
	dialog->SetTextAlign(TextAlign::kCenter);
	dialog->SetTextVerticalAlign(TextVerticalAlign::kMiddle);

	// 課題.
	dialog->SetFontSize(titleFontSize_);
	dialog->DrawDialogBox(titleBoxPosition_, titleBoxSize_, title, { 1.0f,1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f,1.0f });

	// 操作説明.
	const std::string hint = GetStepHint(currentStep_);
	if (IsExplainStep(currentStep_)) {
		// 説明の段階 : 複数行の説明と、次へ進む操作を出す.
		const bool isPad = InputManager::GetInstance()->IsGamePadConnect();
		std::string text = hint + "\n";
		// 決定を受け付けるまでは「次へ」を出さない.
		if (stepTimer_ >= kExplainInputDelay) {
			text += isPad ? "Aボタンで次へ" : "Spaceキーで次へ";
		}
		dialog->SetFontSize(hintFontSize_);
		dialog->DrawDialogBox(hintBoxPosition_, explainBoxSize_, text, 4.0f, { 1.0f,1.0f,0.6f,1.0f }, { 0.0f,0.0f,0.0f,1.0f });
	} else if (!hint.empty()) {
		dialog->SetFontSize(hintFontSize_);
		dialog->DrawDialogBox(hintBoxPosition_, hintBoxSize_, hint, { 1.0f,1.0f,0.6f,1.0f }, { 0.0f,0.0f,0.0f,1.0f });
	}

	// ここに各段階の解説文(ダイアログなど)の描画を追加できる.
	// 例 : if (currentStep_ == TutorialStep::kGraze) { dialog->DrawDialogBox(...); }
}

void TutorialScene::DrawStepClearUI() {
	if (!isStepClear_) {
		return;
	}
	// ショップの上に重なっても読めるように黒い縁を付ける.
	TextOutline outline;
	outline.thickness = 4.0f;
	FontManager::GetInstance()->DrawStringWithOutline("main", std::string("クリア！"), clearTextPosition_, clearFontSize_,
		outline, { 1.0f,1.0f,0.0f,1.0f }, TextAlign::kCenter, TextVerticalAlign::kMiddle);
}

void TutorialScene::DrawFinishUI() {
	if (currentStep_ != TutorialStep::kFinish) {
		return;
	}

	const bool isPad = InputManager::GetInstance()->IsGamePadConnect();

	DialogBoxManager* dialog = DialogBoxManager::GetInstance();
	dialog->SetTextAlign(TextAlign::kCenter);
	dialog->SetTextVerticalAlign(TextVerticalAlign::kMiddle);

	// ショップを閉じるまでは閉じ方を画面下に出す(ショップの上に枠付きで重ねる).
	if (!isShowFinishUI_) {
		if (UpgradeManager::GetInstance()->GetIsActive()) {
			dialog->SetFontSize(hintFontSize_);
			dialog->DrawDialogBox(closeShopBoxPosition_, closeShopBoxSize_,
				std::string(isPad ? "Bボタンでショップを閉じる" : "Escキーでショップを閉じる"),
				{ 1.0f,1.0f,0.6f,1.0f }, { 0.0f,0.0f,0.0f,1.0f });
		}
		return;
	}

	dialog->SetFontSize(finishFontSize_);

	std::string text = "チュートリアル終了！\n\n";
	text += isPad ? "Aボタンでゲームスタート" : "Spaceキーでゲームスタート";
	dialog->DrawDialogBox(finishBoxPosition_, finishBoxSize_, text, 16.0f, { 1.0f,1.0f,1.0f,1.0f }, { 0.0f,0.0f,0.0f,1.0f });
}

bool TutorialScene::TriggerDecide() const {
	InputManager* input = InputManager::GetInstance();
	return input->TriggerKey(DIK_SPACE) || input->TriggerKey(DIK_RETURN) || input->TriggerKey(DIK_Z) ||
		input->TriggerPadButton(PadButtons::INPUT_A);
}
