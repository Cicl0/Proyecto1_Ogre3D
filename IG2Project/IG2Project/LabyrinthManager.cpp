#include "LabyrinthManager.h"

void
LabyrinthManager::setup() {

	removeAnimSky(); // elimina la intro (si existe) y libera memoria

	stages = {
		"Labyrinths/stage1.txt",
		"Labyrinths/stage2.txt",
		"Labyrinths/stage3.txt"
	};

	currentStage = 2;

	// Información del juego (primero la etiqueta, luego el cuadro de texto)
	infoLabel = mTrayMgr->createLabel(
		OgreBites::TL_BOTTOMRIGHT, "infoLabel", "Stage: ", 200);
	infoText = mTrayMgr->createTextBox(
		OgreBites::TL_BOTTOMRIGHT, "infoText", "Game Info:", 200, 100);


	laby = new Labyrinth(mSM, stages[currentStage]); // en la constructora se genera todo el laberinto a partir del "file"

	mHero = laby->getHero();

	if (mAppCtx) {
		if(laby->getHero()) mAppCtx->addInputListener(laby->getHero());
		if(laby->getVillain()) mAppCtx->addInputListener(laby->getVillain());
		if(laby) mAppCtx->addInputListener(laby);
		for (auto b : laby->getBlocksVector()) {
			mAppCtx->addInputListener(b);
		}
	}
}

void
LabyrinthManager::setupStartAnimation() {
	startAnim = new StartAnimation(mSM, mAppCtx);
	createAnimSky(); // crea el cielo de la intro (la camara de la intro es fija y mira hacia -Z)
	lavaWobble();
	createHollowSphere(); // crea la esfera hueca de lava que se ve desde la camara de la intro
}

void 
LabyrinthManager::frameRendered(const Ogre::FrameEvent& evt) {
	if (startAnim) {

		if (startAnim->startRequested()) {
			// Se hace aquí y no en keyPressed: no se puede modificar la lista de
			// listeners mientras ApplicationContext la recorre para despachar la tecla.
			delete startAnim;          // el destructor libera toda la intro
			startAnim = nullptr;

			setup();                   // crea el laberinto
			if (mOnGameStart) mOnGameStart();   // IG2Project coloca la cámara del juego
		}
		return;
	}

	if (!laby) return;

	if (laby->getHero()) {
		laby->moveCharacter(laby->getHero(), evt.timeSinceLastFrame);
	}
	if (laby->getVillain()) {
		laby->moveVillain(laby->getVillain(), evt.timeSinceLastFrame);
	}
	if (laby->checkHeroCollision() && laby->getHero() && laby->getHero()->lives() <= 0) {
		// fin de juego: mostrar mensaje, parar el movimiento, etc.
		if (mAppCtx && mAppCtx->getRoot()) {
			mAppCtx->getRoot()->queueEndRendering();
		}
		return;
	}

	vector<Bomb*>& bombs = laby->getBombs();
	for (auto it = bombs.begin(); it != bombs.end(); ) {
		if ((*it)->hasExploded()) {
			mAppCtx->removeInputListener(*it);
			laby->explodeBomb(*it);
			delete* it;
			it = bombs.erase(it);
		}
		else it++;
	}

	laby->updateExplosions(evt.timeSinceLastFrame);
	laby->updateSky(evt.timeSinceLastFrame);
	laby->updateLights();
	updateInfo();
}

bool
LabyrinthManager::keyPressed(const OgreBites::KeyboardEvent& evt) {
	if (evt.keysym.sym == SDLK_SPACE) {
		spawnBomb();
	}
	return true;
}

void LabyrinthManager::updateInfo() {
	std::stringstream ss;
	ss << "Vidas: " << (mHero ? mHero->lives() : 0) << "\n"
		<< "Puntos: " << laby->Points() << "\n";
	infoText->setText(ss.str());
	ss.str("");
	ss << "Stage: " << currentStage + 1;
	infoLabel->setCaption(ss.str());
}

void
LabyrinthManager::spawnBomb() {
	if (laby->getBombsSpawned() >= laby->getMaxBombs()) return; // No se pueden spawnear mas y hay que esperar a que exploten

	Block* block(laby->getBlock(mHero->getPosition())); // Coje el bloque en el que esta el heroe
	if (!block->canSetBomb()) return; // Si no se puede colocar la bomba no hace nada 

	Vector3 bPos = block->getPosition(); // La posicion de la bomba es el centro del bloque en el que se encuentra
	SceneNode* nBombs = mSM->getSceneNode("nBombs");
	SceneNode* bNode = nBombs->createChildSceneNode();
	Bomb* bomb = new Bomb(bPos, bNode, mSM);
	block->setBomb(true);
	mAppCtx->addInputListener(bomb);

	laby->getBombs().push_back(bomb);
}

void 
LabyrinthManager::createAnimSky() {
Ogre::Plane skyPlane;
	skyPlane.normal = Ogre::Vector3::UNIT_Z;
	skyPlane.d = 1000.0f;

	mSM->setSkyPlane(
		true,
		skyPlane,
		"SpaceSkyZoomLightMat",
		18.0f,   // Escala del plano
		1.0f,     // 1.0 para ver la imagen completa sin repetirla 5 veces
		true,
		0.0f,     // 0.0 evita deformación esférica que estire los bordes
		16, 16
	);
}

// Hay que llamarla al empezar la partida: el plano del cielo esta pensado para la camara
// de la intro y no debe verse con la camara del juego.
void 
LabyrinthManager::removeAnimSky() {
	mSM->setSkyRenderingEnabled(false);
}

void 
LabyrinthManager::lavaWobble() {
	if (!mSM) return;

	if (mSM->hasEntity("introFloor")) {
		Ogre::Entity* ent = mSM->getEntity("introFloor");
		ent->setMaterialName("LavaWobbleMat");
		ent->setCastShadows(false);      // el suelo solo recibe sombra
	}
}

void 
LabyrinthManager::createHollowSphere() {
	if (!mSM) return;

	// Creamos una esfera prefabricada de Ogre y le asignamos el material con Lambert + huecos
	Ogre::Entity* sphereEnt = mSM->createEntity("hollowLavaSphere", Ogre::SceneManager::PT_SPHERE);
	sphereEnt->setMaterialName("SphereLambertHollowMat");
	sphereEnt->setCastShadows(true); // la esfera solo recibe sombra

	Ogre::SceneNode* rootNode = mSM->getRootSceneNode();
	Ogre::SceneNode* sphereNode = rootNode->createChildSceneNode("hollowLavaSphereNode");
	sphereNode->attachObject(sphereEnt);

	// Ajusta posición y escala según dónde quieras situarla (por ejemplo, visible desde la cámara)
	sphereNode->setPosition(0.0f, 8.0f, -15.0f);
	sphereNode->setScale(0.15f, 0.15f, 0.15f); // PT_SPHERE tiene radio ~100 unidades en Ogre
}

void 
LabyrinthManager::removeHollowSphere() {
	if (!mSM) return;

	if (mSM->hasEntity("hollowLavaSphere")) {
		Ogre::Entity* sphereEnt = mSM->getEntity("hollowLavaSphere");
		if (sphereEnt->isAttached()) {
			sphereEnt->detachFromParent();
		}
		mSM->destroyEntity(sphereEnt);
	}

	if (mSM->hasSceneNode("hollowLavaSphereNode")) {
		Ogre::SceneNode* sphereNode = mSM->getSceneNode("hollowLavaSphereNode");
		if (sphereNode->getParent()) {
			sphereNode->getParent()->removeChild(sphereNode);
		}
		mSM->destroySceneNode(sphereNode);
	}
}