#version 450 core

uniform sampler2D uTexture;

in vec2 fsTextureCoords;

out vec4 oColor;

void main()
{
    oColor = texture(uTexture, fsTextureCoords);
}
