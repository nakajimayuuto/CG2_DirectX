#pragma once
#include <vector>
#include <optional>
#include "Satlib.h"
#include "CutsceneGltfLoader.h"

/// <summary>
/// ボス登場カットシーンの基底クラス.
/// ボスの Transform とカメラの Transform をキーフレームとして同じ場所でまとめて管理する.
///
/// 使い方:
///  1. このクラスを継承したボス専用のクラスを作る(例: BossGrazerCutscene).
///  2. SetupKeys() の中で AddKey() を呼んで、ボスとカメラの動きを並べる.
///  3. 揺れなどキーだけでは表現しにくい動きは OnUpdate() で bossTransform_ / cameraTransform_ を直接いじる.
///  4. ボス側の IBoss::CreateCutscene() でそのクラスを返す.
///
/// 最後のキーの後は returnDuration_ 秒かけて、プレイヤー追従カメラの位置へ自動で戻る.
/// </summary>
class IBossCutscene {
public:
	/// <summary>
	/// 1つのキーフレーム.
	/// translate はどちらも「ボスの出現位置」からの相対座標.
	/// rotate / scale はそのままの値.
	/// </summary>
	struct Key {
		// 前のキーからこのキーまでにかける時間(秒). 最初のキーでは使わない.
		float duration = 0.0f;
		// ボスの Transform.
		Transform boss = Transform::GetInitialValue();
		// カメラの Transform.
		Transform camera = Transform::GetInitialValue();
		// 前のキーからこのキーへの補間の仕方.
		EaseType ease = EaseType::kEaseInOut;
	};
public:
	virtual ~IBossCutscene() = default;

	/// <summary>
	/// カットシーンを開始する.
	/// </summary>
	/// <param name="bossTransform">動かすボスの Transform(カットシーン中はこちらで上書きする)</param>
	void Start(Transform* bossTransform);

	/// <summary>
	/// 更新.
	/// </summary>
	/// <param name="followCameraTransform">戻り先になるプレイヤー追従カメラの Transform</param>
	void Update(const Transform& followCameraTransform);

	bool GetIsFinished() const { return isFinished_; };

	// 追従カメラへ戻る間に、ボスの回転をこの値へ補間するようにする.
	void SetReturnBossRotate(const Vector3& rotate) { returnBossRotate_ = rotate; };

	// 今フレームのカメラの Transform(ワールド).
	const Transform& GetCameraTransform() const { return cameraTransform_; };
protected:
	// ボスごとのキーを並べる. Start() の中で呼ばれる(bossStartTransform_ / origin_ は設定済み).
	virtual void SetupKeys() = 0;

	// キーで決めた後に呼ばれる追加の演出(揺れなど). time = カットシーン開始からの経過時間.
	virtual void OnUpdate([[maybe_unused]] float time) {};

	/// <summary>
	/// キーを追加する.
	/// </summary>
	void AddKey(float duration, const Transform& boss, const Transform& camera, EaseType ease = EaseType::kEaseInOut);

	/// <summary>
	/// Blender から書き出した glTF のカメラとボスのアニメーションをキーとして追加する.
	/// 1/sampleRate 秒ごとに1つのキーになり、キーの間は直線で補間する.
	/// glTF の原点 = ボスの出現位置.
	/// </summary>
	/// <returns>読み込めなかった時は false(キーは追加されない)</returns>
	bool AddKeysFromGltf(const std::string& filePath, const GltfCutsceneDesc& desc = {});

	/// <summary>
	/// ボスの Transform を作る(translate は出現位置からの相対).
	/// </summary>
	static Transform MakeBoss(const Vector3& translate, const Vector3& rotate, const Vector3& scale);

	/// <summary>
	/// eye から target を見るカメラの Transform を作る(どちらも出現位置からの相対).
	/// </summary>
	static Transform MakeCamera(const Vector3& eye, const Vector3& target);

	/// <summary>
	/// eye から target を見る時のカメラの回転.
	/// </summary>
	static Vector3 LookAtRotate(const Vector3& eye, const Vector3& target);

	// キーの部分(戻り以外)の合計時間.
	float GetKeysDuration() const;
protected:
	// 最後のキーから追従カメラに戻るまでの時間.
	float returnDuration_ = 1.0f;
	// 追従カメラに戻る時の補間.
	EaseType returnEase_ = EaseType::kEaseInOut;
	// false の時は最後のキーで終わり、追従カメラへは戻らない(カメラは最後のキーのまま).
	bool returnToFollowCamera_ = true;
	// 値がある時は、追従カメラへ戻る間にボスの回転もこの値へ補間する(終わった時にちょうどこの値になる).
	std::optional<Vector3> returnBossRotate_;

	// 動かしているボスの Transform.
	Transform* bossTransform_ = nullptr;
	// カットシーン開始時のボスの Transform(SetupKeys で元の大きさなどを使いたい時用).
	Transform bossStartTransform_ = Transform::GetInitialValue();
	// キーの translate の基準(ボスの出現位置 + centerOffset_). SetupKeys の後に決まる.
	Vector3 origin_ = {};
	// 演出の中心をボスの出現位置からずらす量. SetupKeys の中で設定する.
	// 例 : { 0,0,11 } なら glTF の原点がゲームの z = 11 (出現位置が原点の時) に来る.
	Vector3 centerOffset_ = {};
	// すべてのボス演出(登場・撃破)で共通に足す位置のずれ. ボスとカメラがまとめて動く.
	static inline const Vector3 kCommonOffset = { 0.0f,0.0f,5.0f };

	// 今フレームのカメラの Transform(ワールド).
	Transform cameraTransform_ = Transform::GetInitialValue();

	std::vector<Key> keys_;
private:
	// from → to を t で補間して bossTransform_ / cameraTransform_ に入れる.
	void ApplyKey(const Key& from, const Key& to, float t);
	// 1つのキーをそのまま入れる.
	void ApplyKey(const Key& key);
	// 相対座標のカメラ Transform をワールドにする.
	Transform ToWorldCamera(const Transform& camera) const;
private:
	float timer_ = 0.0f;
	bool isFinished_ = false;
};
