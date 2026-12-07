#pragma once
#include <array>
#include <string>
#include <vector>
#include <random>
#include "Satlib.h"

/// <summary>
/// 強化項目の名前(この値で強化数値を管理する).
/// 項目を増やす時はkCountより前に追加して、UpgradeManager::InitializeでCreateDataを呼ぶ.
/// </summary>
enum class UpgradeName {
	//kAttack,      // 攻撃力.
	//kAttackSpeed, // 攻撃速度.
	//kMoveSpeed,   // 移動速度.
	//kMaxHP,       // 最大HP.
	//kDefense,     // 防御力.
	//kGoldBonus,   // 財貨獲得量.

	// LV (レベルアップ時に1貰えるポイントで取得する。効果量大きくてもええやろ)
	kPlayerRate, // 攻撃速度,完.
	kPlayerBullets, // 弾数増加,完.
	kPlayerDamageScale, // ダメージの倍率,完.
	kPlayerMaxHP, // 最大体力,完.
	kPlayerMoveSpeed, // 移動速度,完.
	kHPAbsorption, // 敵撃破時にHPを回復,完.
	//kHealIncreesed, // 回復力上昇,完.
	kGrazeAbsorption, // 敵にかすりでダメージを与えられる,完.
	
	// Gold ()
	kPlayerGrazeArea, // かすりエリア,完.
	kPlayerGrazeDamage, // かすりダメージ,完.
	kGrazeHeal, // かすり回復,完.
	kEnemyBullets, // 敵弾数増加,完.
	kEnemyBulletSpeedDown, // 敵の弾速低下,完.
	kEnemyDamage, // 敵攻撃力,完.
	kEnemyRadian, // 拡散時の角度,完.
	kEnemyLevelUp, // ゴールド獲得効率上昇&&敵のHP上昇,完.
	kEnemySpawnMax, // 敵の出現するまでの時間


	kCount,
};

/// <summary>
/// 財貨のタイプ.
/// </summary>
enum class GoldType {
	kGold, // 財貨A(選択画面の上の段).
	kXP, // 財貨B(選択画面の下の段).

	kCount,
};

/// <summary>
/// ローグライクの強化数値の管理.
/// </summary>
class UpgradeManager {
public:
	/// <summary>
	/// 1項目分のデータ.
	/// </summary>
	struct UpgradeData {
		std::string name;              // 項目の名前.
		std::string descriptionName;       // 説明での項目の名前.
		std::string description;       // 説明.
		GoldType type = GoldType::kGold;  // 強化に使う財貨のタイプ.
		int level = 0;                 // 現在のレベル.
		int maxLevel = 0;              // 最大レベル.
		std::vector<float> percents;   // レベルごとの数値の%(要素数 = maxLevel + 1、[0]はレベル0).
		std::vector<int> costs;        // レベルごとの強化に必要な財貨(要素数 = maxLevel、[n]はレベルn→n+1).
		// 強化幅を表示する時に数値の後ろにつける言葉(既定は"%"。例 : "発", "度", "秒").
		std::string valueSuffix = "%";
		// 説明の欄に上昇率(効果の数値)を表示するか.
		bool isShowValue = true;
		bool isCreated = false;
	};

public:
	static UpgradeManager* GetInstance();

	// 項目のデータを作る(ApplicationのLoadDatasの後で一度だけ呼ぶ).
	void Initialize();
	// レベル・所持財貨・選択状態をリセットする(ゲーム開始時).
	void DataClear();
	// 選択画面の操作(isActive_がtrueの時だけ).
	void Update();
	// 選択画面の描画(isActive_がtrueの時だけ).
	void Draw();

	// 選択画面を開く/閉じる(どちらも下からのEasing付き. Easing中はゲームの時間が止まり、選択はできない).
	void ChangeUIActive();
	// Easingせずにすぐ閉じる(ボス撃破演出の開始時など).
	void CloseImmediately();
	// 選択画面が出ているか(開く/閉じるEasingの途中も含む).
	bool GetIsActive() const { return isActive_; };

	/// <summary>
	/// 項目のデータを作る(1レベルごとに一定量ずつ増える版).
	/// </summary>
	/// <param name="upgrade">項目</param>
	/// <param name="name">選択画面に出す名前</param>
	/// <param name="description">説明("\n"で改行)</param>
	/// <param name="type">強化に使う財貨のタイプ</param>
	/// <param name="maxLevel">最大レベル</param>
	/// <param name="percentPerLevel">1レベルごとに増える数値(%)</param>
	/// <param name="baseCost">レベル0→1に必要な財貨</param>
	/// <param name="costPerLevel">1レベルごとに増える必要財貨</param>
	void CreateData(UpgradeName upgrade, const std::string& name, const std::string& descriptionName, const std::string& description, GoldType type,
		int maxLevel, float percentPerLevel, int baseCost, int costPerLevel);

	/// <summary>
	/// 項目のデータを作る(レベルごとに数値を直接指定する版).
	/// </summary>
	/// <param name="percents">レベル1,2,3...の時の数値(%)。要素数が最大レベルになる</param>
	/// <param name="costs">レベル0→1,1→2...に必要な財貨。percentsと同じ要素数</param>
	void CreateData(UpgradeName upgrade, const std::string& name, const std::string& descriptionName, const std::string& description, GoldType type,
		const std::vector<float>& percents, const std::vector<int>& costs);

	/// <summary>
	/// 強化幅の表示を「数値 + 後ろにつける言葉」にする(CreateDataの後で呼ぶ).
	/// 既定は"%"表示. 例 : SetValueSuffix(UpgradeName::kEnemyBullets, "発") → "+2発".
	/// 空文字にすると数値だけを表示する.
	/// </summary>
	void SetValueSuffix(UpgradeName upgrade, const std::string& suffix);

	/// <summary>
	/// 説明の欄に上昇率(「効果 +10% -> +20%」の行)を表示するかを設定する(CreateDataの後で呼ぶ).
	/// 既定は表示する. 数値に意味が無い項目(一度きりの能力など)はfalseにする.
	/// </summary>
	void SetIsShowValue(UpgradeName upgrade, bool isShow);
	bool GetIsShowValue(UpgradeName upgrade) const { return GetData(upgrade).isShowValue; };

	/*=============================================================
	取得.
	=============================================================*/
	const UpgradeData& GetData(UpgradeName upgrade) const { return datas_[Index(upgrade)]; };
	const std::string& GetName(UpgradeName upgrade) const { return GetData(upgrade).name; };
	const std::string& GetDescription(UpgradeName upgrade) const { return GetData(upgrade).description; };
	int GetLevel(UpgradeName upgrade) const { 
		return GetData(upgrade).level; 
	};
	int GetMaxLevel(UpgradeName upgrade) const { return GetData(upgrade).maxLevel; };
	bool IsMaxLevel(UpgradeName upgrade) const { return GetLevel(upgrade) >= GetMaxLevel(upgrade); };
	// 現在のレベルの数値(%). 例 : 20.0f → +20%.
	float GetPercent(UpgradeName upgrade) const;
	// 現在のレベルの倍率. 例 : +20% → 1.2f.
	float GetRate(UpgradeName upgrade) const { return 1.0f + GetPercent(upgrade) / 100.0f; };
	// 次のレベルに上げるのに必要な財貨(最大レベルなら-1).
	int GetCost(UpgradeName upgrade) const;
	void SetUpgradeLevel(UpgradeName upgrade, uint32_t level) { datas_[Index(upgrade)].level = level; };

	void SetLevel3() {
		for (auto& data : datas_) {
			data.level = 3;
		}
	};

	/*=============================================================
	財貨.
	=============================================================*/
	int GetGold(GoldType type) const { return golds_[Index(type)]; };
	void AddGold(GoldType type, int amount);

	// 財貨を使ってレベルを1上げる(足りない/最大レベルならfalse).
	bool LevelUp(UpgradeName upgrade);

	void AddPlayerHeal(float playerHeal) { currentPlayerHeal_ += playerHeal; };
	void SetPlayerHeal(float playerHeal) { currentPlayerHeal_ = playerHeal; }
	float GetPlayerHeal() { return currentPlayerHeal_; }
private:
	UpgradeManager() = default;
	~UpgradeManager() = default;
	UpgradeManager(const UpgradeManager&) = delete;
	UpgradeManager& operator=(const UpgradeManager&) = delete;

	static size_t Index(UpgradeName upgrade) { return static_cast<size_t>(upgrade); };
	static size_t Index(GoldType type) { return static_cast<size_t>(type); };

	// 選択画面に出す項目を財貨のタイプごとに選び直す(ゲーム開始時のみ).
	void RollChoices();
	// 購入した枠([row][column])をランダムな項目に置き換える.
	void ReplaceChoice(size_t row, size_t column);
	// ロックされていない枠をランダムな項目に選び直す(ゴールドを消費. 足りない/選び直す枠が無ければfalse).
	bool Reroll();
	// 現在のリロールに必要なゴールド.
	int GetRerollCost() const { return kRerollBaseCost + kRerollCostPerCount * rerollCount_; };
	// 枠([row][column])がロックされているか.
	bool IsLocked(size_t row, size_t column) const;
	// カーソルが項目のある位置を指すように直す.
	void ClampCursor();
	// 選択中の項目(無ければkCount).
	UpgradeName GetSelected() const;

	// 入力(キーボード + パッド).
	bool TriggerLeft() const;
	bool TriggerRight() const;
	bool TriggerUp() const;
	bool TriggerDown() const;
	bool TriggerDecide() const;
	bool PressDecide() const;
	bool TriggerCancel() const;
	bool TriggerLock() const;
	bool TriggerReroll() const;

private:
	float currentPlayerHeal_;
	float currentGameTimeSpeed_;

	static inline const float kYBlank = 16.0f;
	static inline const int kColumnNum_ = 3; // 1段に並べる項目の数.
	static inline const size_t kRowNum_ = static_cast<size_t>(GoldType::kCount);

	std::array<UpgradeData, static_cast<size_t>(UpgradeName::kCount)> datas_{};
	std::array<int, static_cast<size_t>(GoldType::kCount)> golds_{};

	// 選択画面に並んでいる項目([段][列]、段 = 財貨のタイプ).
	std::array<std::vector<UpgradeName>, kRowNum_> choices_{};
	// 枠ごとのロック状態(choices_と同じ並び. ロック中の枠はリロールで変わらない).
	std::array<std::vector<bool>, kRowNum_> locks_{};

	// リロール(ゴールドを消費し、1回ごとに必要ゴールドが増える).
	static inline const int kRerollBaseCost = 50;
	static inline const int kRerollCostPerCount = 10;
	int rerollCount_ = 0;

	int cursorRow_ = 0;
	int cursorColumn_ = 0;

	bool isActive_ = false;
	// 開いた時に決定ボタンが押されていたら、離されるまで決定を受け付けない.
	bool isWaitDecideRelease_ = false;

	// 選択画面の状態(開く/閉じる時は下からEasingする).
	enum class UIState {
		kClosed,  // 閉じている.
		kOpening, // 下から出てくる途中(選択できない).
		kOpen,    // 選択できる.
		kClosing, // 下へ戻っていく途中(選択できない).
	};
	UIState uiState_ = UIState::kClosed;
	float uiEaseTimer_ = 0.0f;
	static inline const float kUIOpenTime = 0.4f;
	static inline const float kUICloseTime = 0.3f;
	// 画面の下の外(UI全体をこれだけ下にずらした所から出てくる).
	static inline const float kUIHiddenOffsetY = 760.0f;
	// 今のEasingでのUI全体の下へのずれ.
	float GetUIOffsetY() const;
	// 閉じ終わった時の処理(ゲームの時間を戻す).
	void FinishClose();

	std::mt19937 randomEngine_{ std::random_device{}() };

	/*=============================================================
	レイアウト(UI座標 : 画面の中心が(0,0)、右が+X、下が+Y、px).
	=============================================================*/
	Vector2 uiCenter_ = { 0.0f,0.0f };           // UI全体(項目 + 説明)の中心.
	Vector2 cellSize_ = { 220.0f,330.0f };       // 項目1つの大きさ(次のLvの行を入れるため少し高め).
	float cellSpace_ = 20.0f;                    // 項目同士の間隔.
	float descriptionSpace_ = 30.0f;             // 項目と説明の間隔.
	float descriptionWidth_ = 450.0f;            // 説明の幅.
	float fontSize_ = 36.0f;
	float descriptionFontSize_ = 28.0f;          // 効果の説明文だけ少し小さくする.
	float descriptionYBlank_ = 8.0f;             // 効果の説明文の行間.
	float shopGuideFontSize_ = 22.0f;            // ショップの操作説明.
	float descriptionLineSpace_ = 12.0f;         // 説明の欄の中の段落の間隔.

	Vector4 selectColor_ = { 1.0f,1.0f,0.0f,1.0f }; // 選択中の文字の色(黄).
	Vector4 normalColor_ = { 1.0f,1.0f,1.0f,1.0f }; // それ以外の文字の色(白).
	Vector4 backgroundColor_ = { 0.0f,0.0f,0.0f,1.0f };
	Vector4 lockedTextColor_ = { 0.33f,0.3f,0.3f,1.0f }; // ロック中の文字の色(灰).
	Vector4 lockedFrameColor_ = { 0.3f,0.3f,0.3f,1.0f };   // ロック中の枠線の色(灰).
	Vector4 lockedBackgroundColor_ = { 0.0f,0.0f,0.0f,1.0f }; // ロック中の背景の色(黒).
	Vector2 lockIconSize_ = { 56.0f,56.0f };               // ロックアイコンの大きさ.
	float lockIconBottomMargin_ = -16.0f;                   // 項目の下端からロックアイコンまでの余白.
};
