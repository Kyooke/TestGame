#include "PlayScene.h"

#include "Floor.h"
#include "Player.h"
#include "Enemy.h"

PlayScene::PlayScene(GameObject* parent)
    : pFloor_(nullptr), pPlayer_(nullptr),pEnemy_(nullptr)
{
}

void PlayScene::Initialize()
{
    pFloor_ = Instantiate<Floor>(this);
    pPlayer_ = Instantiate<Player>(this);
    pEnemy_ = Instantiate<Enemy>(this);

    pPlayer_->SetFloor(pFloor_);
    pEnemy_->SetFloor(pFloor_);
}

void PlayScene::Update()
{
}

void PlayScene::Draw()
{
}

void PlayScene::Release()
{
}