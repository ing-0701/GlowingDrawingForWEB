#pragma once

#include "ofMain.h"
#include "ofxGui.h"

#include "PaintLayer.h"
#include "LayerFilter.h"
#include "LayerList.h"

#include <memory>
#include <vector>
#include <functional>

enum class LayerUiActionType {
	None,
	Select,
	AddNormal,
	AddGlow,
	Move,
	Delete,
	ToggleVisibility
};

struct LayerUiAction {
	LayerUiActionType type = LayerUiActionType::None;
	int layerId = 0;
	int destinationIndex = -1;
};

class Ui {
public:
	Ui(int mainWidth);

	void drawLayerPanel(
		const std::vector<std::unique_ptr<paintcore::Layer>> & layers,
		int selectedLayerId,
		const std::function<LayerType(int)>& getLayerType);

	LayerUiAction pressLayerPanel(
		int x,
		int y,
		const std::vector<std::unique_ptr<paintcore::Layer>> & layers);

	bool isOverLayerList(int x, int y) const;
	void scrollLayerPanel(float scrollY, int layerCount);
	LayerUiAction releaseLayerPanel(
		int x,
		int y,
		int layerCount);

#ifndef __EMSCRIPTEN__
	ofxFloatSlider layerOpacity;
	ofxFloatSlider glowSigma;
	ofxFloatSlider glowStrength;
	ofxFloatSlider glowPeriod;

	bool glowControlsEnabled = false;
	void drawGlowControls();
#endif // __EMSCRIPTEN__


private:
	ofRectangle layerAddRect;

    bool layerMenuOpen = false;

	static constexpr int visibleLayerCount = 4;
	static constexpr float layerRowHeight = 40.0f;

	ofRectangle getLayerRowRect(int visibleRow) const;
	ofRectangle getLayerDeleteRect(int visibleRow) const;
	ofRectangle getLayerVisibilityRect(int visibleRow) const;

	paintcoreui::LayerList layerList;
};
