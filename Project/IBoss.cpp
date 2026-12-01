#include "IBoss.h"

void IBoss::TemplateBossInitialize(){
	TemplateInitialize();
	maxHP_ = 2000.0f;
	currentHP_ = maxHP_;
	hpGauge_ = std::make_unique<HPGauge>();
	hpGauge_->Initialize(&currentHP_, maxHP_, { 800.0f,50.0f });
	hpGauge_->SetPosition({ 0.0f,-300.0f });
	transform_.scale = { 3.0f,3.0f,3.0f };
}

void IBoss::AttackInitialize() {
	if (isPlayAttack_ || !attackRequest_) {
		return;
	}

	isPlayAttack_ = true;
	currentAttackTimer_ = 0.0f; // 攻撃のタイマー.
	kMaxAttackTimer = 0.0f; // 攻撃のタイマー最大値.
	currentAttackPhase = 0; // 攻撃のフェーズ.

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