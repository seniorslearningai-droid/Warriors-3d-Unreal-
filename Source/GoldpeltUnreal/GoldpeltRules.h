// The rules of the game: movement, platforms, creatures and the boss.
// Nothing in this file depends on Unreal, so the rules can be tested on their own (see Tests/).
// Units and axes match the web game: metres, Y up, and the path runs towards negative Z.
#pragma once
#include <cmath>
#include <vector>

namespace Goldpelt
{
struct Solid
{
	bool Box = false; float X = 0, Z = 0, HX = 0, HZ = 0, R = 0, Top = 0, H = 0; bool On = true;
	bool Climb = false; float ClimbMin = 0, ClimbMax = 0; float Bounce = 0; bool Drop = false; int Move = 0;
	float Reach = 0, Speed = 0, HomeX = 0, HomeTop = 0;
	float DX = 0, DY = 0, Hold = 0, Pop = 0;
};
struct Foe { bool Spiky = false; float X = 0, Y = 0, Z = 0, HomeX = 0, HomeZ = 0, Range = 3, Dir = 1, Dead = 0, KX = 0, KZ = 0, Yaw = 0; bool Flat = false; };
struct Pickup { float X = 0, Y = 0, Z = 0; bool Got = false; bool Live = true; };
struct Thorn { float X = 0, Y = 0, Z = 0, R = 1; };
struct Checkpoint { float X = 0, Y = 0, Z = 0; bool Lit = false; };
struct RollingLog { bool On = false; float X = 0, Y = 0, Z = 0, VY = 0, Spin = 0; };

struct Rules
{
	// Fixed step: call Tick() sixty times a second
	float DT = 1.0f / 60.0f;
	float CatRadius = 0.4f, CatHeight = 1.15f;
	float GoalY = 13.0f, GoalZ = -199.0f;
	float Pi = 3.14159265f;

	std::vector<Solid> Solids; std::vector<Foe> Foes; std::vector<Pickup> Coins; std::vector<Pickup> Flies; std::vector<Pickup> Feathers;
	std::vector<Thorn> Thorns; std::vector<Checkpoint> Checkpoints; std::vector<RollingLog> Logs;
	int GateIn = -1, GateOut = -1;

	// What the player is asking for
	float InX = 0, InY = 0; bool JumpHeld = false;

	// Goldpelt
	float X = 0, Y = 0, Z = 0, VX = 0, VY = 0, VZ = 0, Yaw = 0;
	int Ground = -1, Wall = -1; float Coyote = 0, JumpBuffer = 0, PounceBuffer = 0, Dash = 0, Safe = 0, Lock = 0, Squash = 0;
	bool Dashed = false, Climbing = false, Cut = false;

	// The adventure so far
	float Time = 0, Clock = 0, Fade = 0, WinTime = 0; int Hearts = 3, MaxHearts = 3, CoinCount = 0, FlyCount = 0, Reached = -1;
	bool Fight = false, Beaten = false, Won = false;
	float LogTimer = 0, LogSide = 1;

	// Old Gnash. 0 waiting, 1 turning, 2 winding up, 3 charging, 4 dizzy, 5 ouch, 6 asleep
	int BossState = 0, BossHearts = 3; float BossX = 0, BossZ = -177, BossYaw = 0, BossTimer = 0, BossVX = 0, BossVZ = 0;

	float Mix(float a, float b, float k) { return a + (b - a) * k; }
	float Limit(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
	float Ease(float k) { return 1.0f - std::exp(-DT * k); }
	float Length(float a, float b) { return std::sqrt(a * a + b * b); }
	float Wrap(float a) { return std::atan2(std::sin(a), std::cos(a)); }

	void PressJump() { JumpBuffer = 0.13f; }
	void PressPounce() { PounceBuffer = 0.13f; }

	bool Near(int i, float x, float z, float r)
	{
		Solid& s = Solids[i];
		if (s.Box) { return std::fabs(x - s.X) < s.HX + r && std::fabs(z - s.Z) < s.HZ + r; }
		return Length(x - s.X, z - s.Z) < s.R + r;
	}

	void Hurt(float fromX, float fromZ)
	{
		if (Safe > 0 || Fade > 0 || Won) { return; }
		Hearts -= 1; Safe = 1.6f;
		float dx = X - fromX, dz = Z - fromZ, l = Length(dx, dz);
		if (l < 0.001f) { l = 1; }
		VX = dx / l * 8; VZ = dz / l * 8; VY = 7; Lock = 0.3f; Dash = 0; Climbing = false;
		if (Hearts <= 0) { Fade = 0.9f; }
	}

	void Spawn()
	{
		X = 0; Y = 0.1f; Z = 0;
		if (Reached >= 0) { Y = Checkpoints[Reached].Y + 0.1f; Z = Checkpoints[Reached].Z; }
		VX = 0; VY = 0; VZ = 0; Yaw = Pi; Dash = 0; Safe = 1.2f; Climbing = false; Ground = -1; Wall = -1; Lock = 0; JumpBuffer = 0; PounceBuffer = 0; Fade = 0;
		if (!Beaten) { Fight = false; BossState = 0; BossHearts = 3; BossX = 0; BossZ = -177; BossYaw = 0; BossTimer = 0; }
	}

	void Restart()
	{
		Clock = 0; Hearts = MaxHearts; FlyCount = 0; Reached = -1; Fight = false; Beaten = false; Won = false; WinTime = 0; LogTimer = 0;
		for (int i = 0; i < Size(Coins); ++i) { Coins[i].Got = false; }
		for (int i = 0; i < Size(Flies); ++i) { Flies[i].Got = false; }
		for (int i = 0; i < Size(Feathers); ++i) { Feathers[i].Got = false; }
		for (int i = 0; i < Size(Checkpoints); ++i) { Checkpoints[i].Lit = false; }
		for (int i = 0; i < Size(Logs); ++i) { Logs[i].On = false; }
		for (int i = 0; i < Size(Foes); ++i) { Foes[i].Dead = 0; Foes[i].X = Foes[i].HomeX; Foes[i].Z = Foes[i].HomeZ; }
		Spawn();
	}

	void MovePlatforms()
	{
		for (int i = 0; i < Size(Solids); ++i)
		{
			Solid& s = Solids[i];
			s.DX = 0; s.DY = 0;
			if (s.Move == 1) { float n = s.HomeX + std::sin(Time * s.Speed) * s.Reach; s.DX = n - s.X; s.X = n; }
			if (s.Move == 2) { float n = s.HomeTop + std::sin(Time * s.Speed) * s.Reach; s.DY = n - s.Top; s.Top = n; }
			if (s.Drop)
			{
				float old = s.Top;
				if (Ground == i) { s.Hold += DT; s.Top -= (s.Hold > 0.35f ? 2.4f : 0.3f) * DT; }
				else { s.Hold = 0; s.Top = std::fmin(s.HomeTop, s.Top + 3 * DT); }
				s.DY = s.Top - old;
			}
			s.Pop *= std::exp(-DT * 6);
		}
		if (GateIn >= 0) { Solids[GateIn].On = Fight; }
		if (GateOut >= 0) { Solids[GateOut].On = !Beaten; }
	}

	void PushOutOfWalls()
	{
		Wall = -1;
		for (int i = 0; i < Size(Solids); ++i)
		{
			Solid& s = Solids[i];
			if (!s.On || (s.Bounce > 0 && VY <= 0) || !Near(i, X, Z, CatRadius) || Y >= s.Top - 0.06f || Y + CatHeight <= s.Top - s.H) { continue; }
			if (Ground >= 0 && s.Top - Y < 0.36f) { Y = s.Top; continue; }
			if (s.Box)
			{
				float px = s.HX + CatRadius - std::fabs(X - s.X), pz = s.HZ + CatRadius - std::fabs(Z - s.Z);
				if (px < pz) { float g = X < s.X ? -1 : 1; X = s.X + g * (s.HX + CatRadius); if (VX * g < 0) { VX = 0; } }
				else
				{
					float g = Z < s.Z ? -1 : 1; Z = s.Z + g * (s.HZ + CatRadius); if (VZ * g < 0) { VZ = 0; }
					if (s.Climb && g > 0 && X > s.ClimbMin - 0.3f && X < s.ClimbMax + 0.3f) { Wall = i; }
				}
			}
			else
			{
				float dx = X - s.X, dz = Z - s.Z, l = Length(dx, dz);
				if (l < 0.01f) { l = 0.01f; }
				X = s.X + dx / l * (s.R + CatRadius); Z = s.Z + dz / l * (s.R + CatRadius);
			}
		}
	}

	void MoveCat()
	{
		if (Ground >= 0) { X += Solids[Ground].DX; Y += Solids[Ground].DY; }
		JumpBuffer -= DT; PounceBuffer -= DT; Safe -= DT; Lock -= DT; Squash *= std::exp(-DT * 9);
		if (Ground >= 0) { Coyote = 0.1f; } else { Coyote -= DT; }
		float ix = InX, iz = -InY, il = Length(ix, iz);
		if (il > 1) { ix /= il; iz /= il; }
		if (Lock > 0 || Fade > 0) { ix = 0; iz = 0; }

		if (PounceBuffer > 0 && !Dashed && Dash <= 0 && Lock <= 0 && Fade <= 0)
		{
			if (il > 0.2f) { Yaw = std::atan2(ix, iz); }
			VY = Ground >= 0 ? 3.2f : 3.6f; Dash = 0.26f; Dashed = true; PounceBuffer = 0; Climbing = false; Ground = -1; Coyote = 0;
		}
		if (Dash > 0) { Dash -= DT; VX = std::sin(Yaw) * 15.5f; VZ = std::cos(Yaw) * 15.5f; }
		else
		{
			float grip = Ground >= 0 ? 14.0f : Lock > 0 ? 1.0f : 7.5f;
			// Diagonal leaps carry further, so corner platforms are in reach
			float speed = 8 * (Ground >= 0 ? 1.0f : 1 + 0.44f * std::fabs(ix * iz));
			VX = Mix(VX, ix * speed, Ease(grip)); VZ = Mix(VZ, iz * speed, Ease(grip));
		}
		if (Length(ix, iz) > 0.15f && Dash <= 0 && !Climbing) { Yaw += Wrap(std::atan2(ix, iz) - Yaw) * Ease(15); }

		if (Wall >= 0 && iz < -0.3f && Dash <= 0) { Climbing = true; Yaw = Pi; VY = 4.8f; VX = ix * 4; Dashed = false; }
		else if (Climbing) { Climbing = false; if (iz < -0.3f && Wall < 0) { VY = 7.5f; VZ = -6; } }

		if (JumpBuffer > 0 && Fade <= 0)
		{
			if (Climbing) { Climbing = false; VY = 11; VZ = 9; Yaw = 0; Lock = 0.22f; JumpBuffer = 0; }
			else if (Coyote > 0) { VY = 12.6f; JumpBuffer = 0; Coyote = 0; Ground = -1; Cut = true; Squash = -0.25f; }
		}
		if (Cut && !JumpHeld && VY > 5) { VY = 5; Cut = false; }
		if (VY <= 0) { Cut = false; }
		if (!Climbing) { VY = std::fmax(VY - (VY < 0 ? 36.0f : 30.0f) * DT, -24.0f); }

		X += VX * DT; Z += VZ * DT; PushOutOfWalls();
		float oldY = Y; Y += VY * DT; Ground = -1;
		for (int i = 0; i < Size(Solids); ++i)
		{
			Solid& s = Solids[i];
			if (!s.On || !Near(i, X, Z, CatRadius * 0.6f)) { continue; }
			if (VY <= 0 && oldY >= s.Top - (s.Bounce > 0 ? 1.1f : 0.14f) - std::fabs(s.DY) && Y <= s.Top)
			{
				Y = s.Top;
				if (s.Bounce > 0) { VY = s.Bounce; Dashed = false; Cut = false; s.Pop = 1; Ground = -1; break; }
				if (VY < -6) { Squash = 0.28f; }
				VY = 0; Ground = i;
				if (Dash <= 0) { Dashed = false; }
			}
			else if (VY > 0 && oldY + CatHeight <= s.Top - s.H + 0.12f && Y + CatHeight > s.Top - s.H) { Y = s.Top - s.H - CatHeight; VY = 0; }
		}
		if (Y < -1.7f && Fade <= 0) { Hearts -= 1; Fade = 0.9f; }
	}

	void MoveCreatures()
	{
		bool pouncing = Dash > 0;
		for (int i = 0; i < Size(Foes); ++i)
		{
			Foe& f = Foes[i];
			if (f.Dead > 0) { f.Dead += DT; if (!f.Flat) { f.X += f.KX * DT; f.Z += f.KZ * DT; } continue; }
			float dx = X - f.X, dz = Z - f.Z, l = Length(dx, dz), mx = f.Dir, mz = 0;
			if (l < 5 && std::fabs(Y - f.Y) < 2) { if (l > 0.001f) { mx = dx / l; mz = dz / l; } }
			else { if (f.X > f.HomeX + f.Range) { f.Dir = -1; } if (f.X < f.HomeX - f.Range) { f.Dir = 1; } mz = Limit(f.HomeZ - f.Z, -1, 1); }
			float v = f.Spiky ? 1.3f : 1.7f;
			f.X = Limit(f.X + mx * v * DT, f.HomeX - f.Range - 0.2f, f.HomeX + f.Range + 0.2f); f.Z = Limit(f.Z + mz * v * DT, f.HomeZ - f.Range, f.HomeZ + f.Range); f.Yaw = std::atan2(mx, mz);
			if (Fade > 0 || l > 1.05f || Y > f.Y + 1.15f || Y + CatHeight < f.Y) { continue; }
			bool above = VY < 0 && Y > f.Y + 0.45f;
			if (pouncing || (above && !f.Spiky))
			{
				f.Dead = 0.001f; f.Flat = !pouncing; f.KX = std::sin(Yaw) * 9; f.KZ = std::cos(Yaw) * 9; CoinCount += 1;
				if (!pouncing) { VY = JumpHeld ? 13.0f : 9.0f; Dashed = false; Cut = false; Squash = -0.2f; }
			}
			else { Hurt(f.X, f.Z); }
		}
		for (int i = 0; i < Size(Thorns); ++i) { Thorn& t = Thorns[i]; if (Y < t.Y + 0.6f && Y > t.Y - 1 && Length(X - t.X, Z - t.Z) < t.R + 0.15f) { Hurt(t.X, t.Z); } }
		// Logs roll only while Goldpelt is on or near that stretch
		if (-Z > 118 && -Z < 154)
		{
			LogTimer -= DT;
			if (LogTimer <= 0)
			{
				LogTimer = 1.55f; LogSide = -LogSide;
				for (int i = 0; i < Size(Logs); ++i) { RollingLog& g = Logs[i]; if (!g.On) { g.On = true; g.X = LogSide * 2.6f; g.Y = 11.62f; g.Z = -152.4f; g.VY = 0; break; } }
			}
		}
		for (int i = 0; i < Size(Logs); ++i)
		{
			RollingLog& g = Logs[i];
			if (!g.On) { continue; }
			g.Z += 6.2f * DT; g.Spin += 10 * DT;
			if (g.Z > -128) { g.VY -= 25 * DT; g.Y += g.VY * DT; }
			if (g.Y < -3) { g.On = false; }
			if (std::fabs(X - g.X) < 2.2f && std::fabs(Z - g.Z) < 0.8f && Y < g.Y + 0.5f && Y + CatHeight > g.Y - 0.6f) { Hurt(X, g.Z - 1); }
		}
		if (Ground >= 0)
		{
			for (int i = 0; i < Size(Checkpoints); ++i)
			{
				Checkpoint& c = Checkpoints[i];
				if (i > Reached && -Z > -c.Z - 1 && -Z < -c.Z + 22 && Y > c.Y - 1) { Reached = i; Hearts = MaxHearts; for (int k = 0; k <= i; ++k) { Checkpoints[k].Lit = true; } }
			}
		}
	}

	void SetBoss(int state) { BossState = state; BossTimer = 0; }

	void MoveBoss()
	{
		float d = -Z; BossTimer += DT;
		if (!Fight && !Beaten && Fade <= 0 && d > 161.5f && d < 183) { Fight = true; SetBoss(1); }
		if (!Fight || Fade > 0) { return; }
		float dx = X - BossX, dz = Z - BossZ, l = Length(dx, dz), aim = std::atan2(dx, dz);
		if (l < 0.001f) { l = 1; }
		if (BossState == 1) { BossYaw += Wrap(aim - BossYaw) * Ease(5); if (BossTimer > 0.8f) { SetBoss(2); } }
		else if (BossState == 2)
		{
			if (BossTimer < 0.55f) { BossYaw += Wrap(aim - BossYaw) * Ease(6); }
			if (BossTimer > 0.95f - (3 - BossHearts) * 0.12f) { SetBoss(3); float v = 14 + (3 - BossHearts) * 1.7f; BossVX = std::sin(BossYaw) * v; BossVZ = std::cos(BossYaw) * v; }
		}
		else if (BossState == 3)
		{
			BossX += BossVX * DT; BossZ += BossVZ * DT;
			if (std::fabs(BossX) > 9 || BossZ < -181 || BossZ > -161) { BossX = Limit(BossX, -9, 9); BossZ = Limit(BossZ, -181, -161); SetBoss(4); }
		}
		else if (BossState == 4) { if (BossTimer > 3) { SetBoss(1); } }
		else if (BossState == 5) { if (BossTimer > 0.7f) { SetBoss(1); BossTimer = 0.2f; } }
		if (l < 1.95f && Y < 15.7f)
		{
			bool strike = Dash > 0 || (VY < 0 && Y > 14.1f);
			if (BossState == 4 && strike)
			{
				BossHearts -= 1; SetBoss(5); VX = dx / l * 9; VZ = dz / l * 9; VY = 10; Dash = 0; Lock = 0.3f; Safe = std::fmax(Safe, 1.0f);
				if (BossHearts <= 0) { SetBoss(6); Fight = false; Beaten = true; CoinCount += 10; }
			}
			else if (BossState == 3) { Hurt(BossX, BossZ); }
			else if (l < 1.7f && BossState != 5) { X = BossX + dx / l * 1.7f; Z = BossZ + dz / l * 1.7f; }
		}
	}

	float Reach3(Pickup& p) { float a = X - p.X, b = Y + 0.6f - p.Y, c = Z - p.Z; return std::sqrt(a * a + b * b + c * c); }

	void CollectThings()
	{
		if (Fade > 0) { return; }
		for (int i = 0; i < Size(Coins); ++i) { if (!Coins[i].Got && Reach3(Coins[i]) < 1.15f) { Coins[i].Got = true; CoinCount += 1; } }
		for (int i = 0; i < Size(Flies); ++i) { if (!Flies[i].Got && Reach3(Flies[i]) < 1.15f) { Flies[i].Got = true; FlyCount += 1; if (FlyCount % 25 == 0 && Hearts < MaxHearts) { Hearts += 1; } } }
		for (int i = 0; i < Size(Feathers); ++i) { if (!Feathers[i].Got && Reach3(Feathers[i]) < 1.4f) { Feathers[i].Got = true; } }
		if (Beaten && Ground >= 0 && Length(X, Z - GoalZ) < 3.6f) { Won = true; WinTime = 0; }
	}

	int FeatherCount() { int n = 0; for (int i = 0; i < Size(Feathers); ++i) { if (Feathers[i].Got) { n += 1; } } return n; }

	void Tick()
	{
		Time += DT;
		if (Won) { WinTime += DT; return; }
		Clock += DT;
		MovePlatforms(); MoveCat(); MoveCreatures(); MoveBoss(); CollectThings();
		if (Fade > 0) { Fade -= DT; if (Fade <= 0) { if (Hearts <= 0) { Hearts = MaxHearts; FlyCount = FlyCount > 10 ? FlyCount - 10 : 0; } Spawn(); } }
	}

	template <typename T> int Size(const std::vector<T>& v) { return static_cast<int>(v.size()); }
};
}
