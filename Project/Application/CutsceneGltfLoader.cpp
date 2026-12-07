#include "CutsceneGltfLoader.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace {
	/*=============================================================
	小さな計算用の関数.
	=============================================================*/
	struct Vec3 {
		float x, y, z;
	};

	Vec3 Cross(const Vec3& a, const Vec3& b) {
		return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
	}

	Vec3 Normalize(const Vec3& v) {
		const float length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
		if (length <= 1.0e-6f) {
			return v;
		}
		return { v.x / length, v.y / length, v.z / length };
	}

	Vec3 Scale(const Vec3& v, float s) {
		return { v.x * s, v.y * s, v.z * s };
	}

	// glTF(右手系) → エンジン(左手系). モデルの読み込みと同じく X を反転する.
	Vec3 ToEngine(const aiVector3D& v) {
		return { -v.x, v.y, v.z };
	}

	// エンジンの MakeRotateYMatrix を右から掛けたのと同じ回転(行ベクトル).
	Vec3 RotateY(const Vec3& v, float radian) {
		const float c = std::cos(radian);
		const float s = std::sin(radian);
		return { v.x * c + v.z * s, v.y, -v.x * s + v.z * c };
	}

	Vector3 ToVector3(const Vec3& v) {
		return { v.x, v.y, v.z };
	}

	/// <summary>
	/// 回転行列の各行(ローカルの X,Y,Z 軸のワールドでの向き)から、
	/// エンジンの Transform::rotate(MakeRotateX * MakeRotateY * MakeRotateZ)を求める.
	/// </summary>
	Vector3 RowsToEuler(const Vec3& row0, const Vec3& row1, const Vec3& row2) {
		const float sinY = std::clamp(-row0.z, -1.0f, 1.0f);
		const float y = std::asin(sinY);
		float x;
		float z;
		if (std::cos(y) > 1.0e-4f) {
			x = std::atan2(row1.z, row2.z);
			z = std::atan2(row0.y, row0.x);
		} else {
			// 真上・真下を向いている時(ジンバルロック). Z は 0 にする.
			x = std::atan2(-row2.y, row1.y);
			z = 0.0f;
		}
		return { x, y, z };
	}

	// 前のサンプルの角度に一番近くなるように 2π ずらす(補間で1周しないように).
	float UnwrapAngle(float angle, float previous) {
		const float twoPi = std::numbers::pi_v<float> *2.0f;
		while (angle - previous > std::numbers::pi_v<float>) {
			angle -= twoPi;
		}
		while (angle - previous < -std::numbers::pi_v<float>) {
			angle += twoPi;
		}
		return angle;
	}

	Vector3 UnwrapEuler(const Vector3& angle, const Vector3& previous) {
		return { UnwrapAngle(angle.x, previous.x), UnwrapAngle(angle.y, previous.y), UnwrapAngle(angle.z, previous.z) };
	}

	/*=============================================================
	アニメーションのサンプリング.
	=============================================================*/
	struct ChannelRef {
		const aiNodeAnim* channel = nullptr;
		double ticksPerSecond = 1.0;
	};

	aiVector3D SampleVector(const aiVectorKey* keys, unsigned int count, double tick, const aiVector3D& fallback) {
		if (count == 0) {
			return fallback;
		}
		if (tick <= keys[0].mTime) {
			return keys[0].mValue;
		}
		for (unsigned int i = 0; i + 1 < count; i++) {
			if (tick < keys[i + 1].mTime) {
				const double span = keys[i + 1].mTime - keys[i].mTime;
				const float t = span > 0.0 ? static_cast<float>((tick - keys[i].mTime) / span) : 1.0f;
				return keys[i].mValue + (keys[i + 1].mValue - keys[i].mValue) * t;
			}
		}
		return keys[count - 1].mValue;
	}

	aiQuaternion SampleQuaternion(const aiQuatKey* keys, unsigned int count, double tick, const aiQuaternion& fallback) {
		if (count == 0) {
			return fallback;
		}
		if (tick <= keys[0].mTime) {
			return keys[0].mValue;
		}
		for (unsigned int i = 0; i + 1 < count; i++) {
			if (tick < keys[i + 1].mTime) {
				const double span = keys[i + 1].mTime - keys[i].mTime;
				const float t = span > 0.0 ? static_cast<float>((tick - keys[i].mTime) / span) : 1.0f;
				aiQuaternion result;
				aiQuaternion::Interpolate(result, keys[i].mValue, keys[i + 1].mValue, t);
				return result.Normalize();
			}
		}
		return keys[count - 1].mValue;
	}

	class Sampler {
	public:
		explicit Sampler(const aiScene* scene) {
			for (unsigned int a = 0; a < scene->mNumAnimations; a++) {
				const aiAnimation* animation = scene->mAnimations[a];
				const double ticksPerSecond = animation->mTicksPerSecond != 0.0 ? animation->mTicksPerSecond : 1.0;
				for (unsigned int c = 0; c < animation->mNumChannels; c++) {
					const aiNodeAnim* channel = animation->mChannels[c];
					channels_[channel->mNodeName.C_Str()] = { channel, ticksPerSecond };
				}
			}
		}

		const ChannelRef* Find(const aiNode* node) const {
			auto it = channels_.find(node->mName.C_Str());
			return it != channels_.end() ? &it->second : nullptr;
		}

		const std::map<std::string, ChannelRef>& GetChannels() const { return channels_; };

		// time 秒の時のノードのローカル行列.
		aiMatrix4x4 LocalMatrix(const aiNode* node, float time) const {
			const ChannelRef* ref = Find(node);
			if (!ref) {
				return node->mTransformation;
			}

			aiVector3D restScale;
			aiQuaternion restRotate;
			aiVector3D restTranslate;
			node->mTransformation.Decompose(restScale, restRotate, restTranslate);

			const aiNodeAnim* channel = ref->channel;
			const double tick = static_cast<double>(time) * ref->ticksPerSecond;
			const aiVector3D scale = SampleVector(channel->mScalingKeys, channel->mNumScalingKeys, tick, restScale);
			const aiQuaternion rotate = SampleQuaternion(channel->mRotationKeys, channel->mNumRotationKeys, tick, restRotate);
			const aiVector3D translate = SampleVector(channel->mPositionKeys, channel->mNumPositionKeys, tick, restTranslate);
			return aiMatrix4x4(scale, rotate, translate);
		}

		// time 秒の時のノードのワールド行列(親をたどって掛ける).
		aiMatrix4x4 WorldMatrix(const aiNode* node, float time) const {
			if (!node) {
				return aiMatrix4x4();
			}
			return WorldMatrix(node->mParent, time) * LocalMatrix(node, time);
		}

		// ノードとその親たちのアニメーションの一番長い時間(秒).
		float ChainDuration(const aiNode* node) const {
			float duration = 0.0f;
			for (; node; node = node->mParent) {
				const ChannelRef* ref = Find(node);
				if (!ref) {
					continue;
				}
				const aiNodeAnim* channel = ref->channel;
				auto last = [&](double tick) { duration = (std::max)(duration, static_cast<float>(tick / ref->ticksPerSecond)); };
				if (channel->mNumPositionKeys > 0) { last(channel->mPositionKeys[channel->mNumPositionKeys - 1].mTime); }
				if (channel->mNumRotationKeys > 0) { last(channel->mRotationKeys[channel->mNumRotationKeys - 1].mTime); }
				if (channel->mNumScalingKeys > 0) { last(channel->mScalingKeys[channel->mNumScalingKeys - 1].mTime); }
			}
			return duration;
		}
	private:
		std::map<std::string, ChannelRef> channels_;
	};
}

bool CutsceneGltfLoader::Load(const std::string& filePath, const GltfCutsceneDesc& desc, const Vector3& bossBaseScale, std::vector<Sample>& outSamples) {
	outSamples.clear();

	Assimp::Importer importer;
	const aiScene* scene = importer.ReadFile(filePath.c_str(), 0);
	if (!scene || !scene->mRootNode || scene->mNumAnimations == 0) {
		return false;
	}

	Sampler sampler(scene);

	/*----- カメラのノードを探す -----*/
	const aiCamera* camera = nullptr;
	const aiNode* cameraNode = nullptr;
	if (!desc.cameraNodeName.empty()) {
		cameraNode = scene->mRootNode->FindNode(desc.cameraNodeName.c_str());
	} else if (scene->mNumCameras > 0) {
		cameraNode = scene->mRootNode->FindNode(scene->mCameras[0]->mName);
	}
	if (!cameraNode) {
		return false;
	}
	for (unsigned int i = 0; i < scene->mNumCameras; i++) {
		if (scene->mCameras[i]->mName == cameraNode->mName) {
			camera = scene->mCameras[i];
			break;
		}
	}
	// カメラのローカルでの位置・向き(glTF のカメラは -Z を向いている).
	const aiVector3D cameraPosition = camera ? camera->mPosition : aiVector3D(0.0f, 0.0f, 0.0f);
	const aiVector3D cameraLookAt = camera ? camera->mLookAt : aiVector3D(0.0f, 0.0f, -1.0f);
	const aiVector3D cameraUp = camera ? camera->mUp : aiVector3D(0.0f, 1.0f, 0.0f);

	/*----- ボスのノードを探す -----*/
	const aiNode* bossNode = nullptr;
	if (!desc.bossNodeName.empty()) {
		bossNode = scene->mRootNode->FindNode(desc.bossNodeName.c_str());
	} else {
		// アニメーションしているメッシュのノードを使う.
		for (const auto& [name, ref] : sampler.GetChannels()) {
			const aiNode* node = scene->mRootNode->FindNode(name.c_str());
			if (node && node->mNumMeshes > 0) {
				bossNode = node;
				break;
			}
		}
	}
	if (!bossNode) {
		return false;
	}

	/*----- サンプリング -----*/
	const float duration = (std::max)(sampler.ChainDuration(cameraNode), sampler.ChainDuration(bossNode));
	const float sampleRate = desc.sampleRate > 0.0f ? desc.sampleRate : 60.0f;
	const size_t sampleCount = static_cast<size_t>(std::ceil(duration * sampleRate)) + 1;
	outSamples.reserve(sampleCount);

	for (size_t i = 0; i < sampleCount; i++) {
		const float time = (std::min)(static_cast<float>(i) / sampleRate, duration);
		Sample sample;
		sample.time = time;

		/*----- カメラ -----*/
		{
			const aiMatrix4x4 world = sampler.WorldMatrix(cameraNode, time);
			const aiMatrix3x3 rotate(world);
			const aiVector3D position = world * cameraPosition;
			// 向き(前と上)をエンジンの座標にして、そこから回転を作る.
			const Vec3 forward = Normalize(ToEngine(rotate * cameraLookAt));
			const Vec3 up = Normalize(ToEngine(rotate * cameraUp));
			const Vec3 right = Normalize(Cross(up, forward));
			const Vec3 trueUp = Cross(forward, right);

			const float rootY = desc.rootRotateY;
			sample.camera.Initialize();
			sample.camera.translate = ToVector3(RotateY(ToEngine(position), rootY));
			sample.camera.rotate = RowsToEuler(RotateY(right, rootY), RotateY(trueUp, rootY), RotateY(forward, rootY));
		}

		/*----- ボス -----*/
		{
			const aiMatrix4x4 world = sampler.WorldMatrix(bossNode, time);
			aiVector3D scale;
			aiQuaternion rotate;
			aiVector3D position;
			world.Decompose(scale, rotate, position);

			// 回転行列の列 = ローカルの各軸. X反転(S*R*S)でエンジンの軸にする.
			const aiMatrix3x3 m = rotate.GetMatrix();
			const Vec3 axisX = Scale(ToEngine(aiVector3D(m.a1, m.b1, m.c1)), -1.0f);
			const Vec3 axisY = ToEngine(aiVector3D(m.a2, m.b2, m.c2));
			const Vec3 axisZ = ToEngine(aiVector3D(m.a3, m.b3, m.c3));

			const float rootY = desc.rootRotateY;
			sample.boss.Initialize();
			sample.boss.translate = ToVector3(RotateY(ToEngine(position), rootY));
			sample.boss.rotate = RowsToEuler(RotateY(axisX, rootY), RotateY(axisY, rootY), RotateY(axisZ, rootY));
			sample.boss.scale = desc.useBossScale
				? Vector3{ scale.x * desc.bossScaleMultiplier.x, scale.y * desc.bossScaleMultiplier.y, scale.z * desc.bossScaleMultiplier.z }
				: bossBaseScale;
		}

		// 角度が ±π をまたいで補間が1周しないようにする.
		if (!outSamples.empty()) {
			sample.camera.rotate = UnwrapEuler(sample.camera.rotate, outSamples.back().camera.rotate);
			sample.boss.rotate = UnwrapEuler(sample.boss.rotate, outSamples.back().boss.rotate);
		}

		outSamples.push_back(sample);
	}

	return !outSamples.empty();
}
