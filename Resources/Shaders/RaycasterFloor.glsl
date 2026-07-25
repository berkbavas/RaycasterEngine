#version 450 core

layout(local_size_x = 1, local_size_y = 1, local_size_z = 1) in;

layout(rgba32f, location = 0, binding = 0) uniform image2D outputImage;
layout(rgba8, location = 1, binding = 1) uniform image2D textures;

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

void main()
{
    uint Y = gl_GlobalInvocationID.y + int(uScreen.Height / 2) + 1;

    float RayDirX0 = uPlayer.Direction.x - uCamera.Plane.x;
    float RayDirY0 = uPlayer.Direction.y - uCamera.Plane.y;
    float RayDirX1 = uPlayer.Direction.x + uCamera.Plane.x;
    float RayDirY1 = uPlayer.Direction.y + uCamera.Plane.y;

    // Current y position compared to the center of the screen (the horizon)
    int P = int(Y - uScreen.Height / 2.0f);

    // Vertical position of the camera.
    // NOTE: with 0.5, it's exactly in the center between floor and ceiling,
    // matching also how the walls are being raycasted. For different values
    // than 0.5, a separate loop must be done for ceiling and floor since
    // they're no longer symmetrical.
    float PosZ = 0.5 * uScreen.Height;

    // Horizontal distance from the camera to the floor for the current row.
    // 0.5 is the z position exactly in the middle between floor and ceiling.
    // NOTE: this is affine texture mapping, which is not perspective correct
    // except for perfectly horizontal and vertical surfaces like the floor.
    // NOTE: this formula is explained as follows: The camera ray goes through
    // the following two points: the camera itself, which is at a certain
    // height (posZ), and a point in front of the camera (through an imagined
    // vertical plane containing the screen pixels) with horizontal distance
    // 1 from the camera, and vertical position p lower than posZ (posZ - p). When going
    // through that point, the line has vertically traveled by p units and
    // horizontally by 1 unit. To hit the floor, it instead needs to travel by
    // posZ units. It will travel the same ratio horizontally. The ratio was
    // 1 / p for going through the camera plane, so to go posZ times farther
    // to reach the floor, we get that the total horizontal distance is posZ / p.
    float RowDistance = PosZ / P;

    // calculate the real world step vector we have to add for each x (parallel to camera plane)
    // adding step by step avoids multiplications with a weight in the inner loop
    float FloorStepX = RowDistance * (RayDirX1 - RayDirX0) / uScreen.Width;
    float FloorStepY = RowDistance * (RayDirY1 - RayDirY0) / uScreen.Width;

    // real world coordinates of the leftmost column. This will be updated as we step to the right.
    float FloorX = uPlayer.Position.x + RowDistance * RayDirX0;
    float FloorY = uPlayer.Position.y + RowDistance * RayDirY0;

    for (int x = 0; x < uScreen.Width; ++x)
    {
        // the cell coord is simply got from the integer parts of floorX and floorY
        int CellX = int(FloorX);
        int CellY = int(FloorY);

        // get the texture coordinate from the fractional part
        int Tx = int(1 * 64 * (FloorX - CellX)) & (64 - 1);
        int Ty = int(1 * 64 * (FloorY - CellY)) & (64 - 1);

        FloorX += FloorStepX;
        FloorY += FloorStepY;

        // Floor
        vec3 color = imageLoad(textures, ivec2(3 * 64 + Tx, Ty)).rgb / 2;
        imageStore(outputImage, ivec2(x, uScreen.Height - Y - 1), vec4(color, 1));

        // Ceiling
        color = imageLoad(textures, ivec2(6 * 64 + Tx, Ty)).rgb / 2;
        imageStore(outputImage, ivec2(x, uScreen.Height - Y - 1), vec4(color, 1));
    }
}
