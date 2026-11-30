#pragma once

class Constant
{
public:
	static constexpr char WALL_BLOCK = 'x';
	static constexpr const char EMPTY_BLOCK = 'o';
	static constexpr const char HERO_BLOCK = 'h';
	static constexpr const char VILLAIN_BLOCK = 'v';
	static constexpr const char FAKE_BLOCK = 'f';
	static constexpr const char INVISIBLE_BLOCK = 'i';
	static constexpr const char BREAKABLE_BLOCK = 'b';
	static constexpr int BLOCK_SIZE = 10;

	// Tamaño original de las mallas base (cube.mesh y el cubo subdividido miden 100)
	static constexpr float MESH_SIZE = 100.0f;
	// Factor para que una malla de MESH_SIZE ocupe exactamente un bloque
	static constexpr float MESH_TO_BLOCK = BLOCK_SIZE / MESH_SIZE;

	// Segundos que el emisor sigue activo en cada casilla
	static constexpr float EXPLOSION_EMIT_TIME = 0.35f;
	// Hasta cuando se destruye: emision + time_to_live_max del script (2.0) + margen
	static constexpr float EXPLOSION_LIFETIME = EXPLOSION_EMIT_TIME + 2.0f + 0.2f;
};

