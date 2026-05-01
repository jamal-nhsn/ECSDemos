#include <OvenECS.h>
#include <raylib.h>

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

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(0, 0, "OvenECS Demo");

    SetTargetFPS(0);

    // Window dimensions
    const int screenWidth = GetScreenWidth();
    const int screenHeight = GetScreenHeight();

    // Entities.
    const int entitiesPerAxis = 548; // ~300k entities

    // Shape sizes.
    const float rectWidth  = 3.0f;
    const float rectHeight = 3.0f;

    OvenECS::Registry registry;
    
    // Create a full owning group for Rectangle and Color.
    registry.Group<Rectangle, Color>();

    // Create a partial owning group for Bobber and Rectangle.
    registry.Group<Bobber>(OvenECS::Observe<Rectangle>{});

    for (int i = 0; i < entitiesPerAxis; i++) {
        for (int j = 0; j < entitiesPerAxis; j++) {
            OvenECS::EntityId_t entity = registry.CreateEntity();

            registry.Add<Color>(
                entity,
                Color {
                    .r = static_cast<unsigned char>((i * j) % 256),
                    .g = static_cast<unsigned char>(((i * j) + 85) % 256),
                    .b = static_cast<unsigned char>(((i * j) + 170) % 256),
                    .a = 255
                }
            );

            float rectX = static_cast<float>(i) * (static_cast<float>(screenWidth) / entitiesPerAxis) + (rectWidth / 2.0f);
            float rectY = static_cast<float>(j) * (static_cast<float>(screenHeight) / entitiesPerAxis) + (rectHeight / 2.0f);

            registry.Add<Rectangle>(
                entity,
                Rectangle{
                    .x = rectX,
                    .y = rectY,
                    .width = rectWidth,
                    .height = rectHeight
                }
            );

            // Only add ColorStepper if exactly ONE of i and j are odd.
            if ((i % 2 + j % 2) == 1) {
                registry.Add<ColorStepper>(
                    entity,
                    ColorStepper{
                        .rStep = static_cast<unsigned char>((i * j) % 5),
                        .gStep = static_cast<unsigned char>(((i * j) + 85) % 5),
                        .bStep = static_cast<unsigned char>(((i * j) + 170) % 5)
                    }
                );
            }
            // Otherwise add a Bobber.
            else {
                registry.Add<Bobber>(
                    entity,
                    Bobber{
                        .baseX = rectX,
                        .baseY = rectY,
                        .maxXBob = static_cast<float>((i * j) % 100),
                        .maxYBob = static_cast<float>(((i * j) + 85) % 100)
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

        // Use a view to change colors.
        registry.View<ColorStepper, Color>().Each([](const ColorStepper& colorStepper, Color& color) {
            color.r += colorStepper.rStep;
            color.g += colorStepper.gStep;
            color.b += colorStepper.rStep;
        });

        // Use partial owning group to bob.
        registry.Group<Bobber>(OvenECS::Observe<Rectangle>{}).Each([](const Bobber& bobber, Rectangle& rectangle) {
            rectangle.x = bobber.baseX + bobber.maxXBob * cos(GetTime());
            rectangle.y = bobber.baseY + bobber.maxYBob * sin(GetTime());
        });

        // Use full owning group to render rectangles.
        registry.Group<Rectangle, Color>().Each([&renderEnabled](const Rectangle& rect, const Color& color) {
            if (renderEnabled) {
                DrawRectangle(rect.x, rect.y, rect.width, rect.height, color);
            }
        });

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
