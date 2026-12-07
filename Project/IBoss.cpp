#include "IBoss.h"
#include "BossDefeatCutscene.h"
#include <algorithm>
#include <cmath>
#include <format>

std::unique_ptr<IBossCutscene> IBoss::CreateDefeatCutscene() {
	return std::make_unique<BossDefeatCutscene>();
}

void IBoss::TemplateBossInitialize(){
	TemplateInitialize();
	maxHP_ = 30000.0f;
	currentHP_ = maxHP_;
	hpGauge_ = std::make_unique<HPGauge>();
	hpGauge_->Initialize(&currentHP_, maxHP_, { 800.0f,50.0f });
	hpGauge_->SetPosition({ 0.0f,-300.0f });

	// 発狂タイマー(HPゲージのすぐ下に細いゲージで出す).
	rageTimer_ = kRageTimeMax;
	isRage_ = false;
	rageGauge_ = std::make_unique<HPGauge>();
	rageGauge_->Initialize(&rageTimer_, kRageTimeMax, { 800.0f,12.0f });
	rageGauge_->SetPosition({ 0.0f,kRageGaugeY });
	rageGauge_->SetColor({ 1.0f,0.3f,0.8f });
	rageGauge_->SetBackColor({ 0.0f,0.0f,0.0f });

	// UIは登場演出が終わるまで隠しておく(GameSceneがShowUIを呼ぶ).
	uiState_ = UIState::kHidden;
	uiAppearTimer_ = 0.0f;
	transform_.scale = { 1.0f,1.0f,1.0f };
	colliderRadius_ = 3.0f;
	preAttack_ = std::nullopt;
	attackRequest_ = std::nullopt;

	isBoss_ = true;

}

void IBoss::AttackInitialize() {
	if (isPlayAttack_ || !attackRequest_) {
		return;
	}

	isPlayAttack_ = true;
	currentAttackTimer_ = 0.0f; // 攻撃のタイマー.
	kMaxAttackTimer = 0.0f; // 攻撃のタイマー最大値.
	currentAttackPhase = 0; // 攻撃のフェーズ.
	currentAttack_ = attackRequest_.value();

	CallAttackInitialize(currentAttack_);
}

void IBoss::AttackUpdate() {
	if (!isPlayAttack_) {
		return;
	}

	CallAttackUpdate(currentAttack_);

	currentAttackTimer_ += DeltaTime::GetInstance()->GetGameTime(); //deltaTime_ * difficultyMagnificationTime * dopamineSpeed_;
}

void IBoss::AttackFinished() {
	isPlayAttack_ = false;
	isColliderActive_ = true;
	preAttack_ = attackRequest_;
	attackRequest_ = std::nullopt;
	currentAttackTimer_ = 0.0f; // 攻撃のタイマー.
	kMaxAttackTimer = 0.0f; // 攻撃のタイマー最大値.
	currentAttackPhase = 0; // 攻撃のフェーズ.
}

void IBoss::NextAttackPhase(float timerMax) {
	currentAttackTimer_ = 0;
	kMaxAttackTimer = timerMax;
	currentAttackPhase++;
}

void IBoss::RandomAttackSelect(uint32_t useAttackMax){
	if (isPlayAttack_) {
		return;
	}
	if (useAttackMax <= 0) {
		return;
	}

	if (useAttackMax == 1) {
		attackRequest_ = Attacks::kAttack1; 
		return;
	}

	while (true){
		attackRequest_ = static_cast<Attacks>(Random::GetInstance()->RandomFloat(0.0f, static_cast<float>(useAttackMax)));

		if (attackRequest_ != preAttack_) {
			break;
		}
	}
}

void IBoss::RageTimerUpdate() {
	if (isRage_) {
		return;
	}
	rageTimer_ -= DeltaTime::GetInstance()->GetGameTime();
	if (rageTimer_ <= 0.0f) {
		rageTimer_ = 0.0f;
		// 発狂タイマーが0になった.
		isRage_ = true;
	}
}

void IBoss::ShowUI() {
	if (uiState_ != UIState::kHidden) {
		return;
	}
	uiState_ = UIState::kAppearing;
	uiAppearTimer_ = 0.0f;
}

void IBoss::UIAppearUpdate() {
	if (uiState_ != UIState::kAppearing) {
		return;
	}
	uiAppearTimer_ += DeltaTime::GetInstance()->GetGameTime();
	if (uiAppearTimer_ >= kUIAppearTime) {
		uiAppearTimer_ = kUIAppearTime;
		uiState_ = UIState::kShown;
	}
}

void IBoss::DrawGauges() {
	// 撃破された後・演出中(ShowUIを呼ぶ前)は出さない.
	if (!isActive_ || uiState_ == UIState::kHidden) {
		return;
	}

	// 出てくる時はX軸のscaleを0→1にEasingする(文字は横だけ縮められないので透明度で合わせる).
	const float t = (uiState_ == UIState::kShown) ? 1.0f :
		Easing(0.0f, 1.0f, uiAppearTimer_, kUIAppearTime, EaseType::kEaseOutBack);
	const float scaleX = (std::max)(t, 0.0f);
	const float alpha = std::clamp(t, 0.0f, 1.0f);

	hpGauge_->SetScale({ scaleX,1.0f });
	hpGauge_->Draw();

	// 発狂タイマー : upgradeTimerと同じく、ゲージの下に枠線付きの文字で残り時間を出す.
	rageGauge_->SetScale({ scaleX,1.0f });
	rageGauge_->Draw();
	const std::string text = isRage_ ?
		std::string("強力な攻撃中！") :
		std::format("強力な攻撃まで {}秒", static_cast<int>(std::ceil(rageTimer_)));
	TextOutline outline;
	outline.thickness = kRageTextOutlineThickness;
	outline.color = { 0.0f,0.0f,0.0f,alpha };
	FontManager::GetInstance()->DrawStringWithOutline("main", text, { 0.0f,kRageTextY }, 26.0f, outline,
		{ 1.0f,0.6f,0.9f,alpha }, TextAlign::kCenter, TextVerticalAlign::kMiddle);
}

bool IBoss::WaitTimerFinish(){
	if (isPlayAttack_) {
		return false; 
	}
	waitTimer_ += DeltaTime::GetInstance()->GetGameTime();
	if (waitTimer_ >= waitTimeMax_) {
		waitTimer_ = 0.0f;
		return true;
	}
	return false;
}
