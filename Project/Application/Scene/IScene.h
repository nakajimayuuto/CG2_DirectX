#pragma once
enum class SceneName {
	kGameScene,
	kTitleScene,
	kTutorialScene,
};

class IScene {
public:
	virtual void Initialize() = 0;

	virtual void Update() = 0;

	virtual void Draw() = 0;
};