#include "Labyrinth.h"

#include <iostream>
#include <cmath>
#include <algorithm>
#include <random>

#include "Wall.h"
#include "Villain.h"

void
Labyrinth::createLabyrinth(std::string stageFileName) {
	std::ifstream stageFile;
	stageFile.open(stageFileName);

	// Read the number of files and columns
	stageFile >> numRows >> numCols;

	string wallMaterial, floorMaterial;
	stageFile >> wallMaterial >> floorMaterial >> lightType;

	vector<vector<Block*>> matrix = vector<vector<Block*>>(numRows, vector<Block*>(numCols, 0));

	auto B = Constant::BLOCK_SIZE;

	// --- Suelo y Cielo ---

	createFloor();
	createSky();

	mSM->setSkyPlane(true, Plane(Vector3::UNIT_Y, 0), "Examples/CloudySky", 1000, 20, true, 1.0f, 100, 100);

	// --- Construcción del laberinto ---
	int iRow = 0, iCol = 0;
	char cell; // siguiente celda, puede ser 'x' u 'o'
	// Tenemos que hacer la clase abstracta "Block" que tendra de hijos "Solid", "Empty" y a futuro "Breakable"
	while (iRow < numRows) {
		iCol = 0;
		while (iCol < numCols) {
			stageFile >> cell;

			Vector3 iniPos(Constant::BLOCK_SIZE * iCol, 0, Constant::BLOCK_SIZE * iRow);

	
			if (cell == Constant::EMPTY_BLOCK) { // Inserta un bloque vacio (suelo)
				SceneNode* floorNode = nLabyrinthFloors->createChildSceneNode();
				Empty* empty = new Empty(iniPos, floorNode, mSM); // En este caso en la constructora no asigna entidad
				matrix[iRow][iCol] = empty;
			}
			else if (cell == Constant::WALL_BLOCK) { // Inserta un bloque lleno (muro)
				SceneNode* wallNode = nLabyrinthWalls->createChildSceneNode();
				Wall* wall = new Wall(iniPos, wallNode, mSM); // Internamente en la constructora se asigna la entidad al nodo

				wall->setScale(Vector3(Constant::MESH_TO_BLOCK));

				wall->setMaterialName(wallMaterial);
				matrix[iRow][iCol] = wall;
			}
			else if (cell == Constant::HERO_BLOCK){
				mHero = new Hero(iniPos, nHeroNode, mSM);
				nHeroNode->setScale(Vector3(Constant::BLOCK_SIZE / 10.0f));
				mHero->setInitialPosition(iniPos);

				SceneNode* floorNode = nLabyrinthFloors->createChildSceneNode();
				Empty* empty = new Empty(iniPos, floorNode, mSM);
				matrix[iRow][iCol] = empty;
			}
			else if (cell == Constant::VILLAIN_BLOCK){
				mVillain = new Villain(iniPos, nVillainNode, mSM);
				mVillain->setScale(Vector3(Constant::BLOCK_SIZE / 250.0f));

				mVillain->setInitialPosition(iniPos);

				SceneNode* floorNode = nLabyrinthFloors->createChildSceneNode();
				Empty* empty = new Empty(iniPos, floorNode, mSM);
				matrix[iRow][iCol] = empty;
			}
			else if (cell == Constant::FAKE_BLOCK) { // Inserta un bloque lleno (muro)
				SceneNode* fakeNode = nLabyrinthWalls->createChildSceneNode();
				FakeBlock* fake = new FakeBlock(iniPos, fakeNode, mSM); // Internamente en la constructora se asigna la entidad al nodo

				fake->setScale(Vector3(Constant::MESH_TO_BLOCK));

				fake->setMaterialName(wallMaterial);
				matrix[iRow][iCol] = fake;
			}
			else if (cell == Constant::INVISIBLE_BLOCK) { // Inserta un bloque lleno (muro)
				SceneNode* inviNode = nLabyrinthWalls->createChildSceneNode();
				InvisibleBlock* invisible = new InvisibleBlock(iniPos, inviNode, mSM); // Internamente en la constructora se asigna la entidad al nodo

				invisible->setScale(Vector3(Constant::MESH_TO_BLOCK));
				blocks.push_back(invisible);

				invisible->setMaterialName(wallMaterial);
				matrix[iRow][iCol] = invisible;
			}
			else if (cell == Constant::BREAKABLE_BLOCK) {
				SceneNode* breakNode = nLabyrinthWalls->createChildSceneNode();
				BreakableBlock* breakable = new BreakableBlock(iniPos, breakNode, mSM);

				breakable->setScale(Vector3(Constant::MESH_TO_BLOCK));
				blocks.push_back(breakable);

				breakable->setMaterialName(wallMaterial);
				matrix[iRow][iCol] = breakable;
			}

			iCol++;
		}
		iRow++;
	}

	stageFile.close();

	mapa = move(matrix);

	// Crea las luces
	createLights();
}

void 
Labyrinth::createFloor() {
	float B = Constant::BLOCK_SIZE;

	float anchoX = B * numCols - B;   // eje X = columnas
	float largoZ = B * numRows - B;   // eje Z = filas

	MeshManager::getSingleton().createPlane(
		"FloorTileMesh", ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME,
		Plane(Vector3::UNIT_Y, 0),
		Constant::BLOCK_SIZE * numCols, B * numRows,
		1, 1, true, 1,
		numCols, numRows,              // la textura se repite una vez por bloque
		Vector3::UNIT_Z);

	Entity* floor = mSM->createEntity("FloorTileMesh");
	floor->setMaterialName(floorMaterial);
	floor->setCastShadows(false);      // el suelo solo recibe sombra
	SceneNode* fn = mSM->getRootSceneNode()->createChildSceneNode(
		Vector3((numCols - 1) * B / 2, -B / 2, (numRows - 1) * B / 2));
	fn->attachObject(floor);
}

Block*&
Labyrinth::getBlock(Ogre::Vector3 pos) {
	float halfSize = Constant::BLOCK_SIZE / 2.0f;

	float posX = pos.x;
	float posZ = pos.z;

	int col = floor((pos.x + halfSize) / Constant::BLOCK_SIZE);
	int row = floor((pos.z + halfSize) / Constant::BLOCK_SIZE);

	return mapa[row][col];
}

Block* Labyrinth::blockAt(int row, int col) {
	if (row < 0 || row >= numRows || col < 0 || col >= numCols) return nullptr;
	return mapa[row][col];
}

bool
Labyrinth::blockCenterReached(Ogre::Vector3 difference, Ogre::Vector3 dir) {
	return difference.dotProduct(dir) >= 0.0f;
}

bool Labyrinth::canMoveTo(int row, int col) {
	if (row < 0 || row >= numRows || col < 0 || col >= numCols) return false;
	Block* b = mapa[row][col];
	return b != nullptr && b->canPassThrough();
}

void 
Labyrinth::stepForward(Character* character, float speed, Real time, Block* nextBlock) {
	if (character->isStill())
		return;

	Vector3 currentPos = character->getPosition();
	Vector3 dir = character->getGridOrientation();
	float halfSize = Constant::BLOCK_SIZE / 2.0f;

	// Calcular en qué celda está actualmente
	int col = floor((currentPos.x + halfSize) / Constant::BLOCK_SIZE);
	int row = floor((currentPos.z + halfSize) / Constant::BLOCK_SIZE);

	// El centro del bloque [row][col] está EXACTAMENTE en estas coordenadas:
	Vector3 blockCenter(
		col * Constant::BLOCK_SIZE,
		currentPos.y,
		row * Constant::BLOCK_SIZE
	);

	// Siguiente posición si se moviera
	Vector3 charNewPos = currentPos + (dir * speed * time);
	Vector3 difference = charNewPos - blockCenter;

	// Si enfrente hay una pared/bloque no traspasable Y con este movimiento al menos se alcanza el centro:
	if (!nextBlock->canPassThrough() && blockCenterReached(difference, dir)) {
		// Se coloca exactamente en el centro del bloque actual y no se mueve más
		character->setPosition(blockCenter);
		character->setNextDirection(Vector3::ZERO);
		character->setDirection(Vector3::ZERO);
		return;
	}

	// Si el camino está libre o aún no ha llegado al centro, avanza libremente
	character->move(dir * speed * time);
}

void
Labyrinth::moveCharacter(Character* character, Real time) {
	Vector3 charPos = character->getPosition();
	float halfSize = Constant::BLOCK_SIZE / 2.0f;

	// 1. Obtener la celda actual en la matriz
	// X -> Columnas, Z -> Filas
	int currentCol = floor((charPos.x + halfSize) / Constant::BLOCK_SIZE);
	int currentRow = floor((charPos.z + halfSize) / Constant::BLOCK_SIZE);

	currentCol = max(0, min(currentCol, numCols - 1));
	currentRow = max(0, min(currentRow, numRows - 1));

	Block* charBlock = mapa[currentRow][currentCol];

	// 2. Obtener el bloque de ENFRENTE según la dirección actual
	Vector3 gridDir = character->getGridOrientation();

	int frontCol = currentCol + gridDir.x;
	int frontRow = currentRow + gridDir.z;

	Block* inFrontBlock = mapa[frontRow][frontCol];

	// Centro exacto del bloque actual en coordenadas 3D
	Vector3 blockCenter(
		currentCol * Constant::BLOCK_SIZE,
		charPos.y,
		currentRow * Constant::BLOCK_SIZE
	);

	if (!character->isDirectionModified()) {
		stepForward(character, character->getSpeed(), time, inFrontBlock);
	}
	else {
		// Obtener el bloque de la nueva dirección deseada (nextDir)
		Vector3 nextDir = character->getNexDirVector();

		int newCol = currentCol + nextDir.x;
		int newRow = currentRow + nextDir.z;

		Block* newDirBlock = mapa[newRow][newCol];

		// calcula la diferencia entre la nueva posicion y el centro del bloque actual
		Vector3 charNewPos = charPos + (gridDir * character->getSpeed() * time);
		Vector3 difference = charNewPos - blockCenter;

		// Situaciones potenciales:
		// Giro de 180°
		if (character->is180Turn()) {
			character->rotateToNewDirection();
			stepForward(character, character->getSpeed(), time, inFrontBlock);
		}
		// Giro válido a 90°
		else if (newDirBlock->canPassThrough() && blockCenterReached(difference, gridDir)) {
			character->setPosition(blockCenter); // Clavar en el centro exacto antes de rotar, para evitar solapamientos entre las paredes
			character->rotateToNewDirection();
		}
		// No se puede girar (es un muro o no ha llegado al centro)
		else {
			stepForward(character, character->getSpeed(), time, inFrontBlock);
		}
	}
}

// El movimiento del villano sigue la siguiente logica:
// 1. Se calcula la celda actual y su centro
// 2. Si ha llegado al centro del bloque y ha cambiado de celda, se calcula la nueva dirección:
//   - Si el héroe está cerca, se calcula la dirección hacia él (priorizando el eje con mayor diferencia)
//   - Si el héroe está lejos, se elige una dirección aleatoria que no sea un muro
void Labyrinth::moveVillain(Villain* villain, Ogre::Real time) {
	Vector3 pos = villain->getPosition();
	Vector3 dir = villain->getGridOrientation();
	float halfSize = Constant::BLOCK_SIZE / 2.0f;

	// Calcula la celda actual en la matriz y su centro
	int col = floor((pos.x + halfSize) / Constant::BLOCK_SIZE);
	int row = floor((pos.z + halfSize) / Constant::BLOCK_SIZE);
	col = max(0, min(col, numCols - 1));
	row = max(0, min(row, numRows - 1));

	Vector3 center(col * Constant::BLOCK_SIZE, pos.y, row * Constant::BLOCK_SIZE);

	// Para evitar que calcule durante varios frames la misma celda, solo recalcula la dirección si ha llegado al centro del bloque y ha cambiado de celda
	bool reachedCenter = blockCenterReached(pos - center, dir);
	bool newCell = (row != villain->LastRow() || col != villain->LastCol());

	if (reachedCenter && newCell) {
		villain->LastRow() = row;
		villain->LastCol() = col;

		static std::mt19937 rng(std::random_device{}());

		Vector3 heroPos = mHero->getPosition();
		float difX = heroPos.x - center.x;
		float difZ = heroPos.z - center.z;

		float distance = sqrt(difX * difX + difZ * difZ);
		bool chase = distance < Constant::BLOCK_SIZE * 7;

		auto passable = [&](const Vector3& d) {
			return canMoveTo(row + (int)d.z, col + (int)d.x);
			};

		Vector3 chosen = Vector3::ZERO;

		mVillain->setChasing(chase);

		// ---- PERSECUCIÓN ----
		if (chase) {
			Vector3 dirX(difX > 0 ? 1 : -1, 0, 0);
			Vector3 dirZ(0, 0, difZ > 0 ? 1 : -1);

			Vector3 primary, secondary;
			if (fabs(difX) >= fabs(difZ)) { primary = dirX; secondary = dirZ; }
			else { primary = dirZ; secondary = dirX; }

			bool secondaryUseful = (primary == dirX) ? (fabs(difZ) > 0.01f) : (fabs(difX) > 0.01f);

			if (passable(primary)) {
				chosen = primary;
			}
			else if (secondaryUseful && passable(secondary)) {
				chosen = secondary;
			}
			else {
				std::vector<Vector3> others = {
					Vector3(1, 0, 0), Vector3(-1, 0, 0),
					Vector3(0, 0, 1), Vector3(0, 0, -1)
				};
				others.erase(std::remove_if(others.begin(), others.end(),
					[&](const Vector3& d) { return d == primary || (secondaryUseful && d == secondary); }),
					others.end());

				std::shuffle(others.begin(), others.end(), rng);
				for (const Vector3& d : others) {
					if (passable(d)) { chosen = d; break; }
				}
			}
		}
		// ---- PATRULLA ----
		else {
			std::vector<Vector3> options;
			const Vector3 all[4] = {
				Vector3(1, 0, 0), Vector3(-1, 0, 0),
				Vector3(0, 0, 1), Vector3(0, 0, -1)
			};

			// Direcciones transitables que no sean volver por donde ha venido
			for (const Vector3& d : all) {
				if (dir != Vector3::ZERO && d == -dir) continue;
				if (passable(d)) options.push_back(d);
			}
			std::cout << options.size() << endl;

			if (!options.empty()) {
				std::uniform_int_distribution<int> pick(0, (int)options.size() - 1);
				chosen = options[pick(rng)];
			}
			// Si options está vacía (callejón sin salida), chosen sigue en ZERO
			// y el fallback de abajo lo hace volver atrás.
		}

		// Si todo falla, marcha atrás y se reinicia la patrulla
		if (chosen == Vector3::ZERO) {
			chosen = -dir;
		}

		villain->setPosition(center);
		villain->setNextDirection(chosen);
	}

	moveCharacter(villain, time);
}

bool Labyrinth::heroTouchesVillain() {
	if (!mHero || !mVillain) return false;
	return mHero->getAABB().intersects(mVillain->getAABB());
}

bool Labyrinth::checkHeroCollision() {
	if (!heroTouchesVillain())
		return true;

	mHero->lives()--; // pierde una vida

	if (mHero->lives() > 0) { 
		mHero->restartPosition(); // reinicia las posiciones del heroe y del villano
		mVillain->restartPosition();

		return true;
	}

	return false; // fin del juego
}

void 
Labyrinth::createLights() {
	const float B = Constant::BLOCK_SIZE;

	if (lightType == "directional") {
		// --- DIRECTIONAL ---
		mDirLight = mSM->createLight("DirLight");
		mDirLight->setType(Light::LT_DIRECTIONAL);
		mDirLight->setDiffuseColour(1.0f, 1.0f, 1.0f);
		mDirLight->setSpecularColour(1.0f, 1.0f, 1.0f);

		SceneNode* nDir = mSM->getRootSceneNode()->createChildSceneNode();
		nDir->attachObject(mDirLight);
		nDir->setDirection(Vector3(-1, -1, -0.5f));
	}
	else if (lightType == "spotlight") {
		// --- SPOTLIGHT ---
		mSpotLight = mSM->createLight("SpotLight");
		mSpotLight->setType(Light::LT_SPOTLIGHT);
		mSpotLight->setDiffuseColour(1.0f, 1.0f, 1.0f);
		mSpotLight->setSpecularColour(1.0f, 1.0f, 1.0f);
		mSpotLight->setSpotlightFalloff(1.0f);
		mSpotLight->setSpotlightRange(Degree(B * 6), Degree(B * 7));   // cono interior y exterior
		mSpotLight->setAttenuation(B * 20, 1.0f, 0.0f, 0.0f);    // alcance suficiente

		nSpot = mSM->getRootSceneNode()->createChildSceneNode();
		nSpot->attachObject(mSpotLight);
		nSpot->setDirection(Vector3(0, -1, 0));
	}
	else if (lightType == "point") {
		// --- POINT ---
		mPointLight = mSM->createLight("PointLight");
		mPointLight->setType(Light::LT_POINT);
		mPointLight->setDiffuseColour(1.0f, 1.0f, 1.0f);
		mPointLight->setSpecularColour(1.0f, 1.0f, 1.0f);
		mPointLight->setAttenuation(B * 6, 1.0f, 0.0f, 0.0f);

		nPoint = mSM->getRootSceneNode()->createChildSceneNode();
		nPoint->attachObject(mPointLight);
	}

	updateLights();
}

void 
Labyrinth::updateLights() {
	if (!mHero) return;
	Vector3 h = mHero->getPosition();
	const float B = Constant::BLOCK_SIZE;

	if(lightType == "spotlight") nSpot->setPosition(h.x, B * 6, h.z);    // misma x y z que el héroe, por encima
	else if (lightType == "point") nPoint->setPosition(h.x, B * 0.75f, h.z + B); // sobre su cabeza
}

void 
Labyrinth::spawnExplosionFx(const Vector3& pos) {
	static int id = 0;                       // nombre unico por sistema
	const float B = Constant::BLOCK_SIZE;

	ParticleSystem* ps = mSM->createParticleSystem("BombSmoke" + std::to_string(id++), "Bomb/Smoke");
	ps->setCastShadows(false);

	// Zona de emision = el bloque entero (la caja se centra en el nodo)
	if (ParticleEmitter* em = ps->getEmitter(0)) {
		em->setParameter("width", std::to_string(B));
		em->setParameter("height", std::to_string(B));
		em->setParameter("depth", std::to_string(B));
	}

	SceneNode* node = nBombs->createChildSceneNode(pos);
	node->attachObject(ps);
	ps->setEmitting(true);

	explosions.push_back({ ps, node, 0.0f, false });
}

void 
Labyrinth::updateExplosions(Real dt) {
	for (auto it = explosions.begin(); it != explosions.end(); ) {
		it->elapsed += dt;

		if (!it->stopped && it->elapsed >= Constant::EXPLOSION_EMIT_TIME) {
			it->ps->setEmitting(false);      // deja de emitir; las vivas acaban solas
			it->stopped = true;
		}

		if (it->elapsed >= Constant::EXPLOSION_LIFETIME) {
			mSM->destroyParticleSystem(it->ps);   // lo desengancha del nodo
			mSM->destroySceneNode(it->node);
			it = explosions.erase(it);
		}
		else ++it;
	}
}

// Llamar desde ~Labyrinth(), ANTES de que se destruya el SceneManager
void 
Labyrinth::clearExplosions() {
	for (auto& e : explosions) {
		mSM->destroyParticleSystem(e.ps);
		mSM->destroySceneNode(e.node);
	}
	explosions.clear();
}

// explodeBomb con el humo. Se crea un efecto en el centro y en cada casilla por la
// que pasa la llama (vacias y destruibles). En el muro indestructible no hay humo.
void 
Labyrinth::explodeBomb(Bomb* bomb) {
	const float B = Constant::BLOCK_SIZE;
	Vector3 bPos = bomb->getPosition();
	int col = (int)floor((bPos.x + B / 2) / B);
	int row = (int)floor((bPos.z + B / 2) / B);

	// Centro del bloque (fila, columna) en coordenadas del mundo
	auto cellCenter = [&](int r, int c) { return Vector3(c * B, 0, r * B); };

	if (Block* centre = blockAt(row, col)) centre->breakBlock();
	spawnExplosionFx(cellCenter(row, col));

	bool right = true, left = true, up = true, down = true;

	// Procesa una casilla: devuelve false si la llama debe parar ahi
	auto spread = [&](int r, int c) -> bool {
		Block* b = blockAt(r, c);
		if (!b) return false;                       // fuera del mapa

		if (b->isBreakable()) {                     // destruible: se rompe y la llama sigue
			b->breakBlock();
			spawnExplosionFx(cellCenter(r, c));
			return true;
		}
		if (b->canPassThrough()) {                  // vacio: la llama pasa
			spawnExplosionFx(cellCenter(r, c));
			return true;
		}
		return false;                               // indestructible: para, sin humo
		};

	for (int i = 1; i <= bomb->getRange(); ++i) {
		if (right) right = spread(row, col + i);
		if (left)  left = spread(row, col - i);
		if (up)    up = spread(row + i, col);
		if (down)  down = spread(row - i, col);

		if (!right && !left && !up && !down) break;
	}
}

void Labyrinth::createSky() {
	if (mSky) return;                              // por si createLabyrinth se llama dos veces

	const float B = Constant::BLOCK_SIZE;
	mSkyNear = B * 150.0f;                         // distancia minima a la camara
	mSkyFar = B * 250.0f;                         // distancia maxima (la farClip es 10000)

	Camera* cam = mSM->getCamera("Cam");        // creada en IG2Project::setupScene
	SceneNode* camNode = mSM->getSceneNode("nCam");    // nodo al que esta unida la camara
	if (!cam || !camNode) return;

	// Tamano para llenar la pantalla a la distancia maxima, con margen
	const float h = 2.0f * mSkyFar * std::tan(cam->getFOVy().valueRadians() * 0.5f) * 1.3f;
	const float w = h * std::max(cam->getAspectRatio(), 2.0f);

	mSky = mSM->createBillboardSet(1);
	mSky->setMaterialName("Sky/SpaceSky");
	mSky->setDefaultDimensions(w, h);
	mSky->createBillboard(Vector3::ZERO);          // billboard_type point: mira a la camara
	mSky->setRenderQueueGroup(RENDER_QUEUE_BACKGROUND);   // se dibuja el primero, al fondo
	mSky->setCastShadows(false);

	// Hijo de la camara: la sigue siempre y esta delante (-Z local)
	mSkyNode = camNode->createChildSceneNode(Vector3(0, 0, -mSkyFar));
	mSkyNode->attachObject(mSky);
}

void Labyrinth::updateSky(Real dt) {
	if (!mSkyNode) return;

	mSkyTime += std::min((float)dt, 0.05f);

	// 0 -> 1 -> 0 en bucle: se acerca a la camara y vuelve a alejarse
	const float s = 0.5f - 0.5f * std::cos(mSkyTime * Math::TWO_PI / mSkyPeriod);
	const float d = mSkyFar + (mSkyNear - mSkyFar) * s;
	mSkyNode->setPosition(0, 0, -d);
}

void Labyrinth::destroySky() {
	if (mSky) {
		if (mSky->isAttached()) {
			mSky->detachFromParent();
		}
		if (mSM) {
			mSM->destroyBillboardSet(mSky);
		}
		mSky = nullptr;
	}

	if (mSkyNode) {
		if (mSkyNode->getParent()) {
			mSkyNode->getParent()->removeChild(mSkyNode);
		}
		if (mSM) {
			mSM->destroySceneNode(mSkyNode);
		}
		mSkyNode = nullptr;
	}
}