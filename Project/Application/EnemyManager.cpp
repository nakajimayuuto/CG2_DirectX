#include "EnemyManager.h"
#include "UpgradeManager.h"
#include "TutorialEnemy.h"
#include <format>
EnemyManager* EnemyManager::GetInstance() {
	static EnemyManager instance;
	return &instance;
}

void EnemyManager::Initialize() {
	enemies_.clear();
	golds_.clear();
	defeatedBoss_.reset();

	// 敵のライト(シーンを読み込みなおすたびに名前が増えないように作り直す).
	enemyLightNames_.clear();
	for (uint32_t i = 0; i < kEnemyLightMax; i++) {
		enemyLightNames_.push_back(std::format("enemy_{}", i));
		LightManager::GetInstance()->CreatePointLight(enemyLightNames_[i]);
		LightData* light = LightManager::GetInstance()->GetLightData(enemyLightNames_[i]);
		light->color = kEnemyLightColor;
		light->intensity = 5.0f;
		light->radius = kEnemyLightRadius;
		light->isActive = false;
	}

	enemySpawnTimer_ = 0.0f;
	baseEnemySpawnTimeMax_ = 5.0f;
	baseEnemySpawnAmount_ = 1;
}

void EnemyManager::Update() {
	for (auto& enemy : enemies_) {
		enemy->Update();
	}

	for (auto it = enemies_.begin(); it != enemies_.end(); ) {
		if (!(*it)->GetIsActive()) {
			// HPが0になったボスは撃破演出のために預かっておく.
			if ((*it)->GetIsBoss() && (*it)->GetHP() <= 0.0f && !defeatedBoss_) {
				defeatedBoss_.reset(static_cast<IBoss*>(it->release()));
			}
			it = enemies_.erase(it);
		} else {
			++it;
		}
	}

	for (auto& enemy : enemies_) {
		CollisionManager::GetInstance()->AddColliderList(enemy.get());
	}

	// 生きている敵の位置にライトを置く(弾のライトと同じ仕組み. 弾と同じくDebugでは点けない).
	DisableEnemyLights();
	uint32_t lightIndex = 0;
#ifndef _DEBUG
	for (auto& enemy : enemies_) {
		if (lightIndex >= enemyLightNames_.size()) {
			break;
		}
		LightData* light = LightManager::GetInstance()->GetLightData(enemyLightNames_[lightIndex]);
		light->position = enemy->GetWorldPosition() + Vector3(0.0f, 1.0f, 0.0f);
		light->radius = enemy->GetIsBoss() ? kBossLightRadius : kEnemyLightRadius;
		light->color = kEnemyLightColor;
		light->isActive = true;
		lightIndex++;
	}
#endif // _DEBUG

	for (auto& gold : golds_) {
		gold->Update();
	}

#ifndef _DEBUG
	for (auto& gold : golds_) {
		if (lightIndex >= enemyLightNames_.size()) {
			break;
		}
		LightData* light = LightManager::GetInstance()->GetLightData(enemyLightNames_[lightIndex]);
		light->position = gold->GetWorldPosition() + Vector3(0.0f, 1.0f, 0.0f);
		light->radius = kEnemyLightRadius;
		light->color = {1.0f,1.0f,0.5f,1.0f};
		light->isActive = true;
		lightIndex++;
	}
#endif // _DEBUG

	for (auto it = golds_.begin(); it != golds_.end(); ) {
		if (!(*it)->GetIsActive()) {
			it = golds_.erase(it);
		} else {
			++it;
		}
	}

	for (auto& gold : golds_) {
		CollisionManager::GetInstance()->AddColliderList(gold.get());
	}
}

void EnemyManager::Draw() {
	for (auto& enemy : enemies_) {
		enemy->Draw();
	}

	for (auto& gold : golds_) {
		gold->Draw();
	}
}

void EnemyManager::DrawDefeatedBoss() {
	if (defeatedBoss_) {
		defeatedBoss_->Draw();
	}
}

void EnemyManager::SpawnEnemy(const Vector3 position, EnemyType type) {
	std::unique_ptr<IEnemy> enemy;
	switch (type) {
	case EnemyType::kShotEnemy:
		enemy = std::make_unique<ShotEnemy>();
		enemy->Initialize();
		if (targetTransform_) {
			enemy->SetTargetTransform(targetTransform_);
		}
		enemy->SetPosition(position);
		enemy->SetFieldRange(fieldRange_);
		break;
	case EnemyType::kTutorialTarget:
		enemy = std::make_unique<TutorialTargetEnemy>();
		enemy->Initialize();
		if (targetTransform_) {
			enemy->SetTargetTransform(targetTransform_);
		}
		enemy->SetPosition(position);
		enemy->SetFieldRange(fieldRange_);
		break;
	case EnemyType::kTutorialGrazer:
		enemy = std::make_unique<TutorialGrazeEnemy>();
		enemy->Initialize();
		if (targetTransform_) {
			enemy->SetTargetTransform(targetTransform_);
		}
		enemy->SetPosition(position);
		enemy->SetFieldRange(fieldRange_);
		break;
	case EnemyType::kTutorialSlowGrazer:
	{
		// 吸収練習用 : 通常より遅い弾をゆっくり撃つ.
		std::unique_ptr<TutorialGrazeEnemy> slowGrazer = std::make_unique<TutorialGrazeEnemy>();
		slowGrazer->Initialize();
		slowGrazer->SetBulletSpeed(TutorialGrazeEnemy::kSlowBulletSpeed);
		slowGrazer->SetShotInterval(TutorialGrazeEnemy::kSlowShotIntervalTime);
		if (targetTransform_) {
			slowGrazer->SetTargetTransform(targetTransform_);
		}
		slowGrazer->SetPosition(position);
		slowGrazer->SetFieldRange(fieldRange_);
		enemy = std::move(slowGrazer);
		break;
	}
	default:
		enemy = std::make_unique<ShotEnemy>();
		enemy->Initialize();
		if (targetTransform_) {
			enemy->SetTargetTransform(targetTransform_);
		}
		enemy->SetPosition(position);
		enemy->SetFieldRange(fieldRange_);
		break;
	}
	enemies_.push_back(std::move(enemy));
}

IBoss* EnemyManager::SpawnBoss(const Vector3 position, BossType type) {
	std::unique_ptr<IBoss> boss;
	switch (type) {
	case BossType::kGrazer:
		boss = std::make_unique<BossGrazer>();
		break;
	default:
		// 知らない種類の時は普通の敵を出す.
		SpawnEnemy(position, EnemyType::kShotEnemy);
		return nullptr;
	}

	boss->Initialize();
	if (targetTransform_) {
		boss->SetTargetTransform(targetTransform_);
	}
	boss->SetPosition(position);
	boss->SetFieldRange(fieldRange_);

	IBoss* result = boss.get();
	enemies_.push_back(std::move(boss));
	return result;
}

void EnemyManager::SpawnGold(const Vector3 position) {
	std::unique_ptr<GoldEntity> gold = std::make_unique<GoldEntity>();
	gold->Initialize();
	if (targetTransform_) {
		gold->SetTargetTransform(targetTransform_);
	}
	gold->SetPosition(position);
	golds_.push_back(std::move(gold));

}

void EnemyManager::SpawnUpdate() {
	enemySpawnTimer_ += DeltaTime::GetInstance()->GetGameTime();
	if (enemySpawnTimer_ >= baseEnemySpawnTimeMax_) {
		enemySpawnTimer_ -= baseEnemySpawnTimeMax_;
		float randomDir;
		Vector3 spawnDir;
		Vector3 newPos;
		for (uint32_t i = 0; i < baseEnemySpawnAmount_ + static_cast<uint32_t>(UpgradeManager::GetInstance()->GetPercent(UpgradeName::kEnemySpawnMax)); i++) {
			if (enemies_.size() >= kEnemyMax_) {
				break;
			}
			
			while (true) {
				randomDir = Radian(Random::GetInstance()->RandomFloat(0.0f, 359.0f));
				spawnDir = { RadianToVector(randomDir).x,0.0f,RadianToVector(randomDir).y };
				newPos = targetTransform_->GetWorldPosition() + spawnDir.Normalize() * kEnemySpawnRadius;
				if (
					(newPos.x > fieldRange_.x * -0.5f) &&
					(newPos.z > fieldRange_.y * -0.5f) &&
					(newPos.x < fieldRange_.x * 0.5f) &&
					(newPos.z < fieldRange_.y * 0.5f)
					) {
					SpawnEnemy(newPos, EnemyType::kShotEnemy);
					break;
				}
			}
		}
	}
}

void EnemyManager::ClearAllEnemies() {
	for (auto& enemy : enemies_) {
		enemy->Kill();
	}
	enemies_.clear();
	golds_.clear();
	DisableEnemyLights();
}

size_t EnemyManager::GetNearEnemyIndex(const Vector3 position) {
	float minLength = 9999.0f;
	size_t currentIndex = 0;
	size_t resultIndex = 0;
	for (auto& enemy : enemies_) {
		float length = Vector3(enemy->GetWorldPosition() - position).Length();

		if (length < minLength) {
			minLength = length;
			resultIndex = currentIndex;
		}
		currentIndex++;
	}
	return resultIndex;
}

void EnemyManager::DisableEnemyLights() {
	for (const std::string& name : enemyLightNames_) {
		LightManager::GetInstance()->SetLightIsActive(name, false);
	}
}

void EnemyManager::KillAllEnemies(bool isDropGold) {
	// 次のUpdateで非アクティブな敵がリストから消える.
	for (auto& enemy : enemies_) {
		enemy->Kill(isDropGold);
	}
}

void GoldEntity::OnCollision(Collider* other) {
	uint32_t goldAmount = 10;
	switch (UpgradeManager::GetInstance()->GetLevel(UpgradeName::kEnemyLevelUp))
	{
	case 0:
		goldAmount = 5;
		break;
	case 1:
		goldAmount = 10;
		break;
	case 2:
		goldAmount = 20;
		break;
	case 3:
		goldAmount = 30;
		break;
	case 4:
		goldAmount = 40;
		break;
	case 5:
		goldAmount = 50;
		break;
	}

	//if (UpgradeManager::GetInstance()->GetLevel(UpgradeName::kEnemyLevelUp) != 0) {
	//	goldAmount = (10 * UpgradeManager::GetInstance()->GetLevel(UpgradeName::kEnemyLevelUp));
	//}
	UpgradeManager::GetInstance()->AddGold(GoldType::kGold, goldAmount * 10);
	isActive_ = false;
}

void GoldEntity::Initialize() {
	isActive_ = true;
	transform_.Initialize();
	transform_.scale = { 0.5f,0.5f,0.5f };

	collisionAttribute_ = CollisionManager::GetInstance()->GetCollisionAttribute(CollisionAttributeName::kCollisionGold);
	collisionMask_ =
		CollisionManager::GetInstance()->GetCollisionAttribute(CollisionAttributeName::kCollisionPlayer);

	baseMaxSpeed_ = 1.0f;
	currentSpeed_ = 0.0f;

	modelTransform_.Initialize();
	modelTransform_.translate.y = 0.5f;
	modelTransform_.rotate.y = 0.0f;
	modelTransform_.SetParent(&transform_);
	model_.Initialize("coin");
}

void GoldEntity::Update() {
	direction_ = targetTransform_->translate - transform_.translate;
	direction_.y = 0.0f;
	direction_ = direction_.Normalize();

	if (currentSpeed_ >= baseMaxSpeed_) {
		currentSpeed_ = baseMaxSpeed_;
	} else {
		currentSpeed_ += baseMaxSpeed_ / kAccelerationFlame;
	}

	velocity_ = direction_ * currentSpeed_;
	transform_.translate += velocity_ * DeltaTime::GetInstance()->GetGameTime();
	modelTransform_.rotate.y += Radian(180.0f) * DeltaTime::GetInstance()->GetGameTime();
}

void GoldEntity::Draw() {
	model_.Draw(modelTransform_,false);
	//Renderer::GetInstance()->DrawModel(modelTransform_, "white_template", { 1.0f,1.0f,0.0f,1.0f });
}
