#version 120
#extension GL_ARB_texture_rectangle : enable

uniform sampler2DRect sourceTexture;

uniform vec2 direction;
uniform vec2 imageSize;
uniform float strength;

const int MAX_BLUR_RADIUS = 32;

uniform int radius;
uniform float weights[MAX_BLUR_RADIUS + 1];

varying vec2 textCoord;    //補間された後の、元画像の座標

// 画像の外側は透明な黒として読む
// 境界付近でも重みの再正規化はしない
vec4 readSource(vec2 pixelPos){
    if (
        pixelPos.x < 0.0 ||
        pixelPos.x >= imageSize.x ||
        pixelPos.y < 0.0 ||
        pixelPos.y >= imageSize.y
    ) {
        return vec4(0.0);
    }

	return texture2DRect(sourceTexture, pixelPos);
}

void main() {
	vec2 pixelPos = textCoord;

	// 中心のテクセル
	vec4 totalColor = readSource(pixelPos) * weights[0];

	for(int i = 1; i <= MAX_BLUR_RADIUS; i++){
		if (i > radius){
			break;
		}

		vec2 offset = direction * float(i);

		totalColor += (
            readSource(pixelPos - offset) +
            readSource(pixelPos + offset)
        ) * weights[i];
	}

    // weightsはC++側で正規化済み
	gl_FragColor = vec4(
		totalColor.rgb * strength,
		totalColor.a
	);
}
