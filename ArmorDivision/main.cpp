#include <raylib.h>
#include <raymath.h>
#include <vector>
#include <cmath>

struct Tank {
	Vector2 position;
	float hullAngle;
	float turretAngle;
	float reloadTimer;
	int hp;
	bool isPlayer;
	Texture2D texture;
	float barrelLength;
};

struct Bullet {
	Vector2 position;
	Vector2 vel;
	bool fromPlayer;
	bool active;
};

// Smoothly rotates an angle toward a target angle without snapping
float RotateTowards(float current, float target, float maxStep) {
	float diff = target - current;
	while (diff < -180.0f) diff += 360.0f;
	while (diff > 180.0f) diff -= 360.0f;
	if (fabsf(diff) <= maxStep) return target;
	return current + (diff > 0 ? maxStep : -maxStep);
}

int main() {
	InitWindow(1000, 700, "ArmorDivision 1v1");
	SetTargetFPS(60);

	Texture2D playertexture = LoadTexture("Assets/Tiger-II_strip2.png");
	Texture2D enemytexture = LoadTexture("Assets/T34_strip2.png");

	// Player starts on left facing RIGHT (0 deg), Enemy starts on right facing LEFT (180 deg)
	Tank player = { { 200, 350 }, 0.0f, 0.0f, 0.0f, 100, true, playertexture, 65.0f };
	Tank Enemy = { { 800, 350 }, 180.0f, 180.0f, 1.5f, 100, false, enemytexture, 50.0f };

	std::vector<Bullet> bullets;

	while (!WindowShouldClose())
	{
		float dt = GetFrameTime();

		// --- 1. PLAYER LOGIC ---
		if (player.hp > 0)
		{
			if (player.reloadTimer > 0) player.reloadTimer -= dt;

			// Steer hull with A / D
			if (IsKeyDown(KEY_A)) player.hullAngle -= 90.0f * dt;
			if (IsKeyDown(KEY_D)) player.hullAngle += 90.0f * dt;

			float rad = player.hullAngle * DEG2RAD;
			Vector2 forward = { cosf(rad), sinf(rad) };

			// Drive forward / backward with W / S
			if (IsKeyDown(KEY_W)) player.position = Vector2Add(player.position, Vector2Scale(forward, 130.0f * dt));
			if (IsKeyDown(KEY_S)) player.position = Vector2Subtract(player.position, Vector2Scale(forward, 75.0f * dt));

			// Aim turret toward mouse
			Vector2 mouse = GetMousePosition();
			float targetTurret = atan2f(mouse.y - player.position.y, mouse.x - player.position.x) * RAD2DEG;
			player.turretAngle = RotateTowards(player.turretAngle, targetTurret, 180.0f * dt);

			// Shoot from the tip of the long gun with SPACE
			if (IsKeyPressed(KEY_SPACE) && player.reloadTimer <= 0.0f) {
				float tRad = player.turretAngle * DEG2RAD;
				Vector2 barrelTip = { cosf(tRad) * player.barrelLength, sinf(tRad) * player.barrelLength };
				Vector2 bulletVel = { cosf(tRad) * 550.0f, sinf(tRad) * 550.0f };

				bullets.push_back({ Vector2Add(player.position, barrelTip), bulletVel, true, true });
				player.reloadTimer = 0.8f;
			}
		}

		// --- 2. ENEMY AI LOGIC ---
		if (Enemy.hp > 0 && player.hp > 0)
		{
			if (Enemy.reloadTimer > 0) Enemy.reloadTimer -= dt;

			// Angle from Enemy toward Player
			float angleToPlayer = atan2f(player.position.y - Enemy.position.y, player.position.x - Enemy.position.x) * RAD2DEG;

			// Smoothly turn Enemy hull and turret to face you!
			Enemy.hullAngle = RotateTowards(Enemy.hullAngle, angleToPlayer, 70.0f * dt);
			Enemy.turretAngle = RotateTowards(Enemy.turretAngle, angleToPlayer, 110.0f * dt);

			// Drive toward you until within 300 pixels
			float dist = Vector2Distance(Enemy.position, player.position);
			if (dist > 300.0f) {
				float rad = Enemy.hullAngle * DEG2RAD;
				Enemy.position.x += cosf(rad) * 85.0f * dt;
				Enemy.position.y += sinf(rad) * 85.0f * dt;
			}

			// Fire from the tip of the Enemy's long gun when aimed at you
			float aimDiff = fabsf(angleToPlayer - Enemy.turretAngle);
			while (aimDiff > 180.0f) aimDiff = fabsf(aimDiff - 360.0f);

			if (aimDiff < 12.0f && Enemy.reloadTimer <= 0.0f) {
				float tRad = Enemy.turretAngle * DEG2RAD;
				Vector2 barrelTip = { cosf(tRad) * Enemy.barrelLength, sinf(tRad) * Enemy.barrelLength };
				Vector2 bulletVel = { cosf(tRad) * 500.0f, sinf(tRad) * 500.0f };

				bullets.push_back({ Vector2Add(Enemy.position, barrelTip), bulletVel, false, true });
				Enemy.reloadTimer = 1.8f;
			}
		}

		// --- 3. BULLET UPDATES ---
		for (Bullet& b : bullets) {
			if (!b.active) continue;
			b.position = Vector2Add(b.position, Vector2Scale(b.vel, dt));

			if (b.position.x < 0 || b.position.x > 1000 || b.position.y < 0 || b.position.y > 700) {
				b.active = false;
				continue;
			}

			if (b.fromPlayer && Enemy.hp > 0 && CheckCollisionPointCircle(b.position, Enemy.position, 28.0f)) {
				Enemy.hp -= 25;
				b.active = false;
			}
			else if (!b.fromPlayer && player.hp > 0 && CheckCollisionPointCircle(b.position, player.position, 28.0f)) {
				player.hp -= 25;
				b.active = false;
			}
		}

		// --- 4. DRAW EVERYTHING ---
		BeginDrawing();
		ClearBackground(DARKGREEN);

		auto DrawTank = [](const Tank& t) {
			if (t.hp <= 0) return;

			float halfW = t.texture.width / 2.0f;
			float fullH = (float)t.texture.height;
			float scale = 0.6f;

			float drawW = halfW * scale;
			float drawH = fullH * scale;

			Rectangle hullSrc = { 0, 0, halfW, fullH };
			Rectangle turretSrc = { halfW, 0, halfW, fullH };
			Rectangle dest = { t.position.x, t.position.y, drawW, drawH };

			// Hull rotates around its exact center
			Vector2 hullOrigin = { drawW * 0.5f, drawH * 0.5f };

			// Turret pivot centered on top of the hull
			Vector2 turretOrigin = { drawW * 0.5f, drawH * 0.38f };

			// Both Hull and Turret point DOWN in your PNGs, so -90.0f aligns both to face forward!
			DrawTexturePro(t.texture, hullSrc, dest, hullOrigin, t.hullAngle - 90.0f, WHITE);
			DrawTexturePro(t.texture, turretSrc, dest, turretOrigin, t.turretAngle - 90.0f, WHITE);

			// HP Bar
			DrawRectangle((int)t.position.x - 25, (int)t.position.y - 55, 50, 6, BLACK);
			DrawRectangle((int)t.position.x - 25, (int)t.position.y - 55, (int)(50 * (t.hp / 100.0f)), 6, t.isPlayer ? GREEN : RED);
			};

		DrawTank(player);
		DrawTank(Enemy);

		for (const Bullet& b : bullets) {
			if (b.active) {
				DrawCircleV(b.position, 4.0f, b.fromPlayer ? YELLOW : ORANGE);
			}
		}

		if (Enemy.hp <= 0)  DrawText("VICTORY!", 410, 320, 40, GREEN);
		if (player.hp <= 0) DrawText("DEFEAT!", 420, 320, 40, RED);

		EndDrawing();
	}

	UnloadTexture(playertexture);
	UnloadTexture(enemytexture);
	CloseWindow();

	return 0;
}
