#pragma once

#include "PaintSession.h"
#include "NormalFilter.h"
#include "GlowFilter.h"

// GlowingDrawing only chooses layer effects. Standard painting/history lives in PaintCore.
class PaintTool : public paintcore::PaintSession {
public:
    using paintcore::PaintSession::PaintSession;
    void setup();
    int addLayer(LayerType type, bool recordHistory = true);
	void toggleLayerVisiblityWidthHistory(int layerId);
    LayerFilter& getFilter(int layerId);
    GlowFilter* getGlowFilter(int layerId);
    GlowFilter* getSelectedGlowFilter();

    // Concrete member wrappers also keep ofxGui's listener member-pointer types unchanged.
    // ↑このコメントは誤りです
    // 現在のUndo／RedoボタンはPaintEditorがPaintSessionへ接続する。ここでは本体からの呼び出しを同じ履歴処理へ委譲する。
    void undo() { PaintSession::undo(); }
    void redo() { PaintSession::redo(); }
};
