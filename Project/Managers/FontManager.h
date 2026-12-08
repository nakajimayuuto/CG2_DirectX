#pragma once
#include <string>
#include <vector>
#include <set>
#include <map>
#include <unordered_map>
#include <cstdint>

#include "TextureInfo.h"
#include "../Engine/Math/Vector2.h"
#include "../Engine/Math/Vector4.h"

// Release以外(Debug / Development)ではフォントファイルからアトラス画像を自動生成する.
// Releaseでは生成済みの画像(png)と情報(json)を読み込むだけ.
#if !defined(NDEBUG)
#define FONT_MANAGER_ENABLE_BAKE
#endif

/// <summary>
/// 文字揃え(行ごと).
/// </summary>
enum class TextAlign {
	kLeft,
	kCenter,
	kRight,
};

/// <summary>
/// 縦揃え(文字列全体).
/// </summary>
enum class TextVerticalAlign {
	kTop,    // positionのYが文字列の上端.
	kMiddle, // positionのYが文字列の縦中央.
	kBottom, // positionのYが文字列の下端.
};

/// <summary>
/// 文字の枠線(縁取り)の設定.
/// </summary>
struct TextOutline {
	float thickness = 2.0f;                  // 枠線の太さ(描画時のpx). 0以下なら枠線なし.
	Vector4 color = { 0.0f,0.0f,0.0f,1.0f }; // 枠線の色.
};

/// <summary>
/// 1文字分の情報(UV以外はすべてLoadFontで指定したpixelHeight基準のピクセル単位).
/// アトラス自体はpixelHeightの4倍の大きさでラスタライズされている.
/// </summary>
struct FontGlyph {
	Vector2 uvLeftTop;     // アトラス上のUV(左上).
	Vector2 uvRightBottom; // アトラス上のUV(右下).
	Vector2 size;          // グリフ画像の大きさ.
	Vector2 offset;        // ペン位置(ベースライン)からグリフ画像左上へのオフセット.
	float advance = 0.0f;  // 次の文字までの送り幅.
};

/// <summary>
/// フォント管理.
/// Debug/Development : ソースコード中の文字列リテラルで使われている文字を集め、
///                     フォントファイル(.ttf/.otf/.ttc)から文字画像(アトラス)を書き出す.
/// Release           : 書き出し済みのアトラス画像を読み込んで使う(フォントファイルは不要).
/// </summary>
class FontManager {
public:
	static FontManager* GetInstance();

	/// <summary>
	/// フォントを読み込む.
	/// Debug系ではベイク(必要な時だけ)→読み込み、Releaseでは生成済みファイルを読み込む.
	/// </summary>
	/// <param name="name">登録名(出力ファイル名にも使う)</param>
	/// <param name="fontFilePath">フォントファイルのパス(Debug系でのみ使用)</param>
	/// <param name="pixelHeight">基準となる文字の高さ(px). アトラスはこの4倍の大きさで生成される</param>
	/// <param name="faceIndex">.ttcの場合のフォント番号</param>
	void LoadFont(const std::string& name, const std::string& fontFilePath, float pixelHeight = 48.0f, int faceIndex = 0);

	/// <summary>
	/// 文字列を描画する.
	/// </summary>
	/// <param name="fontName">LoadFontで登録した名前</param>
	/// <param name="text">UTF-8の文字列("\n"で改行)</param>
	/// <param name="position">文字列の左上(揃えがCenter/Right, Middle/Bottomの時はその基準X/Y)</param>
	/// <param name="fontSize">描画する文字の高さ(px)</param>
	/// <param name="yBlank">行間に追加する隙間(px)</param>
	/// <param name="color">色</param>
	/// <param name="align">行ごとの横揃え</param>
	/// <param name="verticalAlign">文字列全体の縦揃え</param>
	void DrawString(const std::string& fontName, const std::string& text, const Vector2& position, float fontSize, float yBlank, const Vector4& color = { 1.0f,1.0f,1.0f,1.0f }, TextAlign align = TextAlign::kLeft, TextVerticalAlign verticalAlign = TextVerticalAlign::kTop);
	void DrawString(const std::string& fontName, const std::wstring& text, const Vector2& position, float fontSize, float yBlank, const Vector4& color = { 1.0f,1.0f,1.0f,1.0f }, TextAlign align = TextAlign::kLeft, TextVerticalAlign verticalAlign = TextVerticalAlign::kTop);
	void DrawString(const std::string& fontName, const std::string& text, const Vector2& position, float fontSize, const Vector4& color = { 1.0f,1.0f,1.0f,1.0f }, TextAlign align = TextAlign::kLeft, TextVerticalAlign verticalAlign = TextVerticalAlign::kTop) {DrawString(fontName,text,position,fontSize,0.0f,color,align,verticalAlign);};
	void DrawString(const std::string& fontName, const std::wstring& text, const Vector2& position, float fontSize, const Vector4& color = { 1.0f,1.0f,1.0f,1.0f }, TextAlign align = TextAlign::kLeft, TextVerticalAlign verticalAlign = TextVerticalAlign::kTop) {DrawString(fontName, text, position, fontSize, 0.0f, color, align, verticalAlign);};

	/// <summary>
	/// 枠線(縁取り)付きで文字列を描画する.
	/// 枠線は文字を枠線色で周囲にずらして描いた後、本体を上に重ねて作る.
	/// 1文字あたりのスプライト使用数 : 太さ2px以下は9枚、それより太いと17枚.
	/// </summary>
	/// <param name="outline">枠線の太さ・色</param>
	/// その他の引数はDrawStringと同じ.
	void DrawStringWithOutline(const std::string& fontName, const std::string& text, const Vector2& position, float fontSize, float yBlank, const TextOutline& outline, const Vector4& color = { 1.0f,1.0f,1.0f,1.0f }, TextAlign align = TextAlign::kLeft, TextVerticalAlign verticalAlign = TextVerticalAlign::kTop);
	void DrawStringWithOutline(const std::string& fontName, const std::wstring& text, const Vector2& position, float fontSize, float yBlank, const TextOutline& outline, const Vector4& color = { 1.0f,1.0f,1.0f,1.0f }, TextAlign align = TextAlign::kLeft, TextVerticalAlign verticalAlign = TextVerticalAlign::kTop);
	void DrawStringWithOutline(const std::string& fontName, const std::string& text, const Vector2& position, float fontSize, const TextOutline& outline, const Vector4& color = { 1.0f,1.0f,1.0f,1.0f }, TextAlign align = TextAlign::kLeft, TextVerticalAlign verticalAlign = TextVerticalAlign::kTop) { DrawStringWithOutline(fontName, text, position, fontSize, 0.0f, outline, color, align, verticalAlign); };
	void DrawStringWithOutline(const std::string& fontName, const std::wstring& text, const Vector2& position, float fontSize, const TextOutline& outline, const Vector4& color = { 1.0f,1.0f,1.0f,1.0f }, TextAlign align = TextAlign::kLeft, TextVerticalAlign verticalAlign = TextVerticalAlign::kTop) { DrawStringWithOutline(fontName, text, position, fontSize, 0.0f, outline, color, align, verticalAlign); };

	/// <summary>
	/// 文字列を描画した時の大きさを返す.
	/// </summary>
	/// <param name="yBlank">行間に追加する隙間(px). DrawStringと同じ値を渡す</param>
	Vector2 MeasureText(const std::string& fontName, const std::string& text, float fontSize, float yBlank = 0.0f);

	/// <summary>
	/// アトラスに必ず含める文字を追加する(外部データから読む文字列など).
	/// LoadFontより前に呼ぶこと。Releaseでは何もしない.
	/// </summary>
	void AddCharacters(const std::string& utf8Text);

	/// <summary>
	/// 文字列リテラルを探すフォルダ/拡張子を変更する(LoadFontより前に呼ぶ).
	/// 既定 : Application, Engine, Managers 以下の .cpp / .h / .hpp
	/// </summary>
	void SetSourceScanSettings(const std::vector<std::string>& directories, const std::vector<std::string>& extensions);

	/// <summary>
	/// 生成物の出力先フォルダ(既定 : Resources/Fonts/Generated).
	/// </summary>
	void SetOutputDirectory(const std::string& directory) { outputDirectory_ = directory; };

	bool HasFont(const std::string& name) const { return fonts_.find(name) != fonts_.end(); };

	// UTF-8 → UTF-32(不正なバイトは読み飛ばす).
	static std::u32string DecodeUtf8(const std::string& text);
	// UTF-32 → UTF-8.
	static std::string EncodeUtf8(const std::u32string& text);

private:
	struct FontData {
		std::string name;
		std::string fontFilePath;
		int faceIndex = 0;
		float pixelHeight = 48.0f;

		float ascent = 0.0f;
		float descent = 0.0f;
		float lineGap = 0.0f;
		float lineHeight = 0.0f;

		std::unordered_map<char32_t, FontGlyph> glyphs;
		TextureInfo textureInfo{};

		// ベイクを要求した文字一式(フォントに無い文字も含む).
		std::set<char32_t> requestedCharacters;
		// 実行中に見つかった文字(次回以降のベイクにも引き継ぐ).
		std::set<char32_t> extraCharacters;

		uint32_t textureRevision = 0;
	};

	FontManager() = default;
	~FontManager() = default;
	FontManager(const FontManager&) = delete;
	FontManager& operator=(const FontManager&) = delete;

	std::string GetPngPath(const std::string& name) const;
	std::string GetJsonPath(const std::string& name) const;

	// 文字列描画の本体(outlineがnullptrなら枠線なし).
	void DrawStringInternal(const std::string& fontName, const std::string& text, const Vector2& position, float fontSize, float yBlank, const Vector4& color, TextAlign align, TextVerticalAlign verticalAlign, const TextOutline* outline);

	// jsonと画像を読み込んでFontDataを作る.
	bool LoadGenerated(FontData& font);

#ifdef FONT_MANAGER_ENABLE_BAKE
	// ソースコードを走査して文字列リテラル中の文字を集める.
	void ScanSourceCharacters();
	static void ExtractStringLiterals(const std::string& source, std::set<char32_t>& out);

	// アトラスを生成して png / json を書き出す.
	bool Bake(FontData& font);

	// 既存のjsonが今回の設定・文字一式と一致するか.
	bool IsUpToDate(const FontData& font) const;

	// 描画しようとした文字のうちアトラスに無いものを追加してベイクし直す.
	void EnsureCharacters(FontData& font, const std::u32string& text);
#endif

private:
	std::map<std::string, FontData> fonts_;

	std::string outputDirectory_ = "Resources/Fonts/Generated";

	std::vector<std::string> scanDirectories_ = { "Application", "Engine", "Managers" };
	std::vector<std::string> scanExtensions_ = { ".cpp", ".h", ".hpp" };

	std::set<char32_t> scannedCharacters_;
	std::set<char32_t> additionalCharacters_;
	bool isScanned_ = false;
};
