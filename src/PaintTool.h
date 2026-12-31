#pragma once

#include "PaintSession.h"
#include "NormalFilter.h"
#include "GlowFilter.h"

class PaintTool : public paintcore::PaintSession {
public:
    using paintcore::PaintSession::PaintSession;
    void setup();
    int addLayer(LayerType type);
    LayerFilter& getFilter(int layerId);
    GlowFilter* getGlowFilter(int layerId);
    GlowFilter* getSelectedGlowFilter();

    // 現在のUndo／RedoボタンはPaintEditorがPaintSessionへ接続する。ここでは本体からの呼び出しを同じ履歴処理へ委譲する。
    void undo() { PaintSession::undo(); }
    void redo() { PaintSession::redo(); }
};
