#pragma once
#include "IEnemy.h"
#include "ShotEnemy.h"
#include "BossGrazer.h"
class GoldEntity : public BaseEntityCharactor {
public:
	void SetTargetTransform(Transform* transform) { targetTransform_ = transform; };

	void SetPosition(const Vector3& position) { transform_.translate = position; };
	void OnCollision([[maybe_unused]] Collider* other) override;

	bool GetIsActive() { return isActive_; };

	void Initialize() override;

	void Update() override;

	void Draw() override;
protected:
	float baseMaxSpeed_ = 0.5f;
	float currentSpeed_ = 0.0f;

	bool isActive_ = true;

	Vector3 direction_;
	Vector3 velocity_;

	float lerpRotateY_;

	Transform* targetTransform_;
private:
	static inline const float kAccelerationFlame = 30.0f;
	bool isStandBy_ = false;
	bool isMoveForward = false;
};

enum class EnemyType {
	kShotEnemy,
	kTutorialTarget, // チュートリアル専用 : 攻撃も移動もしない敵.
	kTutorialGrazer, // チュートリアル専用 : 止まって撃つ無敵の敵.
};

enum class BossType {
	kGrazer,
};

class EnemyManager{
public:
	static EnemyManager* GetInstance();

	void Initialize();

	void Update();

	void Draw();

	void SpawnEnemy(const Vector3 position,EnemyType type);
	// 出現させたボスを返す(カットシーンで使う). ボスを作れなかった時は nullptr.
	IBoss* SpawnBoss(const Vector3 position,BossType type);

	void SpawnGold(const Vector3 position);

	void SetTargetTransform(Transform* transform) { targetTransform_ = transform; };

	void SpawnUpdate();

	// 生きている敵の数.
	size_t GetEnemyCount() const { return enemies_.size(); };

	// 全ての敵を倒す(財貨は落とさない).
	void KillAllEnemies();

	void SetFieldRange(const Vector2& fieldRange) { fieldRange_ = fieldRange; };
private:
	static inline const float kEnemySpawnRadius = 15.0f;
	float enemySpawnTimer_ = 0.0f;
	float baseEnemySpawnTimeMax_ = 5.0f;
	float baseEnemySpawnAmount_ = 3;
	std::vector<std::unique_ptr<IEnemy>> enemies_;
	std::vector<std::unique_ptr<GoldEntity>> golds_;

	Transform* targetTransform_;

	Vector2 fieldRange_ = {100.0f,100.0f};
};
