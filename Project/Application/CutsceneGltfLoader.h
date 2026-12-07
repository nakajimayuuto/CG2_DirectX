#pragma once
#include <string>
#include <vector>
#include <numbers>
#include "Satlib.h"

/// <summary>
/// glTF からカットシーンを読む時の設定.
/// </summary>
struct GltfCutsceneDesc {
	// カメラのノード名. 空ならシーンにあるカメラ(Blender の Camera)を使う.
	std::string cameraNodeName;
	// ボスとして動かすノード名. 空なら「アニメーションしているメッシュのノード」を自動で使う.
	std::string bossNodeName;
	// 1秒あたり何回サンプリングしてキーにするか(Blender のフレームレートと同じにすると良い).
	float sampleRate = 60.0f;
	// シーン全体をボスの出現位置を中心にY軸回転させる角度.
	// Blender 側でカメラが +Y 側(奥)から見ているので、π回してプレイヤー側(手前)から見るようにする.
	float rootRotateY = std::numbers::pi_v<float>;
	// true : ボスの大きさも glTF の値を使う. false : ボスの元の大きさのまま.
	bool useBossScale = true;
	// useBossScale が true の時、glTF のボスの大きさに掛ける倍率.
	// 例 : Blender で通常時を {3,3,3} にしていて、ゲームでは {1,1,1} にしたい時は 1/3 にする.
	Vector3 bossScaleMultiplier = { 1.0f,1.0f,1.0f };
};

/// <summary>
/// glTF(Blender から書き出したもの)のカメラとボスのアニメーションを、
/// 一定間隔でサンプリングして Transform の列にする.
/// 座標はエンジンに合わせて変換済み(X反転)で、translate は glTF の原点からの相対.
/// </summary>
class CutsceneGltfLoader {
public:
	struct Sample {
		float time;       // 開始からの時間(秒).
		Transform boss;   // ボスの Transform.
		Transform camera; // カメラの Transform.
	};

	/// <summary>
	/// 読み込む. 失敗した時は false.
	/// </summary>
	/// <param name="bossBaseScale">useBossScale が false の時に使うボスの大きさ</param>
	static bool Load(const std::string& filePath, const GltfCutsceneDesc& desc, const Vector3& bossBaseScale, std::vector<Sample>& outSamples);
};
