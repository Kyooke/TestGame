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

    if (pFloor_ != nullptr && pPlayer_ != nullptr)
    {
        pPlayer_->SetFloor(pFloor_);
    }

    if (pFloor_ != nullptr && pEnemy_ != nullptr)
    {
        pEnemy_->SetFloor(pFloor_);
    }
	if (pPlayer_ != nullptr && pEnemy_ != nullptr)
    {
        pEnemy_->SetPlayer(pPlayer_);
    }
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