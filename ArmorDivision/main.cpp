#include <raylib.h>

int main() {

	InitWindow(600, 800, "ArmorDivision");

	SetTargetFPS(60);

	while (!WindowShouldClose())
	{
		BeginDrawing();

		ClearBackground(DARKGREEN);

		EndDrawing();
	}

	WindowShouldClose();



	return 0;
}