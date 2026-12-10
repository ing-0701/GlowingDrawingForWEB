#version 120
#extension GL_ARB_texture_rectangle : enable

uniform sampler2DRect sourceTexture;
uniform float gain;

varying vec2 textCoord;

void main() {
    vec4 color = texture2DRect(sourceTexture, textCoord);

    // 発光の倍率はRGBだけに掛ける。加算合成と出力先のアルファの扱いはC++側のブレンド設定が決める。
    gl_FragColor = vec4(
        color.rgb * gain,
        color.a
    );
}
