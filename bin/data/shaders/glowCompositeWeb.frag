#version 300 es

precision highp float;

uniform sampler2D sourceTexture;
uniform float gain;

in vec2 textCoord;

out vec4 outputColor;

void main() {
    vec4 color = texture(sourceTexture, textCoord);

    // 発光の倍率はRGBだけに掛ける。加算合成と出力先のアルファの扱いはC++側のブレンド設定が決める。
    outputColor = vec4(
        color.rgb * gain,
        color.a
    );
}
