#version 300 es

precision highp float;
precision highp int;

uniform sampler2D sourceTexture;

uniform vec2 direction;
uniform vec2 imageSize;
uniform float strength;

const int MAX_BLUR_RADIUS = 32;

uniform int radius;
uniform float weights[MAX_BLUR_RADIUS + 1];

in vec2 textCoord;    //補間された後の、元画像の座標

out vec4 outputColor;

vec4 readSource(vec2 pixelPos) {
    if (
        pixelPos.x < 0.0 ||
        pixelPos.x >= imageSize.x ||
        pixelPos.y < 0.0 ||
        pixelPos.y >= imageSize.y
    ) {
        return vec4(0.0);
    }

    return texture(sourceTexture, pixelPos / imageSize);
}

void main() {
    // WebGLの0〜1の座標をテクセル単位にする
    vec2 pixelPos = textCoord * imageSize;

	vec4 totalColor = readSource(pixelPos) * weights[0];

    for (int i = 1; i <= MAX_BLUR_RADIUS; ++i) {
        if (i > radius) {
            break;
        }

        vec2 offset = direction * float(i);

        totalColor += (
            readSource(pixelPos - offset) +
            readSource(pixelPos + offset)
        ) * weights[i];
    }

	outputColor = vec4(
		totalColor.rgb * strength,
		totalColor.a
	);
}
