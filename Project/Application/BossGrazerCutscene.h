#pragma once
#include "IBossCutscene.h"

/// <summary>
/// BossGrazer の登場カットシーン.
/// Blender で作った Resources/cutscene/bossGrazier.gltf のカメラとボス(トーラス)の動きを使う.
/// 読み込めなかった時はコードで書いたキー(せり上がり → 咆哮)を使う.
/// </summary>
class BossGrazerCutscene : public IBossCutscene {
protected:
	void SetupKeys() override;

	void OnUpdate(float time) override;
private:
	// glTF が読めなかった時の予備のキー.
	void SetupFallbackKeys();
private:
	static inline const char* kGltfPath = "Resources/cutscene/bossGrazier.gltf";
	// glTF の原点を置く位置(ボスの出現位置からのずれ. ゲーム側の座標).
	static inline const Vector3 kGltfCenterOffset = { 0.0f,0.0f,15.0f };

	// glTF のキーを使っているか.
	bool useGltf_ = false;

	// 各区間の長さ(秒). 予備のキー用.
	static inline const float kRiseTime = 1.6f;   // せり上がり.
	static inline const float kApproachTime = 0.9f; // カメラが寄る.
	static inline const float kRoarTime = 1.0f;   // 咆哮.
	static inline const float kPullTime = 0.8f;   // 少し引く.
	static inline const float kReturnTime = 1.2f; // 追従カメラへ戻る.

	// 咆哮中のカメラの揺れの強さ. 予備のキー用.
	static inline const float kShakePower = 0.35f;
};
