#version 450 core

layout(local_size_x = 1, local_size_y = 1, local_size_z = 1) in;

layout(rgba32f, location = 0, binding = 0) uniform image2D outputImage;
layout(rgba8, location = 1, binding = 1) uniform image2D textures;
layout(rgba32f, location = 2, binding = 2) uniform image1D depthBuffer;

struct Sprite
{
    int Width;
    int Height;
    int ScreenX;
    int TextureIndex;
};

struct Draw
{
    int StartX;
    int EndX;
    int StartY;
    int EndY;
    float TransformX;
    float TransformY;
};

struct Screen
{
    int Width;
    int Height;
};

uniform Sprite uSprite;
uniform Draw uDraw;
uniform Screen uScreen;

// Code taken from https://lodev.org/cgtutor/raycasting.html and adopted.
void main()
{
    int X = int(gl_GlobalInvocationID.x) + uDraw.StartX;
    int Tx = int(256 * (X - (uSprite.ScreenX - uSprite.Width / 2)) * 64 / uSprite.Width) / 256;
    float Depth = imageLoad(depthBuffer, X).r;

    if (0 < uDraw.TransformY && uDraw.TransformY < Depth)
    {
        for (int Y = uDraw.StartY; Y < uDraw.EndY; Y++) // For every pixel of the current stripe
        {
            int d = 256 * Y - uScreen.Height * 128 + uSprite.Height * 128; // 256 and 128 factors to avoid floats
            int Ty = ((d * 64) / uSprite.Height) / 256;
            vec4 color = imageLoad(textures, ivec2(64 * uSprite.TextureIndex + Tx, 64 - Ty));

            if (color.r > 0 || color.g > 0 || color.b > 0) // Black is the invisible color
            {
                imageStore(outputImage, ivec2(X, Y), color);
            }
        }
    }
}
