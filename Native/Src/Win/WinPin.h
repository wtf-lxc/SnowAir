#pragma once
#include "AnnotHost.h"
#include "PinShake.h"
#include "../Image/AnimatedImage.h"

class ShapeText;
class ToolOcr;
struct OcrResult;
// 桌面钉图：AnnotHost 标注 + 拖移/缩放。框选阶段标注在 WinCap 上，不再 lockToCap。
// 非编辑态通过右键菜单锁定/编辑/关闭；编辑态用精简 ToolCap（确认保留矢量 / 取消回滚本轮）。
// 另含：右键菜单、双击缩略图、滚轮/拖边缩放、不透明度、变换、专注/置顶、识别文字。
class WinPin : public AnnotHost
{
public:
	~WinPin();
	static void init(int x, int y, int w, int h, const std::wstring& initialTool = L"", std::unique_ptr<ToolCap> toolCap = nullptr);
	static WinPin* initFromData(int x, int y, int w, int h, std::vector<BYTE>& data,
		const std::wstring& sourcePath = L"");
	static bool hasWindow();
	static void dispose();
	// 全局热键「恢复历史贴图」：按「历史记录 > 贴图」顺序，每次恢复下一条（新的在前），
	// 只读历史文件重新贴出，删记录 / 文件丢失 / 已在桌面上的跳过
	static void restoreLastClosed();
	// 全局热键「隐藏/显示贴图」：临时隐藏 / 放回全部贴图（不落盘，重启照常显示）
	static void toggleAllHidden();
	// 外观页改了贴图边框颜色 / 粗细 / 圆角后，让已经开着的贴图立即重绘
	static void refreshBorderAppearance();
	void layoutTools() override;
	void forwardKey(UINT key) override;
	void copyToClipboard();
	void saveToFile();
	void bindToolChrome();
	void raiseToolChrome();
	void setEditing(bool on);
	void finishEditing(bool apply);
	void toggleBorderVisible();
	// 同一张图已经贴在桌面上：不再新建，把它抬到最前并抖动提示
	void pulseDuplicate();
	bool isCompactPin() const;
	bool isEditing() const { return editing; }
	bool isBorderVisible() const { return borderVisible; }
	int getOpacityPercent() const { return opacityPercent; }
	// 编辑工具栏「透明度」按钮回写入口
	void setOpacityPercent(int percent);
	// AnnotHost 接口：供 ToolSub 的「透明度」属性栏读写画面不透明度
	int  pinOpacityPercent() const override { return getOpacityPercent(); }
	void setPinOpacityPercent(int percent) override { setOpacityPercent(percent); }
private:
	enum class ZoomMode { Direct, Crop };
	WinPin(int x, int y, int w, int h, const std::vector<BYTE>* data = nullptr, const std::wstring& initialTool = L"", std::unique_ptr<ToolCap> toolCap = nullptr);
	void captureEditBaseline();
	void restoreEditBaseline();
	void clearEditBaseline();
	void onCreated() override;
	void layout() override;
	void onMinMaxInfo(MINMAXINFO* mmi) override;
	void onDown(POINT pos, BOOL isRight);
	void onMove(POINT pos);
	void onUp(POINT pos, BOOL isRight);
	void onKey(UINT key);
	void onTimerCB(UINT id);
	void onClosed();
	BOOL setCursor() override;
	void applyEmptyToolCursor() override;
	void restoreWindowState(HWND foregroundBeforeDialog, const RECT& before);
	void applyWinSize();
	D2D1_SIZE_U getImgSize() const;
	void applyScale(float newScale, POINT anchor);
	void paintScaleTip(ID2D1DeviceContext* ctx);
	void refreshScaleTip();
	void refreshTip();                             // 按 tipKind 重建左下角胶囊文字（缩放 / 透明度共用）
	void showOpacityTip();
	void adjustOpacityByWheel(float space);        // 滚轮调透明度（5%/格，夹在 10%~100%）
	// 点击贴图会把贴图抬到置顶组最前，识别浮层会被压住 —— 每次激活后重新把浮层抬回来
	void raiseOcrPanel();
	// 把当前贴图（含标注）导出成临时 PNG，交给图片编辑器导入
	void importToImageEditor();
	bool sizePreviewOrigin(float& cx, float& cy, float& halfSpan) const override;
	bool annotRightClick() override;
	bool annotDoubleClick() override;
	bool annotEmptyToolDrag(POINT pos) override;
	void annotAfterEmptyToolUp() override;

	// —— 本次新增功能 ——
	void toggleLocked();
	void showContextMenu(POINT screenPt);          // 右键菜单
	void enterThumbnail(POINT cursorClientPos);    // 进入缩略图
	void exitThumbnail();                          // 退出缩略图
	void applyTopMost(bool on);
	// 被「置顶守护」拦下一次降级后，把压在贴图上面的识别浮层重新抬回来（见 TopMostGuard.h）
	void onTopMostReasserted();
	void setFocusMode(bool on);
	void rotateImage90(bool clockwise);
	void mirrorImage(bool horizontal);
	void applyImageTransform(int quarterTurns, bool flipH); // 烘焙标注 + 变换底图（quarterTurns: +1=顺时针90, -1=逆时针90, 0=不转）
	void setZoomMode(ZoomMode m);
	D2D1_RECT_F cropSourceRect(float& f) const;    // 取景源矩形（图像像素）+ 缩放因子
	int hitResizeEdges(POINT pos) const;           // 命中的边位（0=无）
	void refreshOcrPanel();
	// 叠层跟着窗口重新对齐：先收起，停手 200ms 后按新尺寸重建（复用定时器 102）。
	// 逐帧重建太贵（每个文本框一套 swap chain），滚轮缩放和拖边框改尺寸都走这里。
	void deferOcrRelayout();
	void toggleOcrPanel();
	// 后台识别完成回主线程：gen 对不上（又点了一次 / 贴图已关）就整条丢弃。
	void applyOcrResult(unsigned gen, OcrResult result, std::vector<BYTE> px, int w, int h);
	// 识别期间贴图可能被关掉：后台线程只带 HWND 回来，按句柄找回对象，拿不到就丢弃
	static WinPin* findByHwnd(HWND h);
	// —— 动图贴图（GIF / 动画 WebP / APNG）——
	void loadPinAnimation(const std::wstring& sourcePath);
	void applyPinAnimationFrame(size_t index);
	void startPinAnimationTimer();
	void pausePinAnimation();
	void resumePinAnimation();
	void stopPinAnimation();
	bool hasPinAnimation() const { return pinAnimation && pinAnimation->valid(); }
	// 在所有开着的贴图里找同一张图（尺寸 + 像素指纹都相同、且还没被标注过）：
	// 命中就返回它，调用方不再新建窗口。
	static WinPin* findDuplicate(int w, int h, uint64_t hash);
private:
	Ling::Canvas* canvas{ nullptr };
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> borderBrush;
	Microsoft::WRL::ComPtr<IDWriteTextLayout> scaleTip;
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushTipBg, brushTipText;
	Microsoft::WRL::ComPtr<ID2D1Layer> opacityLayer;
	Microsoft::WRL::ComPtr<ID2D1Layer> clipLayer;                    // 圆角裁剪层（边框开启且圆角>0）
	Microsoft::WRL::ComPtr<ID2D1RoundedRectangleGeometry> clipGeo;  // 与边框外缘一致的圆角形状
	float clipGeoW{ -1.f }, clipGeoH{ -1.f }, clipGeoRad{ -1.f };    // clipGeo 对应的窗口尺寸/圆角（变了才重建）
	bool isClosed{ false };
	bool dpiChanged{ false };
	bool editing{ false };
	std::unique_ptr<AnimatedImage::Animation> pinAnimation;
	size_t pinAnimFrame{ 0 };
	bool pinAnimPaused{ false };
	static constexpr UINT kPinAnimTimerId{ 104 };
	bool locked{ false };
	bool borderVisible{ true }; // 对齐当前始终画绿边；可用工具栏开关关闭
	// 另存为对话框收尾期间吞掉 Esc / 回车：取消对话框的按键会落到贴图上，导致贴图被误关
	ULONGLONG suppressKeysUntil{ 0 };
	// 对话框关闭后的短暂窗口：系统可能把取消点击回放到贴图上，这段内的按下直接忽略
	ULONGLONG suppressMouseUntil{ 0 };
	std::wstring pendingTool;
	// 进入编辑时的标注快照，取消时回滚
	size_t editBaselineSize{ 0 };
	std::vector<bool> editBaselineUndo;
	bool hasEditBaseline{ false };

	// —— 缩略图 ——
	bool thumbnail{ false };
	int preThumbX{ 0 }, preThumbY{ 0 }, preThumbW{ 0 }, preThumbH{ 0 };
	float preThumbScale{ 1.f };
	// —— 缩放模式 ——
	ZoomMode zoomMode{ ZoomMode::Direct };
	float cropScale{ 1.f };
	float cropCenterX{ -1.f }, cropCenterY{ -1.f };
	// 缩放中识别结果被暂时收起（只隐藏不销毁），停手后由定时器恢复（见 onTimerCB 的 102）
	bool ocrHiddenByZoom{ false };
	// 后台识别：ocrPending_ = 有一次识别在跑；ocrGen_ 换代让在途结果作废（取消 / 关窗）
	bool ocrPending_{ false };
	unsigned ocrGen_{ 0 };
	// —— 外观/状态 ——
	int opacityPercent{ 100 };
	float opacityWheelRemainder{ 0.f };
	int tipKind{ 0 };                 // 左下角胶囊内容：0 缩放百分比 / 1 透明度
	bool topMost{ true };
	bool focusMode{ false };
	bool hiddenByFocus{ false };
	// —— 拖边缩放 ——
	int edgeResize{ 0 };
	POINT edgeStartGlobal{ 0, 0 };
	int edgeStartX{ 0 }, edgeStartY{ 0 }, edgeStartW{ 0 }, edgeStartH{ 0 };
	float edgeStartScale{ 1.f };
	// —— 识别文字 ——
	std::unique_ptr<ToolOcr> toolOcr;
	// —— 重复贴图 ——
	uint64_t contentHash{ 0 };        // 底图像素指纹（0 = 未知，不参与重复判定）
	// 这张贴图在「历史记录 → 贴图」里的条目 id；删除历史记录后恢复热键不再恢复它
	std::wstring pinHistoryId;
	PinShake::State shakeState;       // 「重复」抖动提示
	static constexpr float kMinScale{ 0.08f };
};
