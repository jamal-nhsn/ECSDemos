#include <raylib.h>
#include <vector>

struct ColorStepper
{
    unsigned char rStep;
    unsigned char gStep;
    unsigned char bStep;
};

struct Bobber
{
    float baseX;
    float baseY;
    float maxXBob;
    float maxYBob;
};

struct BobbingEntity
{
    Rectangle rect;
    Color color;
    Bobber bobber;
};

struct ColorSteppingEntity
{
    Rectangle rect;
    Color color;
    ColorStepper colorStepper;
};

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(0, 0, "NoECS Demo");

    SetTargetFPS(0);

    // Window dimensions
    const int screenWidth = GetScreenWidth();
    const int screenHeight = GetScreenHeight();

    // Entities.
    const int entitiesPerAxis = 317;

    // Shape sizes.
    const float rectWidth  = 3.0f;
    const float rectHeight = 3.0f;

    // Create a vector for both entity types.
    std::vector<BobbingEntity>       bobbingEntities;
    std::vector<ColorSteppingEntity> colorSteppingEntities;

    for (int i = 0; i < entitiesPerAxis; i++) {
        for (int j = 0; j < entitiesPerAxis; j++) {

            float rectX = static_cast<float>(i) * (static_cast<float>(screenWidth) / entitiesPerAxis) + (rectWidth / 2.0f);
            float rectY = static_cast<float>(j) * (static_cast<float>(screenHeight) / entitiesPerAxis) + (rectHeight / 2.0f);

            Color color {
                .r = static_cast<unsigned char>((i * j) % 256),
                .g = static_cast<unsigned char>(((i * j) + 85) % 256),
                .b = static_cast<unsigned char>(((i * j) + 170) % 256),
                .a = 255
            };

            Rectangle rect {
                .x = rectX,
                .y = rectY,
                .width = rectWidth,
                .height = rectHeight
            };

            // Only create a color stepping entity if exactly ONE of i and j are odd.
            if ((i % 2 + j % 2) == 1) {
                ColorStepper colorStepper {
                    .rStep = static_cast<unsigned char>((i * j) % 5),
                    .gStep = static_cast<unsigned char>(((i * j) + 85) % 5),
                    .bStep = static_cast<unsigned char>(((i * j) + 170) % 5)
                };

                colorSteppingEntities.emplace_back(
                    ColorSteppingEntity {
                        .rect = rect,
                        .color = color,
                        .colorStepper = colorStepper
                    }
                );
            }
            // Otherwise create a bobbing entity.
            else {
                Bobber bobber {
                    .baseX = rectX,
                    .baseY = rectY,
                    .maxXBob = static_cast<float>((i * j) % 100),
                    .maxYBob = static_cast<float>(((i * j) + 85) % 100)
                };

                bobbingEntities.emplace_back(
                    BobbingEntity{
                        .rect = rect,
                        .color = color,
                        .bobber = bobber
                    }
                );
            }
        }
    }

    bool renderEnabled = true;
    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_R)) {
            renderEnabled = !renderEnabled;
        }

        BeginDrawing();
        ClearBackground(BLACK);

        // Process color stepping entities.
        for (ColorSteppingEntity& entity : colorSteppingEntities) {
            // Change colors.
            entity.color.r += entity.colorStepper.rStep;
            entity.color.g += entity.colorStepper.gStep;
            entity.color.b += entity.colorStepper.rStep;

            if (renderEnabled) {
                DrawRectangle(entity.rect.x, entity.rect.y, entity.rect.width, entity.rect.height, entity.color);
            }
        }

        // Process bobbing entities.
        for (BobbingEntity& entity : bobbingEntities) {
            // Bob.
            entity.rect.x = entity.bobber.baseX + entity.bobber.maxXBob * cos(GetTime());
            entity.rect.y = entity.bobber.baseY + entity.bobber.maxYBob * sin(GetTime());

            if (renderEnabled) {
                DrawRectangle(entity.rect.x, entity.rect.y, entity.rect.width, entity.rect.height, entity.color);
            }
        }

        const char* text = TextFormat("FPS: %i", (int)(1.0f / GetFrameTime()));
        int x = GetScreenWidth() - 220;
        int y = 40;
        int fontSize = 40;

        for (int dx = -1; dx <= 1; dx++) {
            for (int dy = -1; dy <= 1; dy++) {
                if (dx != 0 || dy != 0) {
                    DrawText(text, x + dx, y + dy, fontSize, BLACK);
                }
            }
        }
        DrawText(text, x, y, fontSize, GREEN);

        EndDrawing();
    }
    CloseWindow();

    return 0;
}
