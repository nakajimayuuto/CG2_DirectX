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
	Transform modelTransform_;
	Model model_;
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
	kTutorialSlowGrazer, // チュートリアル専用 : 止まって遅い弾を撃つ無敵の敵(吸収練習用).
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

	// 全ての敵を倒す. isDropGold が true なら財貨を落とす.
	void KillAllEnemies(bool isDropGold = false);

	// フィールドに残っている財貨の数.
	size_t GetGoldCount() const { return golds_.size(); };

	// 全ての敵と財貨をその場で消す(撃破されたボスは残す). ボス撃破演出の開始時に使う.
	void ClearAllEnemies();

	void SetFieldRange(const Vector2& fieldRange) { fieldRange_ = fieldRange; };

	size_t GetNearEnemyIndex(const Vector3 position);

	IEnemy* GetEnemy(size_t index) { return enemies_[index].get(); };

	/*=============================================================
	撃破されたボス.
	HPが0になったボスはリストから外してここで預かる(撃破演出で描画・動かすため).
	=============================================================*/
	// 撃破されたボス(いなければ nullptr).
	IBoss* GetDefeatedBoss() { return defeatedBoss_.get(); };
	// 撃破されたボスを消す(撃破演出が終わった時に呼ぶ).
	void ClearDefeatedBoss() { defeatedBoss_.reset(); };
	// 撃破されたボスを描画する(撃破演出中に呼ぶ).
	void DrawDefeatedBoss();
private:
	// 敵についていくライトを全て消す.
	void DisableEnemyLights();
private:
	std::unique_ptr<IBoss> defeatedBoss_;

	// 敵につけるライト(弾と同じく、名前付きのPointLightを使い回す).
	static inline const uint32_t kEnemyLightMax = 20;
	static inline const Vector4 kEnemyLightColor = { 1.0f,0.35f,0.35f,1.0f };
	static inline const float kEnemyLightRadius = 4.0f;
	static inline const float kBossLightRadius = 8.0f;
	std::vector<std::string> enemyLightNames_;
	static inline const float kEnemySpawnRadius = 15.0f;
	float enemySpawnTimer_ = 0.0f;
	float baseEnemySpawnTimeMax_ = 5.0f;
	float baseEnemySpawnAmount_ = 3;
	std::vector<std::unique_ptr<IEnemy>> enemies_;
	std::vector<std::unique_ptr<GoldEntity>> golds_;

	Transform* targetTransform_;

	Vector2 fieldRange_ = {100.0f,100.0f};

	static inline const uint32_t kEnemyMax_ = 30;
};
