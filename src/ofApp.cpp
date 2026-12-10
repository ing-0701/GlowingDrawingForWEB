#include "ofApp.h"

#ifdef __EMSCRIPTEN__ //以下#endifまで、emscriptenでビルドするときのみ有効
	#include <emscripten.h>

EM_JS(int, getBackgroundColor, (), {
	return window['paintBackgroundColor'] ?? 0xffffff;
})

EM_JS(int, getPaintColor, (), {
	return window['paintColor'] ?? 0;
})

EM_JS(double, getPenSize, (), {
	return window['paintPenSize'] ?? 0.1;
})

EM_JS(double, getPenAlpha, (), {
	return window['paintPenAlpha'] ?? 1;
})

EM_JS(double, getEraserSize, (), {
	return window['paintEraserSize'] ?? 0.1;
})

EM_JS(double, getEraserAlpha, (), {
	return window['paintEraserAlpha'] ?? 1;
})

EM_JS(int, getPenMode, (), {
	const value = window['paintPenMode'];

	if (typeof value === 'boolean') {
		return value ? 1 : 0;
	}

	return 1;
})

// Reactが積んだ命令を先頭から1件取り出す。付随するIDや値は後続のgetPaintCommand系関数で読む。
EM_JS(int, takePaintCommand, (), {
	const commands = window['paintCommands'];

	window['paintCommandLayerId'] = 0;
	window['paintCommandTargetLayerId'] = 0;
	window['paintCommandValue'] = 0;

	if (!commands || commands.length === 0) {
		return 0;
	}

	const command = commands.shift();

	if (command === 'undo') return 1;
	if (command === 'redo') return 2;
	if (command === 'deleteAll') return 3;
	if (command === 'addNormal') return 4;
	if (command === 'addGlow') return 5;

	// commandがnullでなく、object型の場合
	if (command && typeof command === 'object') {
		// 整数か？0じゃないか？
		if (!Number.isInteger(command.layerId) || command.layerId <= 0) {
			return 0;
		}

		window['paintCommandLayerId'] = command.layerId;

		if (command.type === 'toggleLayerVisibility') return 12;

		if (command.type === 'setLayerOpacity') {
			if (!Number.isFinite(command.value)) return 0;
			window['paintCommandValue'] = command.value;
			return 13;
		}

		if (command.type === 'setGlowParameter') {
			// 値が有限か判定
			if (!Number.isFinite(command.value)) {
				return 0;
			}

			window['paintCommandValue'] = command.value;

			if (command.parameter === 'sigma') return 9;
			if (command.parameter === 'strength') return 10;
			if (command.parameter === 'period') return 11;

			return 0;
		}

		if (command.type === 'selectLayer') return 6;
		if (command.type === 'deleteLayer') return 7;

		if (command.type === 'moveLayer') {
			if (!Number.isInteger(command.targetLayerId)
				|| command.targetLayerId <= 0) {
				return 0;
			}

			window['paintCommandTargetLayerId'] = command.targetLayerId;

			return 8;
		}
	}

	return 0;
})

EM_JS(double, getPaintCommandValue, (), {
	return window['paintCommandValue'];
})

EM_JS(int, getPaintCommandLayerId, (), {
	return window['paintCommandLayerId'];
})

EM_JS(int, getPaintCommandTargetLayerId, (), {
	return window['paintCommandTargetLayerId'];
})

// UTF8としてC++からWASMを通して受け取った文字列をJSONに直してReactに渡す関数
EM_JS(void, publishLayerState, (const char * jsonText), {
	const text = UTF8ToString(jsonText);

	// 内容が変わっていなければ、前回のデータをそのまま使う
	if (window['paintLayerStateText'] === text) {
		return;
	}

	window['paintLayerState'] = JSON.parse(text);
	window['paintLayerStateText'] = text;
})
#endif

bool modelingFlag = false;

//--------------------------------------------------------------
void ofApp::setup() {
	ofLogToConsole(); // ログの出力先をコンソールに設定

	ofSetFrameRate(60);

	paintTool.setup();

#ifndef __EMSCRIPTEN__
	paintTool.setBackground(ofColor(20));

	paintcoreui::PaintEditorLayout layout;
	const float uiX = static_cast<float>(mainWidth);
	layout.colorPickerPosition = { uiX, 16.0f };
	layout.brushPickerSize = { 256.0f, 256.0f };
	layout.brushPanelPosition = { uiX, 306.0f };
	layout.penSizeSliderSize = { 256.0f, 24.0f };
	layout.penAlphaSliderSize = layout.penSizeSliderSize;
	layout.eraserSizeSliderSize = layout.penSizeSliderSize;
	layout.eraserAlphaSliderSize = layout.penSizeSliderSize;
	layout.backgroundButtonPosition = { uiX, 438.0f };
	layout.backgroundWidth = 100.0f;
	layout.showLayerPanel = false;
	layout.minimumBrushSize = 0.05f;
	layout.maximumBrushSize = 1.0f;
	layout.minimumBrushAlpha = 0.01f;
	layout.maximumBrushAlpha = 1.0f;
	editor.setup(layout);

	ui.glowSigma.addListener(this, &ofApp::onGlowParameterChanged);
	ui.glowStrength.addListener(this, &ofApp::onGlowParameterChanged);
	ui.glowPeriod.addListener(this, &ofApp::onGlowParameterChanged);
	ui.layerOpacity.addListener(this, &ofApp::onLayerOpacityChanged);

	syncGlowControls();
	syncLayerOpacityControl();
#endif // !__EMSCRIPTEN__
}

//--------------------------------------------------------------
void ofApp::update() {
#ifdef __EMSCRIPTEN__
	// 初回のupdateで、画面更新ごとに実行する設定へ変更する
	static bool loopTimingConfigured = false;

	if (!loopTimingConfigured) {
		const int result = emscripten_set_main_loop_timing(EM_TIMING_RAF, 1);

		loopTimingConfigured = (result == 0);
	}
	// 上の内容ちゃんと理解してないからいつか確認して
	// requestAnimationFrameに合わせてメインループを実行する。設定が失敗した場合は次のupdateで再試行する。

	if (paintTool.isDrawing()) {
		return;
	}

	// 描画中は先のreturnでキューを保持する。0は空または未対応の命令を表し、このフレームでの処理を終える。
	int command = takePaintCommand();

	while (command != 0) {
		if (command == 1) {
			paintTool.undo();
		} else if (command == 2) {
			paintTool.redo();
		} else if (command == 3) {
			beforeDeleteAll();
		} else if (command == 4) {
			paintTool.addLayer(LayerType::Normal);
		} else if (command == 5) {
			paintTool.addLayer(LayerType::Glow);
		} else if (command == 6) {
			const int layerId = getPaintCommandLayerId();

			// findLayerIndexで-1以外が返ってきたならちゃんと存在するID
			if (paintTool.findLayerIndex(layerId) >= 0) {
				paintTool.selectLayer(layerId);
			}
		} else if (command == 7) {
			paintTool.deleteLayer(getPaintCommandLayerId());
		} else if (command == 8) {
			const int layerId = getPaintCommandLayerId();
			const int targetLayerId = getPaintCommandTargetLayerId();

			// Web側は移動先のレイヤーIDを送る。ここで最新の配列上の位置に変換する。
			const int destinationIndex = paintTool.findLayerIndex(targetLayerId);

			if (destinationIndex != -1) {
				paintTool.moveLayer(layerId, destinationIndex);
			}
		} else if (command >= 9 && command <= 11) {
			const int layerId = getPaintCommandLayerId();
			const float value = static_cast<float>(getPaintCommandValue());

			if (GlowFilter* glow = paintTool.getGlowFilter(layerId)) {
				float sigma = glow->getSigma();
				float strength = glow->getStrength();
				float period = glow->getPeriod();

				if (command == 9) {
					sigma = value;
				} else if (command == 10) {
					strength = value;
				} else {
					period = value;
				}

				glow->setParameters(sigma, strength, period);
			}
		} else if (command == 12) {
			const int id = getPaintCommandLayerId();
			if (paintTool.findLayerIndex(id) >= 0) {
				paintTool.setLayerVisible(id, !paintTool.getLayer(id).visible);
			}
		} else if (command == 13) {
			paintTool.setLayerOpacity(
				getPaintCommandLayerId(),
				static_cast<float>(getPaintCommandValue()));
		}

		command = takePaintCommand();
	}

	syncLayerStateToWeb();
#else
	syncGlowControls();
	syncLayerOpacityControl();
#endif // __EMSCRIPTEN__
}

//--------------------------------------------------------------
void ofApp::draw() {
#ifdef __EMSCRIPTEN__
	paintTool.setBackground(ofColor::fromHex(getBackgroundColor()));
#else
	editor.updateUi();
#endif
	ofBackground(paintTool.getBackground());

#ifndef __EMSCRIPTEN__
	ofPushStyle();
	ofSetColor(100);
	ofDrawRectangle(mainWidth, 256, 256, ofGetHeight() - 256);
	ofPopStyle();
#endif

	paintTool.drawCanvas(paintTool.isDrawing());

#ifndef __EMSCRIPTEN__
	editor.drawUi();
	ui.layerOpacity.draw();
	ui.drawGlowControls();
	ui.drawLayerPanel(
		paintTool.engine.getLayers(),
		paintTool.getSelectedLayerId(),
		[this](int layerId) {
			return paintTool.getFilter(layerId).getType();
		}
	);
#endif
}

//--------------------------------------------------------------
void ofApp::keyPressed(int key) {
}

//--------------------------------------------------------------
void ofApp::keyReleased(int key) {
}

//--------------------------------------------------------------
void ofApp::mouseMoved(int x, int y) {
}

//--------------------------------------------------------------
void ofApp::mouseDragged(int x, int y, int button) {
#ifndef __EMSCRIPTEN__
	editor.mouseDragged(x, y, button);
#else
	if (paintTool.isDrawing()) {
		paintTool.pointerDragged(glm::vec2(x, y));
	}
#endif
}

//--------------------------------------------------------------
void ofApp::mousePressed(int x, int y, int button) {
	if (button != OF_MOUSE_BUTTON_LEFT) {
		return;
	}

#ifndef __EMSCRIPTEN__
	if (!paintTool.isDrawing()) {
		const LayerUiAction action = ui.pressLayerPanel(x, y, paintTool.engine.getLayers());

		switch (action.type) {
		case LayerUiActionType::Select:
			paintTool.selectLayer(action.layerId);
			return;

		case LayerUiActionType::AddNormal:
			paintTool.addLayer(LayerType::Normal);
			return;

		case LayerUiActionType::AddGlow:
			paintTool.addLayer(LayerType::Glow);
			return;

		case LayerUiActionType::Delete:
			paintTool.deleteLayer(action.layerId);

			// 削除後の枚数に合わせてスクロール位置を補正する
			ui.scrollLayerPanel(0.0f, static_cast<int>(paintTool.engine.getLayers().size()));
			return;

		case LayerUiActionType::ToggleVisibility:
			if (paintTool.findLayerIndex(action.layerId) >= 0) {
				paintTool.setLayerVisible(
					action.layerId, !paintTool.getLayer(action.layerId).visible);
			}
			return;

		case LayerUiActionType::Move:
		case LayerUiActionType::None:
			break;
		}
	}

	editor.mousePressed(x, y, button);
#else
	if (0 <= x && x < mainWidth && 0 <= y && y < mainHeight) {
		paintTool.setBrushSettings(readBrushSettings());
		paintTool.pointerPressed(glm::vec2(x, y));
	}
#endif
}

//--------------------------------------------------------------
void ofApp::mouseReleased(int x, int y, int button) {
	if (button != OF_MOUSE_BUTTON_LEFT) {
		return;
	}

#ifndef __EMSCRIPTEN__
	const LayerUiAction action = ui.releaseLayerPanel(
		x,
		y,
		static_cast<int>(paintTool.engine.getLayers().size()));

	if (action.type == LayerUiActionType::Move) {
		paintTool.moveLayer(
			action.layerId,
			action.destinationIndex);
	}

	editor.mouseReleased(x, y, button);
#else
	paintTool.pointerReleased();
#endif
}

//--------------------------------------------------------------
void ofApp::mouseEntered(int x, int y) {
}

//--------------------------------------------------------------
void ofApp::mouseExited(int x, int y) {
}

//--------------------------------------------------------------
void ofApp::windowResized(int w, int h) {
}

//--------------------------------------------------------------
void ofApp::gotMessage(ofMessage msg) {
}

//--------------------------------------------------------------
void ofApp::dragEvent(ofDragInfo dragInfo) {
}

//--------------------------------------------------------------
void ofApp::exit() {
#ifndef __EMSCRIPTEN__
	ui.glowSigma.removeListener(
		this, &ofApp::onGlowParameterChanged);
	ui.glowStrength.removeListener(
		this, &ofApp::onGlowParameterChanged);
	ui.glowPeriod.removeListener(
		this, &ofApp::onGlowParameterChanged);
	ui.layerOpacity.removeListener(this, &ofApp::onLayerOpacityChanged);
#endif
}

//--------------------------------------------------------------
void ofApp::beforeDeleteAll() {
	if (paintTool.isDrawing()) {
		return;
	}

	paintTool.deleteAll();
}

//--------------------------------------------------------------
void ofApp::mouseScrolled(
	int x, int y, float scrollX, float scrollY) {
#ifndef __EMSCRIPTEN__
	if (paintTool.isDrawing()) {
		return;
	}

	// レイヤー一覧の上でスクロールした場合だけ処理する
	if (ui.isOverLayerList(x, y)) {
		ui.scrollLayerPanel(
			scrollY,
			static_cast<int>(paintTool.engine.getLayers().size()));
	}
#endif
}

#ifdef __EMSCRIPTEN__
// JSON形式の変数に選択中のIDとそれに対応するレイヤー情報を入れて、文字列に変換して
// それを引数としてpublishLayerStateを呼ぶ関数
// 要は選択中のレイヤーの情報をReactに教えるためのもの
// ↑このコメントは誤りです
// 選択中のIDと、表示順に並べた全レイヤーの状態をReactへ公開する。Glowの設定もレイヤーごとに送る。
void ofApp::syncLayerStateToWeb() {
	ofJson state;
	state["selectedLayerId"] = paintTool.getSelectedLayerId();
	state["layers"] = ofJson::array();

	for (const auto & layer : paintTool.engine.getLayers()) {
		ofJson item;

		const GlowFilter * glow = paintTool.getGlowFilter(layer->id);

		item["id"] = layer->id;
		item["name"] = layer->name;
		item["visible"] = layer->visible;
		item["opacity"] = layer->opacity;
		item["type"] = glow ? "Glow" : "Normal";
		item["glow"] = nullptr;

		if (glow) {
			item["glow"] = {
				{ "sigma", glow->getSigma() },
				{ "strength", glow->getStrength() },
				{ "period", glow->getPeriod() }
			};
		}

		state["layers"].push_back(item);
	}

	const std::string text = state.dump();

	publishLayerState(text.c_str());
}
#else

// Glowスライダーの表示処理
void ofApp::syncGlowControls() {
	GlowFilter * glow = paintTool.getSelectedGlowFilter();
	const bool enabled = glow != nullptr;

	// 選択中のレイヤーのモードを判定
	// GlowModeなのにスライダーが使えない状態だったなら使えるように
	// NormalModeなのに使える状態だったなら使えないようにする
	if (enabled != ui.glowControlsEnabled) {
		if (enabled) {
			ui.glowSigma.registerMouseEvents();
			ui.glowStrength.registerMouseEvents();
			ui.glowPeriod.registerMouseEvents();

		} else {
			ui.glowSigma.unregisterMouseEvents();
			ui.glowStrength.unregisterMouseEvents();
			ui.glowPeriod.unregisterMouseEvents();
		}
	}

	ui.glowControlsEnabled = enabled;

	if (!glow) {
		glowControlsLayerId = 0;
		return;
	}

	// 以下はユーザー操作ではなく、保存済みの値の表示
	syncingGlowControls = true;

	ui.glowSigma = glow->getSigma();
	ui.glowStrength = glow->getStrength();
	ui.glowPeriod = glow->getPeriod();

	glowControlsLayerId = paintTool.getSelectedLayerId();

	syncingGlowControls = false;
}

// スライダーの更新を受けてパラメータ更新
void ofApp::onGlowParameterChanged(float &) {
	if (syncingGlowControls || paintTool.isDrawing()) {
		return;
	}

	if (glowControlsLayerId != paintTool.getSelectedLayerId()) {
		return;
	}

	GlowFilter * glow = paintTool.getSelectedGlowFilter();

	if (!glow) {
		return;
	}

	glow->setParameters(
		ui.glowSigma,
		ui.glowStrength,
		ui.glowPeriod);
}

// 選択・削除・Undoなどで対象が変わったら、選択中のレイヤーの保存値をスライダーへ表示する。
void ofApp::syncLayerOpacityControl() {
	layerOpacityLayerId = paintTool.getSelectedLayerId();
	if (paintTool.findLayerIndex(layerOpacityLayerId) < 0) {
		return;
	}

	const float opacity = paintTool.getLayer(layerOpacityLayerId).opacity;
	if (static_cast<float>(ui.layerOpacity) != opacity) {
		syncingLayerOpacity = true;
		ui.layerOpacity = opacity;
		syncingLayerOpacity = false;
	}
}

void ofApp::onLayerOpacityChanged(float & value) {
	// 同期によるイベントと、スライダーの表示対象が切り替わった直後のイベントを無視する。
	if (syncingLayerOpacity || layerOpacityLayerId != paintTool.getSelectedLayerId()) {
		return;
	}

	paintTool.setLayerOpacity(layerOpacityLayerId, value);
}
#endif // __EMSCRIPTEN__

#ifdef __EMSCRIPTEN__
paintcore::BrushSettings ofApp::readBrushSettings() {
	// UIで変更しない設定は、現在の値を引き継ぐ。
	auto settings = paintTool.getBrushSettings();

	settings.isPen = getPenMode() != 0;

	settings.size = static_cast<float>(getPenSize());

	settings.eraserSize = static_cast<float>(getEraserSize());

	settings.color = ofColor::fromHex(
		getPaintColor(),
		getPenAlpha() * 255);

	settings.eraserAlpha = static_cast<float>(getEraserAlpha() * 255);

	return settings;
}
#endif
