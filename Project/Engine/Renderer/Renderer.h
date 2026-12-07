#pragma once

#include <Windows.h>
#include <cstdint>
#include "../../Managers/ModelManager.h"
#include "../../Managers/TextureManager.h"
#include "../Environment/Environment.h"
#include "../../externals/DirectXTex/DirectXTex.h"
#include "../../externals/DirectXTex/d3dx12.h"
#include "../SystemFile/GameSystem.h"
#include "PrimitiveMesh.h"
#include <array>
#include <map>
enum class LightingType {
	kNone = 0,
	kHalfLambert = 1,
	kLambert = 2,
};

enum class ReflectionType {
	kNone = 0,
	kPhong = 1,
	kBlinnPhong = 2,
};

struct ModelElement {
	uint32_t modelMax_;

	Material* materialData_ = nullptr;

	TransformationMatrix* wvpData_ = nullptr;

	ModelData modelData_;

	VertexData* vertexData = nullptr;

	uint32_t* indexData = nullptr;

	VertexDataLine* vertexDataLine = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_ = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_ = nullptr;

	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	Transform uvTransform_;

	BlendMode blendMode_;

	uint32_t indexInstanceNum_;
};

struct ModelInstance{
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_ = nullptr; // 消すかも.
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_ = nullptr; // 消すかも.
	// 初期化時にMapしておいたアドレス(毎回Mapしないため).
	Material* materialData_ = nullptr;
	TransformationMatrix* wvpData_ = nullptr;
};

struct SpriteInstance{
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_ = nullptr; // 消すかも.
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_ = nullptr; // 消すかも.
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_ = nullptr; // 消すかも.
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_ = nullptr; // 消すかも.
	// 初期化時に作っておくView と Mapしておいたアドレス.
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};
	VertexData* vertexData_ = nullptr;
	Material* materialData_ = nullptr;
	TransformationMatrix* wvpData_ = nullptr;
};

using ModelElements = std::vector<ModelElement>;

class Model {
public:
	~Model();
	void Initialize(const ModelInfo& info);
	void Initialize(const std::string& name);

	void Draw();
	void Draw(const Transform& transform);

	void Draw(const Transform& transform,bool useTransparent);

	void SetIsVisible(bool isVisible);
	void SetIsVisible(bool isVisible, const std::string& meshName);

	bool GetIsVisible() const;
	bool GetIsVisible(const std::string& meshName) const;

	void ChangeTexture(const TextureInfo& info);
	void ChangeTexture(const TextureInfo& info, const std::string& meshName);
	void ChangeTexture(const TextureInfo& info, uint32_t index);

	void SetColor(Vector4 color);
	void SetColor(Vector4 color, const std::string& meshName);
	void SetColor(Vector4 color, uint32_t index);

	Vector4 GetColor();
	Vector4 GetColor(const std::string& meshName);
	Vector4 GetColor(uint32_t index);

	void SetUvTransform(const Transform& uvTransform);
	void SetUvTransform(const Transform& uvTransform, const std::string& meshName);
	void SetUvTransform(const Transform& uvTransform, uint32_t index);

	Transform GetUvTransform();
	Transform GetUvTransform(const std::string& meshName);
	Transform GetUvTransform(uint32_t index);

	void SetLightingType(LightingType type);
	void SetLightingType(LightingType type, const std::string& meshName);
	void SetLightingType(LightingType type, uint32_t index);

	LightingType GetLightingType();
	LightingType GetLightingType(const std::string& meshName);
	LightingType GetLightingType(uint32_t index);

	void SetBlendMode(BlendMode blendMode) { blendMode_ = blendMode; };

	uint32_t GetModelCountMax()const { return modelMax_; };

	void SetTransform(const Transform& transform) { transform_ = transform; };
	Transform GetTransform() { return transform_; };
private:
	// メッシュ名からインデックスを探す(見つからなければ-1).
	int32_t FindMeshIndex(const std::string& meshName) const;

	// Rendererから描画用の情報を直接参照できるようにする(毎フレームのコピーを避けるため).
	friend class Renderer;
private:
	uint32_t modelMax_ = 0;

	// メッシュ(マテリアル)ごとの描画情報。頂点バッファはModelManagerのものを共有する.
	std::vector<ModelMesh> meshes_;

	std::vector<Material*> materialData_;

	std::vector<bool> isVisible_;

	float radius_ = 0.0f;

	// 全メッシュ共通のルートノード行列.
	Matrix4x4 rootMatrix_;

	std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> materialResource_;

	// 全メッシュで同じ行列を使うので1つだけ持つ.
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
	TransformationMatrix* wvpData_ = nullptr;

	std::vector<Transform> uvTransform_;

	BlendMode blendMode_;

	Transform transform_;
	Matrix4x4 worldMatrix_;
};

class Sprite {
public:
	void Initialize(TextureInfo info);
	void Initialize();

	void Draw(const Transform& transform);
	void Draw();

	void Draw(const Transform2D& transform);

	void SetIsVisible(bool isVisible) { isVisible_ = isVisible; };

	bool GetIsVisible() { return isVisible_; };

	void ChangeTexture(const TextureInfo& info) { textureInfo_.textureSrvHandlesGPU = info.textureSrvHandlesGPU; };

	void SetColor(Vector4 color) { materialData_->color = color; };
	void SetAlpha(float alpha) { materialData_->color = {materialData_->color.x,materialData_->color.y,materialData_->color.z,alpha}; };

	Vector4 GetColor() { return materialData_->color; };
	float GetAlpha() { return materialData_->color.w; };

	void SetUvTransform(const Transform& transform) { uvTransform_ = transform; }
	Transform GetUvTransform() { return uvTransform_; };

	void SetSize(Vector2 size);
	void SetSize(WindowSize windowSize);
	Vector2 GetSize()const { return size_; };

	void SetAncor(const Vector2& ancorPoint) { anchorPoint_ = ancorPoint; AdaptationSize(); };
	Vector2 GetAncor()const { return anchorPoint_; };

	void SetIsFlipX(bool isFlipX) { isFlipX_ = isFlipX; };
	bool GetIsFlipX()const { return isFlipX_; };

	void SetIsFlipY(bool isFlipY) { isFlipY_ = isFlipY; };
	bool GetIsFlipY()const { return isFlipY_; };

	TextureInfo GetTextureInfo() { return textureInfo_; };

	void SetBlendMode(BlendMode blendMode) { blendMode_ = blendMode; };
	void SetTranslateZ(float depth) { depth_ = depth; };

	void SetTransform(const Transform& transform) { transform_ = transform; };
	Transform GetTransform() {return transform_; };

	void SetLeftTop(const Vector2& leftTop) { leftTop_ = leftTop; };
	Vector2 GetLeftTop() { return leftTop_; };

	void SetCutSize(const Vector2& cutSize) { cutSize_ = cutSize; };
	Vector2 GetCutSize() { return cutSize_; };
private:
	void AdaptationSize();

	// Renderer::DrawSpriteから頂点・マテリアルを直接参照できるようにする.
	friend class Renderer;
private:
	Vector2 leftTop_ = { 0.0f,0.0f };
	Vector2 cutSize_ = { 10.0f,10.0f };

	Vector2 size_;

	Transform uvTransform_;
	Transform transform_;

	Vector2 anchorPoint_;

	bool isFlipX_;
	bool isFlipY_;

	Material* materialData_ = nullptr;

	VertexData* vertexData = nullptr;

	TransformationMatrix* transformationMatrixData_ = nullptr;

	bool isVisible_;

	TextureInfo textureInfo_;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_ = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_ = nullptr;

	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	BlendMode blendMode_;

	float depth_;
};

class Renderer {
public:
	static Renderer* GetInstance();

	void Initialize();

	void SetBlendMode(BlendMode blendmode);

	void SetLightingType(LightingType lightingType);

	void SetReflectionType(ReflectionType reflectionType);

	void ClearDrawIndex();

	/// <summary>
	/// 線の描画.
	/// </summary>
	/// <param name="startVector3">始点の位置</param>
	/// <param name="endVector3">終点の位置</param>
	/// <param name="color">色</param>
	void DrawLine(const Vector3& startVector3, const Vector3& endVector3, const Vector4& color);

	/// <summary>
	/// Primitive図形の描画(DrawSphere / DrawBox / DrawTorus などはすべてこれを使う).
	/// </summary>
	/// <param name="type">図形の種類</param>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="param">半径などのパラメータ(Torus / Ring / Cylinder のみ使用)</param>
	/// <param name="textureInfo">テクスチャインフォ</param>
	/// <param name="color">色</param>
	/// <param name="uvTransform">UVトランスフォーム</param>
	void DrawPrimitiveShape(PrimitiveType type, const Transform& transform, const PrimitiveParam& param, const TextureInfo& textureInfo, const Vector4& color, const Transform& uvTransform);

	/// <summary>
	/// 球の描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="textureInfo">テクスチャインフォ</param>
	/// <param name="color">色</param>
	void DrawSphere(const Transform& transform,const TextureInfo& textureInfo, const Vector4& color);

	void DrawSphere(const Transform& transform,const TextureInfo& textureInfo, const Vector4& color,const Transform& uvTransform);

	void DrawTorus(const Transform& transform, float majorRadius, float minorRadius, const std::string& name, const Vector4& color) { DrawTorus(transform,majorRadius,minorRadius, TextureManager::GetInstance()->GetTextureInfo(name), color); };
	void DrawTorus(const Transform& transform, float majorRadius, float minorRadius,const TextureInfo& textureInfo, const Vector4& color);

	void DrawPlane(const Transform& transform, const TextureInfo& textureInfo, const Vector4& color, const Transform& uvTransform);

	void DrawPlane(const Transform& transform, const std::string& name, const Vector4& color, const Transform& uvTransform) { DrawPlane(transform, TextureManager::GetInstance()->GetTextureInfo(name), color,uvTransform); };
	
	void DrawPlane(const Transform& transform, const std::string& name, const Vector4& color) { DrawPlane(transform, TextureManager::GetInstance()->GetTextureInfo(name), color, Transform::GetInitialValue()); };

	void DrawRing(const Transform& transform, float majorRadius, float minorRadius, const TextureInfo& textureInfo, const Vector4& color, const Transform& uvTransform);
	void DrawRing(const Transform& transform, float majorRadius, float minorRadius, const std::string& name, const Vector4& color, const Transform& uvTransform) { DrawRing(transform,majorRadius,minorRadius, TextureManager::GetInstance()->GetTextureInfo(name), color, uvTransform); };
	void DrawRing(const Transform& transform, float majorRadius, float minorRadius, const std::string& name, const Vector4& color) { DrawRing(transform,majorRadius,minorRadius, TextureManager::GetInstance()->GetTextureInfo(name), color, Transform::GetInitialValue()); };
	
	void DrawCylinder(const Transform& transform, float topRadius, float bottomRadius, const TextureInfo& textureInfo, const Vector4& color, const Transform& uvTransform);
	void DrawCylinder(const Transform& transform, float topRadius, float bottomRadius, const std::string& name, const Vector4& color, const Transform& uvTransform) { DrawCylinder(transform, topRadius, bottomRadius, TextureManager::GetInstance()->GetTextureInfo(name), color, uvTransform); };
	void DrawCylinder(const Transform& transform, float topRadius, float bottomRadius, const std::string& name, const Vector4& color) { DrawCylinder(transform, topRadius, bottomRadius,name, color, Transform::GetInitialValue()); };

	/// <summary>
	/// 球の描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="name">テクスチャネーム</param>
	/// <param name="color">色</param>
	void DrawSphere(const Transform& transform, const std::string& name, const Vector4& color) { DrawSphere(transform,TextureManager::GetInstance()->GetTextureInfo(name), color); };

	/// <summary>
	/// ワイヤーフレームの球の描画.(まだ使えないよ！)
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="color">色</param>
	void DrawSphereWireFrame(const Transform& transform, const Vector4& color);

	/// <summary>
	/// ボックスの描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="textureInfo">テクスチャインフォ</param>
	/// <param name="color">色</param>
	void DrawBox(const Transform& transform, const TextureInfo& textureInfo, const Vector4& color);
	void DrawBox(const Transform& transform, const Transform& uvTransform, const TextureInfo& textureInfo, const Vector4& color);

	void DrawSkyBox(const TextureInfo& textureInfo, const Vector4& color);

	void DrawSkyBox(const std::string& name, const Vector4& color) {
		DrawSkyBox(TextureManager::GetInstance()->GetTextureInfo(name),color);
	};

	/// <summary>
	/// ボックスの描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="name">テクスチャネーム</param>
	/// <param name="color">色</param>
	void DrawBox(const Transform& transform, const std::string& name, const Vector4& color) { DrawBox(transform, TextureManager::GetInstance()->GetTextureInfo(name), color); };
	
	void DrawBox(const Transform& transform, const Transform& uvTransform, const std::string& name, const Vector4& color) { DrawBox(transform, uvTransform, TextureManager::GetInstance()->GetTextureInfo(name), color); };

	/// <summary>
	/// ワイヤーフレームのボックスの描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="color">色</param>
	void DrawBoxWireFrame(const Transform& transform, const Vector3& size, const Vector4& color);

	void DrawPlaneWireFrame(Plane& plane);

	/// <summary>
	/// ワイヤーフレームのボックスの描画.
	/// </summary>
	/// <param name="aabb">AABB</param>
	/// <param name="color">色</param>
	void DrawBoxWireFrame(const AABB& aabb, const Vector4& color);

	/// <summary>
	/// ワイヤーフレームのボックスの描画.
	/// </summary>
	/// <param name="aao">AABB</param>
	/// <param name="color">色</param>
	void DrawBoxWireFrame(const OBB& obb, const Vector4& color);



	/// <summary>
	/// モデルの描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="modelInfo">モデルインフォ</param>
	/// <param name="color">色</param>
	void DrawModel(const Transform& transform, const ModelInfo& modelInfo, const Vector4& color,bool useTransparent);

	/// <summary>
	/// モデルの描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="name">モデルネーム</param>
	/// <param name="color">色</param>
	void DrawModel(const Transform& transform, const std::string& name, const Vector4& color, bool useTransparent) { DrawModel(transform, ModelManager::GetInstance()->GetModelInfo(name), color,useTransparent); };

	/// <summary>
	/// モデルの描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="model">モデル</param>
	void DrawModel(const Transform& transform, const Model* model, bool useTransparent);

	/// <summary>
	/// スプライトの描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="textureInfo">テクスチャインフォ</param>
	/// <param name="color">色</param>
	void DrawSprite(const Transform& transform,const TextureInfo& textureInfo, const Vector4& color);

	/// <summary>
	/// スプライトの描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="name">モデルネーム</param>
	/// <param name="color">色</param>
	void DrawSprite(const Transform& transform, const std::string& name, const Vector4& color) { DrawSprite(transform, TextureManager::GetInstance()->GetTextureInfo(name), color); };

	/// <summary>
	/// スプライトの描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="textureInfo">テクスチャインフォ</param>
	/// <param name="color">色</param>
	void DrawSprite(const Transform& transform,const Vector2& size,const TextureInfo& textureInfo, const Vector4& color);

	/// <summary>
	/// スプライトの描画.
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="name">モデルネーム</param>
	/// <param name="color">色</param>
	void DrawSprite(const Transform& transform, const Vector2& size, const std::string& name, const Vector4& color) { DrawSprite(transform,size, TextureManager::GetInstance()->GetTextureInfo(name), color); };

	/// <summary>
	/// テクスチャの一部(UV矩形)を切り抜いてスプライト描画する(フォントのグリフ描画等).
	/// </summary>
	/// <param name="transform">トランスフォーム(中心座標)</param>
	/// <param name="size">描画サイズ</param>
	/// <param name="textureInfo">テクスチャインフォ</param>
	/// <param name="color">色</param>
	/// <param name="uvLeftTop">UV左上(0~1)</param>
	/// <param name="uvRightBottom">UV右下(0~1)</param>
	void DrawSpriteRect(const Transform& transform, const Vector2& size, const TextureInfo& textureInfo, const Vector4& color, const Vector2& uvLeftTop, const Vector2& uvRightBottom);

	/// <summary>
	/// スプライトの描画(不完全).
	/// </summary>
	/// <param name="transform">トランスフォーム</param>
	/// <param name="sprite">スプライト</param>
	void DrawSprite(const Transform& transform,const Sprite& sprite);

	/// <summary>
	/// 背景(色変更可).
	/// </summary>
	/// <param name="color">色</param>
	void DrawBackGround(const Vector4& color);

	/// <summary>
	/// 背景.
	/// </summary>
	void DrawBackGround();

	void DrawShadow(const Transform& transform, const Model* model);
	void DrawShadow(const Transform& transform, const Model* model,const Vector4& color);

	void DrawShadow(const Transform& transform, const std::string& name, const Vector4& color) { DrawShadow(transform, ModelManager::GetInstance()->GetModelInfo(name), color); };
	void DrawShadow(const Transform& transform, const ModelInfo& modelInfo, const Vector4& color);

	void DrawLineAll();

	void ChangeUseDebugLine();

	// デバッグ用の線(DrawLineなど)を描画するか. "Game"ウィンドウのボタンでも切り替えられる.
	bool GetUseDebugLine() const { return useDebugLine_; };
	void SetUseDebugLine(bool isUse) { useDebugLine_ = isUse; };
private:
	/// <summary>
	/// 半径などで形が変わるPrimitive図形用に、メッシュを最大数分用意しておく.
	/// </summary>
	void CreateDynamicPrimitivePools();

	/// <summary>
	/// 描画に使うPrimitive図形のメッシュを取得する.
	/// 形が変わらない図形は1つを使い回し、形が変わる図形はプールから1つ取り出して頂点を書き直す.
	/// </summary>
	const PrimitiveMesh& AcquirePrimitiveMesh(PrimitiveType type, const PrimitiveParam& param);

	void CreateLine(ModelElement* newElement);

	/// <summary>
	/// 3D描画用のCBuffer(Material,TransformationMatrix)を1組取得する.
	/// </summary>
	ModelInstance* AcquireModelInstance();

	/// <summary>
	/// Rendererの設定(lightingType_,reflectionType_)を使ったマテリアルを作る.
	/// </summary>
	Material MakeMaterial(const Vector4& color, const Matrix4x4& uvTransform) const;

	/// <summary>
	/// 3Dの描画コマンドを積む(マテリアルをinstanceに書き込んでから描画する).
	/// </summary>
	void DrawMesh(ModelInstance* instance, const Material& material, const Microsoft::WRL::ComPtr<ID3D12Resource>& wvpResource,
		const D3D12_VERTEX_BUFFER_VIEW& vertexBufferView, const D3D12_INDEX_BUFFER_VIEW* indexBufferView,
		D3D12_GPU_DESCRIPTOR_HANDLE textureHandle, uint32_t drawCount);

	/// <summary>
	/// 球・箱・トーラスなど単体の形状を描画する(CBufferの取得〜描画まで).
	/// </summary>
	void DrawPrimitive(const Matrix4x4& worldMatrix, const Material& material,
		const D3D12_VERTEX_BUFFER_VIEW& vertexBufferView, const D3D12_INDEX_BUFFER_VIEW* indexBufferView,
		D3D12_GPU_DESCRIPTOR_HANDLE textureHandle, uint32_t drawCount);

	/// <summary>
	/// スプライトを描画する(DrawSprite共通).
	/// </summary>
	void DrawSpriteCommon(const Matrix4x4& worldMatrix, const VertexData* vertices, const Material& material, D3D12_GPU_DESCRIPTOR_HANDLE textureHandle);

	/// <summary>
	/// 箱の8頂点から12本の辺を描画する(DrawBoxWireFrame共通).
	/// </summary>
	void DrawBoxEdges(const Vector3 (&vertices)[8], const Vector4& color);

	/// <summary>
	/// 影の描画(DrawShadow(Model)共通).
	/// </summary>
	void DrawShadowModel(const Transform& transform, const Model* model, const Vector4* overrideColor);

	/// <summary>
	/// ModelInfo(ModelManagerのデータ)をそのまま描画する(DrawModel/DrawShadow共通).
	/// 全メッシュで行列は共通なので、TransformationMatrixは1つだけ書き込んで使い回す.
	/// </summary>
	void DrawModelInfo(const TransformationMatrix& matrix, const Matrix4x4& worldMatrix, const ModelInfo& modelInfo, const Vector4* overrideColor, bool useTransparent);

	/// <summary>
	/// Modelクラスを描画する(DrawModel/DrawShadow共通).
	/// </summary>
	void DrawModelInstance(const TransformationMatrix& matrix, const Matrix4x4& worldMatrix, const Model* model, const Vector4* overrideColor, bool useTransparent);

	// white_templateテクスチャのハンドル(テクスチャが無いメッシュ用).
	D3D12_GPU_DESCRIPTOR_HANDLE GetWhiteTextureHandle();
private:
	// Primitive図形.
	// 形が変わらない図形(Plane / Box / Sphere)は1つのメッシュを使い回す(初回使用時に作る).
	std::map<PrimitiveType, PrimitiveMesh> staticPrimitiveMeshes_;

	// 半径などで形が変わる図形(Torus / Ring / Cylinder)は、描画ごとに1つ取り出して頂点を書き直す.
	struct DynamicPrimitivePool {
		std::vector<std::unique_ptr<PrimitiveMesh>> meshes;
		uint32_t currentIndex = 0;
	};
	std::map<PrimitiveType, DynamicPrimitivePool> dynamicPrimitivePools_;
	// 1フレームに描画できる、形が変わる図形の数(種類ごと).
	const uint32_t maxDynamicPrimitiveNum = 128;

	// Model.
	std::vector<std::unique_ptr<ModelInstance>> modelInstances;
	uint32_t currentDrawModelIndex_;
	const uint32_t maxModelNum = 1280;

	// Sprite.
	std::vector<std::unique_ptr<SpriteInstance>> spriteInstances;
	uint32_t currentDrawSpriteIndex_;
	const uint32_t maxSpriteNum = 1280;

	const float kBackGroundTranslateZ = 100000.0f;

	std::unique_ptr<ModelElement> lineElement_;

	BlendMode blendMode_;

	LightingType lightingType_;

	ReflectionType reflectionType_;

	uint32_t currentDrawLineIndex_;
	const uint32_t maxLineNum_ = 100000;

	bool useDebugLine_ = false;
};

class TestParticle {
public:
	void Initialize(const ModelInfo& info, uint32_t numInstanced);

	void Draw(const Transform& transform) const;
private:
	uint32_t modelMax_;

	Material* materialData_;

	//TransformationMatrix* wvpData_;

	bool isVisible_;

	ModelData modelData_;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;

	//Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;

	VertexData* vertexData = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	Transform uvTransform_;

	BlendMode blendMode_;


	Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource_;

	TransformationMatrix* instancingData_ = nullptr;

	//static inline const uint32_t kNumInstance = 10;

	uint32_t numInstance_ = 10;

	TextureInfo textures_;

	D3D12_SHADER_RESOURCE_VIEW_DESC instancingSrvDesc{};

	D3D12_CPU_DESCRIPTOR_HANDLE instancingSrvHandleCPU;
	D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU;
};




class ModelSphere {
public:
	void Initialize(TextureInfo info);

	void Draw(const Transform& transform);

	void SetIsVisible(bool isVisible) { isVisible_ = isVisible; };

	bool GetIsVisible() { return isVisible_; };

	void ChangeTexture(const TextureInfo& info) { textureInfo_.textureSrvHandlesGPU = info.textureSrvHandlesGPU; };

	void SetColor(Vector4 color) { materialData_->color = color; };

	Vector4 GetColor() { return materialData_->color; };

	void SetLightingType(LightingType type) { materialData_->lightingType = static_cast<uint32_t>(type); };

	LightingType GetLightingType() { return static_cast<LightingType>(materialData_->lightingType); };
private:

	Material* materialData_ = nullptr;

	TransformationMatrix* wvpData_ = nullptr;

	bool isVisible_;

	const uint32_t kSubdivision_ = 16;

	TextureInfo textureInfo_;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_ = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_ = nullptr;

	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	BlendMode blendMode_;
};

class ModelBox {
public:
	void Initialize(const TextureInfo& info);
	void Initialize();

	void Draw(const Transform& transform);

	void SetIsVisible(bool isVisible) { isVisible_ = isVisible; };

	bool GetIsVisible() { return isVisible_; };

	void ChangeTexture(const TextureInfo& info) { modelData_.textureSrvHandlesGPU = info.textureSrvHandlesGPU; };

	void SetColor(Vector4 color) { materialData_->color = color; };

	Vector4 GetColor() { return materialData_->color; };

	void SetLightingType(LightingType type) { materialData_->lightingType = static_cast<uint32_t>(type); };

	LightingType GetLightingType() { return static_cast<LightingType>(materialData_->lightingType); };
private:

	Material* materialData_ = nullptr;

	TransformationMatrix* wvpData_ = nullptr;

	bool isVisible_;

	ModelData modelData_;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;

	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	Transform uvTransform_;

	BlendMode blendMode_;
};

/*
class Line {
public:
	static Line* GetInstance();

	void Initialize();

	void Draw(const Vector3& startVector3, const Vector3& endVector3, const Vector4& color);

	void ClearDrawIndex() { currentDrawLineIndex_ = 0; };
private:
	struct LineData {
		Material* materialData_ = nullptr;

		TransformationMatrix* wvpData_ = nullptr;

		VertexData* vertexData = nullptr;

		TextureInfo textureInfo_;

		Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;

		Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;

		Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;

		D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

		Transform uvTransform_;

		BlendMode blendMode_;
	};

	static inline const uint32_t kLineMax = 500;

	uint32_t currentDrawLineIndex_;

	std::array<LineData*, kLineMax> lineDatas_;
};
*/

class ModelTriangle {
public:
	void Initialize(TextureInfo info);

	void Draw(const Transform& transform);

	void SetIsVisible(bool isVisible) { isVisible_ = isVisible; };

	bool GetIsVisible() { return isVisible_; };

	void ChangeTexture(const TextureInfo& info) { textureInfo_.textureSrvHandlesGPU = info.textureSrvHandlesGPU; };

	void SetVertexPosition(const Vector3& topVertex, const Vector3& leftVertex, const Vector3& rightVertex);
	Vector3* GetVertexPosition();

	void SetColor(Vector4 color) { materialData_->color = color; };

	Vector4 GetColor() { return materialData_->color; };

	void SetLightingType(LightingType type) { materialData_->lightingType = static_cast<uint32_t>(type); };

	LightingType GetLightingType() { return static_cast<LightingType>(materialData_->lightingType); };

	void SetBlendMode(BlendMode blendMode) { blendMode_ = blendMode; };
private:

	Material* materialData_ = nullptr;

	TransformationMatrix* wvpData_ = nullptr;

	bool isVisible_;

	const uint32_t kSubdivision_ = 16;

	TextureInfo textureInfo_;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_ = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	VertexData* vertexData = nullptr;

	BlendMode blendMode_;
};

