#pragma once
#include "../Math/Matrix4x4.h"
#include "../Math/Transform.h"
#include "../Math/Random.h"

#include <Windows.h>
#include <d3d12.h>
#include <wrl.h>

enum class ShakeType {
	FIXED_TIME,
	CONTINUATION,
};

struct CameraForGPU {
	Vector3 worldPosition;
};

class Camera {
public:

	static Camera* GetInstance();

	void Initialize(float windowWidth, float windowHeight);

	void Initialize();

	void Update();

	void Draw();

	void SetPosition(Vector3 vector3) {
		translate_ = vector3;
	}

	void SetRotate(Vector3 rotate) { rotate_ = rotate; };

	void SetTransform(const Transform& transform) { scale_ = transform.scale; rotate_ = transform.rotate; translate_ = transform.translate; };

	void SetAspectScale(const Vector3& aspectScale) { aspectScale_ = aspectScale; };

	Transform GetTransform() { return Transform::GetInitialValue(scale_, rotate_, translate_); };

	Vector3 GetPosition() { return translate_; };

	Vector3 GetRotate() { return rotate_; };

	Vector3 GetCameraVector3(Vector3 vector3, Matrix4x4 matrix);

	Matrix4x4 GetMatrix() { return matrix_; };

	Matrix4x4 GetWorldViewProjectionMatrix(Matrix4x4 matrix);

	Matrix4x4 GetWorldViewProjectionMatrixSprite(Matrix4x4 matrix);

	Matrix4x4 GetVPVMatrix(Matrix4x4 matrix);

	Matrix4x4 GetViewMatrix() { return  Matrix4x4::MakeAffineMatrix(scale_, rotate_, translate_); };

	Matrix4x4 GetProjectionMatrix() { return Matrix4x4::MakePerspectiveFovMatrix(fovY_, windowWidth_ / windowHeight_, nearClip_, farClip_); }

	void SetWindowSize(float windowWidth, float windowHeight) { windowWidth_ = windowWidth; windowHeight_ = windowHeight; };

	Vector2 GetWindowSize() { return { windowWidth_,windowHeight_ }; };

	void ChangeCameraMode();

	/// <summary>
	/// デバッグカメラを使うか. 使い始める時は今のカメラの位置・向きから始める.
	/// ImGuiがある時は "Game"画面の上で右ドラッグしている間だけ 視点の回転 / WASD・Space・Shiftでの移動 を受け付ける.
	/// </summary>
	void SetUseDebugCamera(bool isUse);

	bool GetUseDebugCamera() { return useDebugCamera_; };

	void RegisterGlobalVariables();
	void ApplyGlobalVariables();

	Microsoft::WRL::ComPtr<ID3D12Resource> GetCameraForGPUResource() { return cameraResource_; };

	void CreateResource();

	void GetFLog();

	bool IsInCameraFrustum(const Vector3& point, float radius);

	Vector4 GetTransparentColor(const Vector3& position, const Vector4& color);

	void SetFovY(float fovY) { fovY_ = fovY; };
	float GetFovY() { return fovY_; };

	/// <summary>
	/// UI座標(スプライトと同じ座標系. 原点などはスプライト用カメラの設定を加味する)を
	/// 高さ posY の水平面(y = posY)に投影した3D座標を返す.
	/// 視線が平面と交わらない場合は isHit に false を入れ, カメラ位置の真下/真上(y = posY)を返す.
	/// </summary>
	Vector3 UIToWorld(const Vector2& uiPosition, float posY, bool* isHit = nullptr);

	/// <summary>
	/// 3D座標をUI座標(スプライトと同じ座標系)に変換する.
	/// カメラの後ろにある場合は isInFront に false が入る(返り値は参考値).
	/// </summary>
	Vector2 WorldToUI(const Vector3& worldPosition, bool* isInFront = nullptr);

	/// <summary>
	/// ゲーム画面のピクセル座標(左上(0,0) 〜 右下(ウィンドウサイズ))をUI座標に変換する.
	/// </summary>
	/// マウス位置のUI座標は InputManager::GetMouseUIPos を使う.
	Vector2 ScreenToUI(const Vector2& screenPosition);
private:
	// UI座標 → NDC の行列(スプライトの描画で使っている ビュー * 正射影).
	Matrix4x4 GetUIToNDCMatrix();
	// ワールド → NDC の行列(3Dの描画で使っている ビュー * 透視投影).
	Matrix4x4 GetWorldToNDCMatrix();
private:
	void DebugDraw();

	void FrustumUpdate();

	void DrawRange();
private:
	static inline float kDebugSpeed = 0.05f;
	static inline float kDebugMoveSpeed = 5.0f;
	static inline float kDebugWheelSpeed = 2.0f;

	Vector3 scale_;
	Vector3 rotate_;
	Vector3 translate_;
	Matrix4x4 matrix_;
	Matrix4x4 worldMatrix;

	Transform2D spriteTransform;

	float windowWidth_;
	float windowHeight_;

	Vertex4 orthographicVertex_;
	Vector3 viewportLeftTop_;
	float viewportWidth_;
	float viewportHeight_;

	float fovY_;
	float nearClip_;
	float farClip_;
	float minDepth_;
	float maxDepth_;

	Transform debugTransform_;
	Transform debugTransformCenter_;

	Matrix4x4 debugMatRot_;

	bool useDebugCamera_ = false;
	// "Game"画面の上で右ドラッグを始めてから離すまでの間か.
	bool isDebugCameraDragging_ = false;

	float debugSpeedMagnification_ = 1.0f;

	Vector3 aspectScale_;

	Microsoft::WRL::ComPtr<ID3D12Resource> cameraResource_ = nullptr;

	Matrix4x4 gameCameraMatrix_;

	Vertex4 nearVertex_;

	Vertex4 farVertex_;

	Plane planes_[6];

	CameraForGPU* cameraData_ = nullptr;

	float transparentRadiusMax_;
	float transparentRadiusMin_;

	float transparentAlphaMin_;
public:
	void CreateShake(Vector2 amplitude,float timerMax);

	void SetContinuationShake(Vector2 amplitude, bool isShake);
private:

	void ShakeInitialize();

	void ShakeUpdate();
private:
	bool isShakeUpdateStop_;
	Vector3 shakePosition_;	// シェイクの位置.
	float shakeTimer_; // シェイクに使うタイマー.
	float shakeTimerMax_; // シェイクに使うタイマーの最大値.
	Vector2 shakeAmplitude_; // シェイクの振れ幅.
	int isShaking_; // シェイクしているかどうか.
	ShakeType shakeType; // シェイクのタイプ.
};