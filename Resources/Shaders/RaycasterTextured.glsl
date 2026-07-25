#version 450 core

layout(local_size_x = 1, local_size_y = 1, local_size_z = 1) in;

layout(rgba32f, location = 0, binding = 0) uniform image2D outputImage;
layout(r8i, location = 1, binding = 1) uniform iimage2D worldMap;
layout(rgba8, location = 2, binding = 2) uniform image2D textures;
layout(rgba32f, location = 3, binding = 3) uniform image1D depthBuffer;

struct Player
{
    vec2 Position;
    vec2 Direction;
};

struct Camera
{
    vec2 Plane;
};

struct Screen
{
    int Width;
    int Height;
};

uniform Player uPlayer;
uniform Camera uCamera;
uniform Screen uScreen;

// Code taken from https://lodev.org/cgtutor/raycasting.html and adopted.
void main()
{
    int X = int(gl_GlobalInvocationID.x);

    // Calculate ray position and direction
    float CameraX = 2.0f * X / uScreen.Width - 1; // x-coordinate in camera space
    vec2 RayDir = vec2(uPlayer.Direction.x + uCamera.Plane.x * CameraX, uPlayer.Direction.y + uCamera.Plane.y * CameraX);

    // Which box of the map we're in
    ivec2 Map = ivec2(int(uPlayer.Position.x), int(uPlayer.Position.y));

    // Length of ray from current position to next x or y-side
    vec2 SideDist;
    vec2 DeltaDist;

    DeltaDist.x = (RayDir.x == 0) ? 1e30 : abs(1.0 / RayDir.x);
    DeltaDist.y = (RayDir.y == 0) ? 1e30 : abs(1.0 / RayDir.y);

    float PerpWallDist;

    // What direction to step in x or y-direction (either +1 or -1)
    int StepX;
    int StepY;

    int Hit = 0; // Was there a wall hit?
    int Side;    // Was a NS or a EW wall hit?

    // Calculate step and initial sideDist
    if (RayDir.x < 0)
    {
        StepX = -1;
        SideDist.x = (uPlayer.Position.x - Map.x) * DeltaDist.x;
    }
    else
    {
        StepX = 1;
        SideDist.x = (Map.x + 1.0 - uPlayer.Position.x) * DeltaDist.x;
    }

    if (RayDir.y < 0)
    {
        StepY = -1;
        SideDist.y = (uPlayer.Position.y - Map.y) * DeltaDist.y;
    }
    else
    {
        StepY = 1;
        SideDist.y = (Map.y + 1.0 - uPlayer.Position.y) * DeltaDist.y;
    }

    int Dof = 0;

    // Perform DDA
    while (Hit == 0 && Dof < 100)
    {
        // Jump to next map square, either in x-direction, or in y-direction
        if (SideDist.x < SideDist.y)
        {
            SideDist.x += DeltaDist.x;
            Map.x += StepX;
            Side = 0;
        }
        else
        {
            SideDist.y += DeltaDist.y;
            Map.y += StepY;
            Side = 1;
        }

        int Node = imageLoad(worldMap, Map).r;

        // Check if ray has hit a wall
        if (Node > 0)
            Hit = 1;

        Dof++;
    }

    // Calculate distance projected on camera direction. This is the shortest distance from the point where the wall is
    // hit to the camera plane. Euclidean to center camera point would give fisheye effect!
    // This can be computed as (mapX - posX + (1 - stepX) / 2) / rayDirX for side == 0, or same formula with Y
    // for size == 1, but can be simplified to the code below thanks to how sideDist and deltaDist are computed:
    // because they were left scaled to |rayDir|. sideDist is the entire length of the ray above after the multiple
    // steps, but we subtract deltaDist once because one step more into the wall was taken above.
    if (Side == 0)
        PerpWallDist = (SideDist.x - DeltaDist.x);
    else
        PerpWallDist = (SideDist.y - DeltaDist.y);

    // Update depth buffer
    imageStore(depthBuffer, X, vec4(PerpWallDist));

    // Calculate height of line to draw on screen
    int LineHeight = int(uScreen.Height / PerpWallDist);

    // Calculate lowest and highest pixel to fill in current stripe
    int DrawStart = int(-LineHeight / 2 + uScreen.Height / 2.0f);
    if (DrawStart < 0)
        DrawStart = 0;

    int DrawEnd = int(LineHeight / 2 + uScreen.Height / 2.0f);
    if (DrawEnd >= uScreen.Height)
        DrawEnd = int(uScreen.Height - 1);

    // calculate value of wallX
    float WallX; // where exactly the wall was hit
    if (Side == 0)
        WallX = uPlayer.Position.y + PerpWallDist * RayDir.y;
    else
        WallX = uPlayer.Position.x + PerpWallDist * RayDir.x;

    WallX -= floor(WallX);

    // x coordinate on the texture
    int Tx = int(WallX * float(64));
    if (Side == 0 && RayDir.x > 0)
        Tx = 64 - Tx - 1;
    if (Side == 1 && RayDir.y < 0)
        Tx = 64 - Tx - 1;

    // TODO: an integer-only bresenham or DDA like algorithm could make the texture coordinate stepping faster
    // How much to increase the texture coordinate per screen pixel
    float Step = 1.0 * 64 / LineHeight;
    // Starting texture coordinate
    float TexPos = (DrawStart - uScreen.Height / 2 + LineHeight / 2) * Step;

    int TexNum = imageLoad(worldMap, Map).r - 1;

    for (int y = DrawStart; y < DrawEnd; y++)
    {
        // Cast the texture coordinate to integer, and mask with (texHeight - 1) in case of overflow
        int Ty = 64 - int(TexPos) & (64 - 1);
        TexPos += Step;
        vec3 Color = imageLoad(textures, ivec2(64 * TexNum + Tx, Ty)).rgb;

        if (Side == 1)
            Color = Color / 2;

        imageStore(outputImage, ivec2(gl_GlobalInvocationID.x, y), vec4(Color, 1));
    }
}
