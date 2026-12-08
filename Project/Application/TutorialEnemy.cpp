#include "TutorialEnemy.h"

/*=============================================================
TutorialTargetEnemy (攻撃練習用 : 攻撃も移動もしない).
=============================================================*/
void TutorialTargetEnemy::Initialize() {
	TemplateInitialize();
	transform_.translate.y = 1.0f;
	maxHP_ = kMaxHP;
	currentHP_ = maxHP_;
}

void TutorialTargetEnemy::Update() {
	// プレイヤーの方を向くだけ(移動・攻撃はしない).
	if (targetTransform_) {
		DirectionFollow();
	}
	GrazeTimerUpdate();
}

void TutorialTargetEnemy::Draw() {
	Renderer::GetInstance()->DrawModel(transform_, "graze_enemy", { 0.5f, 1.0f, 0.5f, 1.0f }, false);
}

/*=============================================================
TutorialGrazeEnemy (かすり練習用 : 止まって撃つ、無敵).
=============================================================*/
void TutorialGrazeEnemy::Initialize() {
	TemplateInitialize();
	transform_.translate.y = 1.0f;
	baseShotTimerMax_ = kShotIntervalTime;
	baseShotTimer_ = baseShotTimerMax_;
	baseDiffusionAmount_ = kDiffusionAmount;
	baseDiffusionRange_ = kDiffusionRange;
	baseBulletSpeed_ = kBulletSpeed;
}

void TutorialGrazeEnemy::Update() {
	if (!targetTransform_) {
		return;
	}
	// 移動はせず、プレイヤーの方を向いて弾を撃つ.
	DirectionFollow();
	GrazeTimerUpdate();
	ShotUpdate();
}

void TutorialGrazeEnemy::Draw() {
	Renderer::GetInstance()->DrawModel(transform_, "graze_enemy", { 1.0f, 0.8f, 0.3f, 1.0f }, false);
}

void TutorialGrazeEnemy::OnCollision(Collider* other) {
	// プレイヤーの弾は当たったら消す(ダメージは受けない).
	if (other->GetCollisionAttribute() == CollisionManager::GetInstance()->GetCollisionAttribute(kCollisionPlayerAttack)) {
		other->SetActive(false);
	}
}
