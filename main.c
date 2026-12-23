
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>

#define PI 3.14159265358979323846f
#define RADIAL 96
#define SEGMENTS 384
#define STAR_COUNT 700

static float ClampF(float x, float a, float b)
{
    return fmaxf(a, fminf(x, b));
}

static Vector3 V3(float x, float y, float z)
{
    return (Vector3){x, y, z};
}

static Mesh CreateAccretionDisk(void)
{
    Mesh mesh = {0};

    mesh.vertexCount = (RADIAL + 1) * (SEGMENTS + 1);
    mesh.triangleCount = RADIAL * SEGMENTS * 2;

    mesh.vertices = MemAlloc(mesh.vertexCount * 3 * sizeof(float));
    mesh.normals = MemAlloc(mesh.vertexCount * 3 * sizeof(float));
    mesh.texcoords = MemAlloc(mesh.vertexCount * 2 * sizeof(float));
    mesh.indices = MemAlloc(mesh.triangleCount * 3 * sizeof(unsigned short));

    int v = 0;

    for (int r = 0; r <= RADIAL; r++)
    {
        float t = (float)r / RADIAL;

        for (int s = 0; s <= SEGMENTS; s++)
        {
            float a = 2.0f * PI * (float)s / SEGMENTS;
            float radius = 1.12f + t * 2.85f;

            float x = cosf(a) * radius;
            float z = sinf(a) * radius;

            float y = 0.018f * sinf(a * 3.0f + radius * 2.0f) * t;

            mesh.vertices[v * 3 + 0] = x;
            mesh.vertices[v * 3 + 1] = y;
            mesh.vertices[v * 3 + 2] = z;

            mesh.normals[v * 3 + 0] = 0.0f;
            mesh.normals[v * 3 + 1] = 1.0f;
            mesh.normals[v * 3 + 2] = 0.0f;

            mesh.texcoords[v * 2 + 0] = t;
            mesh.texcoords[v * 2 + 1] = (float)s / SEGMENTS;

            v++;
        }
    }

    int idx = 0;

    for (int r = 0; r < RADIAL; r++)
    {
        for (int s = 0; s < SEGMENTS; s++)
        {
            unsigned short a = r * (SEGMENTS + 1) + s;
            unsigned short b = a + SEGMENTS + 1;
            unsigned short c = a + 1;
            unsigned short d = b + 1;

            // Counter-clockwise winding: upward-facing disk
            mesh.indices[idx++] = a;
            mesh.indices[idx++] = c;
            mesh.indices[idx++] = b;

            mesh.indices[idx++] = c;
            mesh.indices[idx++] = d;
            mesh.indices[idx++] = b;
        }
    }

    UploadMesh(&mesh, false);

    return mesh;
}

static void UpdateOrbitCamera(
    Camera3D *camera,
    float yaw,
    float pitch,
    float distance,
    Vector3 target
)
{
    float cp = cosf(pitch);

    camera->position = V3(
        target.x + distance * cp * sinf(yaw),
        target.y + distance * sinf(pitch),
        target.z + distance * cp * cosf(yaw)
    );

    camera->target = target;
    camera->up = V3(0, 1, 0);
}

int main(void)
{
    SetConfigFlags(
        FLAG_WINDOW_RESIZABLE |
        FLAG_MSAA_4X_HINT
    );

    InitWindow(1440, 900, "GARGANTUA | 3D BLACK HOLE EXPLORER");

    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    // Load custom GPU shader
    Shader diskShader = LoadShader(0, "blackhole.fs");

    if (!IsShaderValid(diskShader))
    {
        TraceLog(LOG_ERROR, "Could not load blackhole.fs");
        CloseWindow();
        return 1;
    }

    int timeLoc = GetShaderLocation(diskShader, "iTime");
    int diskLoc = GetShaderLocation(diskShader, "iDiskOn");

    // Create actual 3D disk geometry
    Mesh diskMesh = CreateAccretionDisk();

    Material diskMaterial = LoadMaterialDefault();
    diskMaterial.shader = diskShader;

    // Photon ring meshes
    Model photonRing = LoadModelFromMesh(
        GenMeshTorus(1.20f, 0.035f, 128, 24)
    );

    Model photonHalo = LoadModelFromMesh(
        GenMeshTorus(1.25f, 0.075f, 128, 24)
    );

    // 3D camera
    Camera3D camera = {0};

    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    camera.up = V3(0, 1, 0);

    float yaw = 0.0f;
    float pitch = 0.25f;
    float distance = 9.0f;

    Vector3 target = V3(0, 0, 0);

    bool leftDrag = false;
    bool rightDrag = false;

    bool paused = false;
    bool showUI = true;
    bool diskVisible = true;

    Vector2 previousMouse = GetMousePosition();

    float simulationTime = 0.0f;

    // Background star positions
    Vector3 stars[STAR_COUNT];
    Color starColors[STAR_COUNT];

    for (int i = 0; i < STAR_COUNT; i++)
    {
        float y = GetRandomValue(-1000, 1000) / 1000.0f;
        float a = GetRandomValue(0, 6283) / 1000.0f;

        float radius = 35.0f + GetRandomValue(0, 1500) / 100.0f;

        float horizontal = sqrtf(fmaxf(0.0f, 1.0f - y * y));

        stars[i] = V3(
            radius * horizontal * cosf(a),
            radius * y,
            radius * horizontal * sinf(a)
        );

        int brightness = GetRandomValue(110, 255);

        starColors[i] = (Color){
            brightness,
            brightness,
            GetRandomValue(170, 255),
            255
        };
    }

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        if (!paused)
            simulationTime += dt;

        Vector2 mouse = GetMousePosition();

        // LEFT MOUSE: ORBIT
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            leftDrag = true;
            previousMouse = mouse;
        }

        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
            leftDrag = false;

        // RIGHT MOUSE: PAN
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        {
            rightDrag = true;
            previousMouse = mouse;
        }

        if (IsMouseButtonReleased(MOUSE_BUTTON_RIGHT))
            rightDrag = false;

        float dx = mouse.x - previousMouse.x;
        float dy = mouse.y - previousMouse.y;

        if (leftDrag)
        {
            yaw -= dx * 0.006f;
            pitch += dy * 0.006f;

            pitch = ClampF(pitch, -1.48f, 1.48f);
        }

        if (rightDrag)
        {
            Vector3 forward = Vector3Normalize(
                Vector3Subtract(target, camera.position)
            );

            Vector3 right = Vector3Normalize(
                Vector3CrossProduct(forward, V3(0, 1, 0))
            );

            Vector3 up = Vector3Normalize(
                Vector3CrossProduct(right, forward)
            );

            float panSpeed = distance * 0.0018f;

            target = Vector3Add(
                target,
                Vector3Scale(right, -dx * panSpeed)
            );

            target = Vector3Add(
                target,
                Vector3Scale(up, dy * panSpeed)
            );
        }

        previousMouse = mouse;

        // MOUSE WHEEL: ZOOM
        distance *= powf(0.88f, GetMouseWheelMove());

        distance = ClampF(distance, 2.1f, 35.0f);

        // KEYBOARD CONTROLS
        if (IsKeyPressed(KEY_SPACE))
            paused = !paused;

        if (IsKeyPressed(KEY_H))
            showUI = !showUI;

        if (IsKeyPressed(KEY_T))
            diskVisible = !diskVisible;

        if (IsKeyPressed(KEY_R))
        {
            yaw = 0.0f;
            pitch = 0.25f;
            distance = 9.0f;
            target = V3(0, 0, 0);
        }

        if (IsKeyPressed(KEY_F))
            ToggleFullscreen();

        float movement = dt * distance * 0.65f;

        Vector3 forward = Vector3Normalize(
            Vector3Subtract(target, camera.position)
        );

        Vector3 right = Vector3Normalize(
            Vector3CrossProduct(forward, V3(0, 1, 0))
        );

        if (IsKeyDown(KEY_W))
            target = Vector3Add(target, Vector3Scale(forward, movement));

        if (IsKeyDown(KEY_S))
            target = Vector3Subtract(target, Vector3Scale(forward, movement));

        if (IsKeyDown(KEY_A))
            target = Vector3Subtract(target, Vector3Scale(right, movement));

        if (IsKeyDown(KEY_D))
            target = Vector3Add(target, Vector3Scale(right, movement));

        UpdateOrbitCamera(&camera, yaw, pitch, distance, target);

        // GPU uniforms
        SetShaderValue(
            diskShader,
            timeLoc,
            &simulationTime,
            SHADER_UNIFORM_FLOAT
        );

        float diskOn = diskVisible ? 1.0f : 0.0f;

        SetShaderValue(
            diskShader,
            diskLoc,
            &diskOn,
            SHADER_UNIFORM_FLOAT
        );

        BeginDrawing();

        ClearBackground((Color){2, 5, 13, 255});

        BeginMode3D(camera);

        // STARS
        for (int i = 0; i < STAR_COUNT; i++)
        {
            DrawSphere(
                stars[i],
                0.018f,
                starColors[i]
            );
        }

        // ACCRETION DISK
        if (diskVisible)
        {
            DrawMesh(
                diskMesh,
                diskMaterial,
                MatrixIdentity()
            );
        }

        // GLOWING PHOTON RING
        BeginBlendMode(BLEND_ADDITIVE);

        DrawModel(
            photonHalo,
            V3(0, 0, 0),
            1.0f,
            (Color){255, 95, 30, 65}
        );

        DrawModel(
            photonRing,
            V3(0, 0, 0),
            1.0f,
            (Color){255, 190, 115, 220}
        );

        EndBlendMode();

        // EVENT HORIZON
        DrawSphereEx(
            V3(0, 0, 0),
            1.08f,
            64,
            96,
            BLACK
        );

        // Subtle horizon outline
        DrawSphereWires(
            V3(0, 0, 0),
            1.085f,
            32,
            48,
            (Color){20, 12, 9, 255}
        );

        EndMode3D();

        // INTERFACE
        DrawRectangle(
            16, 15, 360, 94,
            (Color){2, 8, 17, 220}
        );

        DrawText(
            "GARGANTUA",
            30, 25, 27,
            (Color){255, 220, 190, 255}
        );

        DrawText(
            "3D BLACK HOLE EXPLORER",
            31, 57, 12,
            (Color){120, 190, 225, 255}
        );

        DrawText(
            paused ? "SIMULATION PAUSED" : "SIMULATION RUNNING",
            31, 80, 11,
            paused ? ORANGE : GREEN
        );

        if (showUI)
        {
            int y = GetScreenHeight() - 125;

            DrawRectangle(
                16, y, 575, 111,
                (Color){2, 8, 17, 220}
            );

            DrawText("LEFT DRAG    ORBIT CAMERA", 29, y + 10, 12, RAYWHITE);
            DrawText("RIGHT DRAG   PAN VIEW", 29, y + 30, 12, RAYWHITE);
            DrawText("MOUSE WHEEL  ZOOM", 29, y + 50, 12, RAYWHITE);
            DrawText("W A S D      MOVE CAMERA", 29, y + 70, 12, RAYWHITE);
            DrawText("T DISK   SPACE PAUSE   R RESET   F FULLSCREEN   H UI",
                     29, y + 90, 10, (Color){160, 195, 225, 255});
        }
        else
        {
            DrawText(
                "H - SHOW UI",
                20,
                GetScreenHeight() - 30,
                12,
                RAYWHITE
            );
        }

        DrawFPS(GetScreenWidth() - 90, 20);

        EndDrawing();
    }

    // CLEANUP
    UnloadMesh(diskMesh);
    UnloadMaterial(diskMaterial);
    UnloadModel(photonRing);
    UnloadModel(photonHalo);
    UnloadShader(diskShader);

    CloseWindow();

    return 0;
}
