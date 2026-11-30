#pragma once

#include "OsdCompositor.h"
#include <atomic>
#include <thread>

namespace Gdiplus
{
	class Bitmap;
	class Graphics;
}

class CCommentWindow
{
public:
	static const int DEFAULT_LINE_COUNT = 14;
	static const int DEFAULT_LINE_DRAW_COUNT = 9999;
	static const int DISPLAY_DURATION = 4000;
	// 表示すべきコメントがないときウィンドウを非表示にするまでの猶予[秒]
	// (レイヤードウィンドウは被せているだけでもそれなりのコストがかかるため)
	static const int AUTOHIDE_DELAY = 10;
	static const int FONT_SMALL_RATIO = 75;
	// テクスチャ用ビットマップの幅の最小値(メモリや局所参照性の面で十分小さな値)
	static const int TEXTURE_BITMAP_WIDTH_MIN = 640;
	enum CHAT_POSITION {
		CHAT_POS_DEFAULT,
		CHAT_POS_SHITA,
		CHAT_POS_UE,
	};
	enum CHAT_SIZE {
		CHAT_SIZE_DEFAULT,
		CHAT_SIZE_SMALL,
	};
	enum CHAT_ALIGN {
		CHAT_ALIGN_CENTER,
		CHAT_ALIGN_LEFT,
		CHAT_ALIGN_RIGHT,
	};
	bool Initialize(HINSTANCE hinst, bool *pbEnableOsdCompositor, bool bSetHookOsdCompositor);
	void Finalize();
	CCommentWindow();
	~CCommentWindow();
	bool Create(HWND hwndParent);
	void Destroy();
	void SetStyle(LPCTSTR fontName, LPCTSTR fontNameMulti, LPCTSTR fontNameEmoji, bool bBold, bool bAntiAlias,
	              int fontOutline, bool bUseOsdCompositor, bool bUseTexture, bool bUseDrawingThread);
	void SetCommentSize(int size, int sizeMin, int sizeMax, int lineMargin);
	void SetAsciiArtFontEnabled(bool enable) { bAsciiArtFontEnabled_ = enable; }
	bool IsAsciiArtFontEnabled() const { return bAsciiArtFontEnabled_; }
	void SetDrawLineCount(int lineDrawCount);
	int GetDisplayDuration() const { return displayDuration_; }
	void SetDisplayDuration(int duration);
	BYTE GetOpacity() const { return opacity_; }
	void SetOpacity(BYTE opacity);
	void SetCommentHighlight(bool commentHighligh);
	void SetVideoOnly(bool bVideoOnly);
	void SetDebugFlags(int debugFlags);
	void OnParentMove();
	void OnParentSize();
	void AddChat(LPCTSTR text, COLORREF color, CHAT_POSITION position, CHAT_SIZE size = CHAT_SIZE_DEFAULT, bool bSelfComment = false,
	             CHAT_ALIGN align = CHAT_ALIGN_CENTER, bool bInsertLast = false, BYTE backOpacity = 0, int delay = 0) {
		AddChat(text, color, position, size, bSelfComment, false, align, bInsertLast, backOpacity, delay);
	}
	void AddChat(LPCTSTR text, COLORREF color, CHAT_POSITION position, CHAT_SIZE size, bool bSelfComment, bool bAsciiArt,
	             CHAT_ALIGN align = CHAT_ALIGN_CENTER, bool bInsertLast = false, BYTE backOpacity = 0, int delay = 0);
	void AddChat(LPCTSTR text, COLORREF color, COLORREF shadowColor, CHAT_POSITION position, CHAT_SIZE size = CHAT_SIZE_DEFAULT,
	             CHAT_ALIGN align = CHAT_ALIGN_CENTER, bool bInsertLast = false, BYTE backOpacity = 0, int delay = 0, bool bSelfComment = false, bool bAsciiArt = false);
	void ScatterLatestChats(int duration);
	void ClearChat();
	void Forward();
	void Forward(int duration);
	void Update();
	void UpdateAsync();
	bool IsCreated() const { return hwnd_ != nullptr; }
	void OnFilterGraphInitialized(IGraphBuilder *pGraphBuilder) { osdCompositor_.OnFilterGraphInitialized(pGraphBuilder); }
	void OnFilterGraphFinalize(IGraphBuilder *pGraphBuilder) { osdCompositor_.OnFilterGraphFinalize(pGraphBuilder); }
private:
	enum class ArtFont { None, Fixed, Proportional };
	struct CHAT {
		DWORD pts;
		DWORD count;
		int line;
		BYTE colorB;
		BYTE colorG;
		BYTE colorR;
		BYTE colorA;
		BYTE shadowColorB;
		BYTE shadowColorG;
		BYTE shadowColorR;
		CHAT_POSITION position;
		bool bSmall;
		BYTE alignFactor;
		bool bInsertLast;
		bool bMultiLine;
		ArtFont artFont = ArtFont::None;
		bool bDrew;
		int currentDrawWidth;
		int currentDrawHeight;
		tstring text;
		bool bSelfComment;
	};
	struct TEXTURE {
		bool bUsed;
		bool bSmall;
		RECT rc;
		BYTE colorB;
		BYTE colorG;
		BYTE colorR;
		BYTE colorA;
		BYTE shadowColorB;
		BYTE shadowColorG;
		BYTE shadowColorR;
		tstring text;
		bool IsMatch(const CHAT &c) const {
			return c.colorB == colorB &&
			       c.colorG == colorG &&
			       c.colorR == colorR &&
			       c.colorA == colorA &&
			       c.shadowColorB == shadowColorB &&
			       c.shadowColorG == shadowColorG &&
			       c.shadowColorR == shadowColorR &&
			       c.bSmall == bSmall &&
			       c.text == text;
		}
		void AssignAttributes(const CHAT &c) {
			colorB = c.colorB;
			colorG = c.colorG;
			colorR = c.colorR;
			colorA = c.colorA;
			shadowColorB = c.shadowColorB;
			shadowColorG = c.shadowColorG;
			shadowColorR = c.shadowColorR;
			bSmall = c.bSmall;
			text = c.text;
		}
	};
	bool AllocateWorkBitmap(int width, int height, bool *pbRealloc);
	bool GetParentDisplayRect(RECT *pRect) const;
	bool IsParentSized();
	bool HasChats();
	void UpdateLayeredWindow();
	void Present(SIZE *size = nullptr);
	void DrawingThread();
	void UpdateChat();
	static BOOL CALLBACK UpdateCallback(void *pBits, const RECT *pSurfaceRect, int pitch, void *pClientData);
	void DrawChat(Gdiplus::Graphics &g, int width, int height, RECT *prcUnused, RECT *prcUnusedWoShita, bool *pbHasFirstDrawShita);
	static LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

	HINSTANCE hinst_;
	ULONG_PTR gdiplusToken_;
	bool bSse2Available_;
	HWND hwnd_;
	HWND hwndParent_;
	HBITMAP hbmWork_;
	void *pBits_;
	HDC hdcWork_;
	// 描画状態とGDIオブジェクトの排他制御
	std::recursive_mutex drawingLock_;
	std::thread drawingThread_;
	CAutoResetEvent drawingEvent_;
	std::atomic_bool bQuitDrawingThread_;
	bool bAsyncUpdate_;
	bool bDrawingReady_;
	DWORD forwardTick_;
	int commentSizeMin_;
	int commentSizeMax_;
	int lineCount_;
	double lineDrawCount_;
	double fontScale_;
	double fontSmallScale_;
	TCHAR fontName_[LF_FACESIZE];
	TCHAR fontNameMulti_[LF_FACESIZE];
	TCHAR fontNameEmoji_[LF_FACESIZE];
	bool bAsciiArtFontEnabled_ = true;
	int fontStyle_;
	bool bAntiAlias_;
	BYTE opacity_;
	int fontOutline_;
	int displayDuration_;
	DWORD rts_;
	DWORD chatCount_;
	int currentWindowWidth_;
	std::list<CHAT> chatList_;
	std::list<CHAT> chatPoolList_;
	// 追加待ちリストとコメント受付時に参照する状態の排他制御
	std::recursive_mutex chatLock_;
	int autoHideCount_;
	int parentSizedCount_;
	RECT rcParent_;
	RECT rcOsdSurface_;
	COsdCompositor osdCompositor_;
	bool bUseOsd_;
	bool bShowOsd_;
	bool bUseTexture_;
	bool bUseDrawingThread_;
	bool bVideoOnly_;
	Gdiplus::Bitmap *pTextureBitmap_;
	Gdiplus::Graphics *pgTexture_;
	int currentTextureHeight_;
	std::list<TEXTURE> textureList_;
	RECT rcUnused_;
	RECT rcUnusedWoShita_;
	RECT rcUnusedIntersect_;
	RECT rcDirty_;
	bool bForceRefreshDirty_;
	int debugFlags_;
	bool hideCommentHighlight_;
};
