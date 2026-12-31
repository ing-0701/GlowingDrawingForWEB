#version 300 es

precision highp float;

uniform mat4 modelViewProjectionMatrix;

in vec4 position;
in vec2 texcoord;

out vec2 textCoord;

void main(){
	gl_Position = modelViewProjectionMatrix * position;
	textCoord = texcoord;
}

// oFでシェーダーを有効化し、画像を描く命令を出す。位置とテクスチャが渡される。
// oFからの命令は、ofShader.begin後のFbo.drawなど。
// WebGL2版ではmodelViewProjectionMatrixをpositionに掛け、クリップ座標をgl_Positionに入れる。
// textCoordにoFの命令をもとにしたテクスチャ座標が与えられる(この時点では4つ)。
// WebGL2版では頂点側のoutとフラグメント側のinでtextCoordを対応させ、GPUが描画する各フラグメントに向けて補間する。
