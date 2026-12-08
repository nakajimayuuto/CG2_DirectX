#pragma once
#include "IBossCutscene.h"

/// <summary>
/// ボス撃破カットシーン(登場カットシーンと同じ仕組み).
/// Blender で作った Resources/cutscene/end_cut_scene.gltf のカメラとボスの動きを使う.
/// ボスが揺れながら爆発を繰り返し、最後に大爆発して消える.
/// 読み込めなかった時はコードで書いたキー(寄る → 震える → 縮んで消える)を使う.
/// 最後は登場カットシーンと同じように追従カメラへ戻る.
/// </summary>
class BossDefeatCutscene : public IBossCutscene {
protected:
	void SetupKeys() override;

	void OnUpdate(float time) override;
private:
	// glTF が読めなかった時の予備のキー.
	void SetupFallbackKeys();

	// glTF のキーから、ボスが縮み始める時間を探す.
	float FindVanishTime() const;

	// ボスの周りで小さな爆発を出す.
	void SmallExplode();
	// 大爆発を出す.
	void BigExplode();
private:
	static inline const char* kGltfPath = "Resources/cutscene/end_cut_scene.gltf";
	// Blender 側でのボスの通常時の大きさ. ゲームでは {1,1,1} を通常時にするのでこれで割る.
	static inline const float kGltfBossBaseScale = 3.0f;

	// glTF のキーを使っているか.
	bool useGltf_ = false;
	// glTF の時、ボスが縮み始める(大爆発する)時間.
	float gltfVanishTime_ = 0.0f;

	// 各区間の長さ(秒). 予備のキー用.
	static inline const float kApproachTime = 0.8f; // カメラがボスに寄る.
	static inline const float kShakeTime = 1.8f;    // 震えながら小さな爆発を繰り返す.
	static inline const float kVanishTime = 0.5f;   // 大爆発して縮んで消える.
	static inline const float kHoldTime = 0.8f;     // 消えた後の余韻.

	// 震えの強さ.
	static inline const float kShakePower = 0.25f;
	// 大爆発の後にカメラを揺らす時間(秒).
	static inline const float kBigShakeTime = 0.5f;
	// 小さな爆発を出す間隔(秒).
	static inline const float kExplodeInterval = 0.12f;
	// glTF の時、小さな爆発を出す間隔(秒). 長いので少し間を空ける.
	static inline const float kGltfExplodeInterval = 0.25f;
	// 小さな爆発の効果音を鳴らす頻度(この回数に1回だけ鳴らす).
	static inline const uint32_t kExplodeSoundEvery = 3;

	float explodeTimer_ = 0.0f;
	uint32_t smallExplodeCount_ = 0;
	bool isBigExplode_ = false;
};
