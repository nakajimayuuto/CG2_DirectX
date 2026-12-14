#include "IEnemy.h"
#include "ProjectileManager.h"
#include "UpgradeManager.h"
#include "EnemyManager.h"

void IEnemy::OnCollision(Collider* other) {
	if (other->GetCollisionAttribute() == CollisionManager::GetInstance()->GetCollisionAttribute(kCollisionPlayer)) {
		return;
	}
	float currentDamage;
	if (other->GetCollisionAttribute() == CollisionManager::GetInstance()->GetCollisionAttribute(kCollisionPlayerGraze)) {
		if (UpgradeManager::GetInstance()->GetLevel(UpgradeName::kGrazeAbsorption)) {
			if (damageCoolTimer_ > 0.0f) {
				return;
			}

			uint32_t exp = other->GetDamageType();
			exp += static_cast<uint32_t>(damage_);
			other->SetDamageType(exp);
			currentDamage = other->GetDamage() * UpgradeManager::GetInstance()->GetRate(UpgradeName::kPlayerGrazeDamage);
			damageCoolTimer_ = damageCoolTimeMax_;
		} else {
			return;
		}
	} else {

		UpgradeManager* upgrade = UpgradeManager::GetInstance();
		currentDamage =
			other->GetDamage() *
			upgrade->GetRate(UpgradeName::kPlayerDamageScale);

		other->SetActive(false);
	}
	currentHP_ -= currentDamage;
	SoundManager::GetInstance()->SoundPlay("snd_boss_damage", 1.0f, 1.0f, kSoundEffect);
	Transform damageTransform = transform_;
	damageTransform.translate += Random::GetInstance()->RandomVector3(-Vector3(colliderSize_.x / 2.0f, 0.5f, colliderSize_.z / 2.0f), Vector3(colliderSize_.x / 2.0f, 0.5f, colliderSize_.z / 2.0f));
	damageTransform.translate.y += 1.5f;
	ParticleManager::GetInstance()->SpawnNumbers(currentDamage, damageTransform, { 0.5f,0.5f,1.0f });

	uint32_t goldAmount = 10;

	if (currentHP_ <= 0.0f) {
		isActive_ = false;
		//for (uint32_t i = 0; i < goldAmount; i++) {
		EnemyManager::GetInstance()->SpawnGold(transform_.GetWorldPosition() + (Random::GetInstance()->RandomCircleVector3({ 100.0f,0.0f,100.0f }) / 100.0f));
		//}

		for (uint32_t i = 0; i < 30; i++) {
			ParticleManager::GetInstance()->SpawnParticles("death_cross", transform_.GetWorldPosition());
		}

		if (UpgradeManager::GetInstance()->GetLevel(UpgradeName::kHPAbsorption) != 0) {
			UpgradeManager::GetInstance()->AddPlayerHeal(
				(UpgradeManager::GetInstance()->GetRate(UpgradeName::kHPAbsorption) - 1.0f)
				* maxHP_);
			//* UpgradeManager::GetInstance()->GetRate(UpgradeName::kHealIncreesed));
		}
	}
}

void IEnemy::Kill(bool isDropGold) {
	if (!isActive_) {
		return;
	}
	isActive_ = false;
	if (isDropGold) {
		EnemyManager::GetInstance()->SpawnGold(transform_.GetWorldPosition() + (Random::GetInstance()->RandomCircleVector3({ 100.0f,0.0f,100.0f }) / 100.0f));
	}
	for (uint32_t i = 0; i < 30; i++) {
		ParticleManager::GetInstance()->SpawnParticles("death_cross", transform_.GetWorldPosition());
	}
}

void IEnemy::ApproachUpdate() {
	isStandBy_ = false;
	isMoveForward = true;
	if (currentSpeed_ >= baseMaxSpeed_) {
		currentSpeed_ = baseMaxSpeed_;
	} else {
		currentSpeed_ += baseMaxSpeed_ / kAccelerationFlame;
	}

	velocity_ = direction_ * currentSpeed_;
	transform_.translate += velocity_ * DeltaTime::GetInstance()->GetGameTime();

	ClampFieldRange();
}

void IEnemy::StandByUpdate() {
	if (currentSpeed_ != 0.0f) {
		if (isMoveForward) {
			if (currentSpeed_ <= 0.0f) {
				currentSpeed_ = 0.0f;
			} else {
				currentSpeed_ -= baseMaxSpeed_ / kAccelerationFlame;
			}
		} else {
			if (currentSpeed_ >= 0.0f) {
				currentSpeed_ = 0.0f;
			} else {
				currentSpeed_ += baseMaxSpeed_ / kAccelerationFlame;
			}
		}

		velocity_ = direction_ * currentSpeed_;
		transform_.translate += velocity_ * DeltaTime::GetInstance()->GetGameTime();
	}

	ClampFieldRange();
}

void IEnemy::WithdrawalUpdate() {
	isStandBy_ = false;
	isMoveForward = false;
	if (currentSpeed_ <= -baseMaxSpeed_) {
		currentSpeed_ = -baseMaxSpeed_;
	} else {
		currentSpeed_ -= baseMaxSpeed_ / kAccelerationFlame;
	}

	velocity_ = direction_ * currentSpeed_;
	transform_.translate += velocity_ * DeltaTime::GetInstance()->GetGameTime();

	ClampFieldRange();

}

void IEnemy::ShotUpdate() {
	if (baseShotTimer_ <= 0.0f) {
		ProjectileManager::GetInstance()->CreateDiffusionBullet(
			transform_,
			//Vector3(RadianToVector(-transform_.rotate.y + Radian(90.0f)).x,0.0f,RadianToVector(-transform_.rotate.y + Radian(90.0f)).x).Normalize() * baseBulletSpeed_,
			direction_ * baseBulletSpeed_,
			BulletType::kNormal,
			CollisionAttributeName::kCollisionEnemyAttack,
			baseDamage_,
			3.0f,
			Radian(baseDiffusionRange_ - UpgradeManager::GetInstance()->GetPercent(UpgradeName::kEnemyRadian)),
			baseDiffusionAmount_ + static_cast<uint32_t>(UpgradeManager::GetInstance()->GetPercent(UpgradeName::kEnemyBullets))
		);
		baseShotTimer_ = baseShotTimerMax_;
	} else {
		baseShotTimer_ -= DeltaTime::GetInstance()->GetGameTime();
	}
}

void IEnemy::GrazeTimerUpdate() {
	if (damageCoolTimer_ > 0.0f) {
		damageCoolTimer_ -= DeltaTime::GetInstance()->GetGameTime();
		if (damageCoolTimer_ <= 0.0f) {
			damageCoolTimer_ = 0.0f;
		}
	}
}

void IEnemy::DirectionFollow() {
	direction_ = targetTransform_->translate - transform_.translate;
	direction_.y = 0.0f;
	direction_ = direction_.Normalize();

	lerpRotateY_ = -VectorToRadian({ direction_.x,direction_.z }) + Radian(90.0f);

	targetLength_ = (targetTransform_->translate - transform_.translate).Length();

	transform_.rotate.y = LerpShortAngle(transform_.rotate.y, lerpRotateY_, 0.25f);
}

void IEnemy::TemplateInitialize() {
	isActive_ = true;
	transform_.Initialize();

	baseShotTimerMax_ = 1.0f;
	baseShotTimer_ = 0.0f;
	maxHP_ = 100.0f * UpgradeManager::GetInstance()->GetRate(UpgradeName::kEnemyLevelUp);
	currentHP_ = maxHP_;

	collisionAttribute_ = CollisionManager::GetInstance()->GetCollisionAttribute(CollisionAttributeName::kCollisionEnemy);
	collisionMask_ =
		CollisionManager::GetInstance()->GetCollisionAttribute(CollisionAttributeName::kCollisionPlayer) |
		CollisionManager::GetInstance()->GetCollisionAttribute(CollisionAttributeName::kCollisionPlayerGraze) |
		CollisionManager::GetInstance()->GetCollisionAttribute(CollisionAttributeName::kCollisionPlayerAttack);
	baseShotTimer_ = baseShotTimerMax_;

	baseMaxSpeed_ = 1.0f;
	currentSpeed_ = 0.0f;

	isStandBy_ = false;
	isMoveForward = true;

	damageCoolTimeMax_ = 0.5f;

	isBoss_ = false;
}

void IEnemy::ClampFieldRange() {
	const float halfX = (std::max)(fieldRange_.x * 0.5f - (colliderRadius_ * 0.5f), 0.0f);
	const float halfZ = (std::max)(fieldRange_.y * 0.5f - (colliderRadius_ * 0.5f), 0.0f);

	transform_.translate.x = std::clamp(transform_.translate.x, -halfX, halfX);
	transform_.translate.z = std::clamp(transform_.translate.z, -halfZ, halfZ);
}
