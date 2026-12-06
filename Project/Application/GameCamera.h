#pragma once
#include "Satlib.h"

class GameCamera {
public:
	static GameCamera* GetInstance();

	void Initialize();

	void Update();

	void SetTransform(const Transform& transform) { transform_ = transform; };
	Transform GetTransform() { return transform_; };

	void SetPosition(const Vector3& position) { transform_.translate = position; }
	void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }

	void SetTarget(const Transform* target) { target_ = target; Reset(); };

	void SetEnemyTransform(const Transform* target) { targetEnemy_ = target; };

	void SetTargetIsMove(bool isMove) { isMove_ = isMove; };
	void SetTargetIsDash(bool isDash) { isDash_ = isDash; };
	void SetTargetIsAutoHalAttack(bool isAutoHalAttack) { isAutoHalAttack_ = isAutoHalAttack; };

	void Reset();

	/// <summary>
	/// 地面(y = groundY)の上でカメラに映る範囲(ワールド座標). 見下ろしなので台形になる.
	/// near = 画面下端(手前), far = 画面上端(奥).
	/// </summary>
	struct GroundViewArea {
		float nearMinX;
		float nearMaxX;
		float farMinX;
		float farMaxX;
		float minZ;
		float maxZ;
	};

	/// <summary>
	/// 今の向き・画角で、カメラ位置 cameraPosition から地面(y = groundY)を見た時に映る範囲を求める.
	/// 画面の四隅から地面への視線の交点を返す.
	/// </summary>
	GroundViewArea CalculateGroundViewArea(const Vector3& cameraPosition, float groundY) const;

	/// <summary>
	/// ターゲットを追従している時のカメラに映る範囲の大きさ.
	/// x = 画面下端(手前)の横幅, y = 奥行き.
	/// </summary>
	Vector2 CalculateViewRange(float groundY) const;

	/// <summary>
	/// カメラが映してよいフィールドの範囲(原点中心. x = 横幅, y = 奥行き)を設定する.
	/// 設定するとカメラは 左右は画面下端の幅, 前後は画面の上端・下端 がこの範囲から出ないように止まる.
	/// (画面上部の左右はフィールドの外が映ってもよい)
	/// overflowZ : 上下の端に着いた時にフィールドの外を映してよい奥行きの幅.
	/// </summary>
	void SetFieldRange(const Vector2& fieldRange, float groundY, float overflowZ = 0.0f) { fieldRange_ = fieldRange; fieldGroundY_ = groundY; fieldOverflowZ_ = overflowZ; useFieldClamp_ = true; };

	void ClearFieldRange() { useFieldClamp_ = false; };

	/// <summary>
	/// カットシーンなどでカメラを直接動かす. 設定中は追従の計算は続けるが、実際のカメラにはこちらを使う.
	/// (GetTransform() は追従カメラの Transform のまま)
	/// </summary>
	void SetOverrideTransform(const Transform& transform) { overrideTransform_ = transform; useOverride_ = true; };
	void ClearOverrideTransform() { useOverride_ = false; };
private:
	void FieldRangeClamp();
private:
	void FollowedUpdate();

	void FollowedControlAction();

	void FollowedWallClamp();

	void TutorialWallClamp();

	void FollowedDash();

	void FollowedTarget();

	Vector3 GetOffset()const;

	//void IncrementEaseTimer();
private:
	static inline float kNormalFovY = 0.45f;
	static inline float kDashFovY = 0.60f;

	static inline float kCompletionRate = 0.25f;

	static inline float kAutoCompletionRate = 0.025f;

	static inline Vector3 kOffset = { 0.0f,40.0f,-23.0f };

	static inline float kRotateSpeed = Radian(1.0f);

	static inline float kMouseRotateSpeed = Radian(0.1f);

	float destinationPlayerAngleY_;
	float destinationDashAngleY_;
	float destinationTargetAngleY_;
	float destinationAngleY_;
	float autoAngleY_;

	float dashEaseTimer_;
	float targetEaseTimer_;

	static inline float kLerpPlayerDirectionMin_ = 30.0f;
	static inline float kLerpPlayerDirectionMax_ = 90.0f;
	static inline float kLerpPlayerDirectionEase_ = 175.0f;

	float angleDirection_;

	Transform transform_;

	const Transform* target_ = nullptr;
	const Transform* targetEnemy_ = nullptr;

	bool isMove_;
	bool isDash_;
	bool isAutoHalAttack_;

	float preTargetRotateY_;

	float wallNearDirection_;

	float movingRadius_ = 68.5f;

	float distanceToCenter_;

	Vector3 interTarget_ = {};
	Vector3 interOffsetTarget_ = {};

	// フィールドの範囲でカメラを止めるか.
	bool useFieldClamp_ = false;
	// フィールドの範囲(原点中心. x = 横幅, y = 奥行き).
	Vector2 fieldRange_ = {};
	// フィールドの地面の高さ.
	float fieldGroundY_ = 0.0f;
	// 上下の端でフィールドの外を映してよい奥行きの幅.
	float fieldOverflowZ_ = 0.0f;

	// カットシーン用にカメラを上書きするか.
	bool useOverride_ = false;
	Transform overrideTransform_ = Transform::GetInitialValue();
};