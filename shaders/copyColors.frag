#version 460

in vec2 TexCoords;

layout(location = 0) out vec4 outColor;

uniform sampler2D inputBuffer1_color;

void main(){
    outColor = texture(inputBuffer1_color, TexCoords);
}