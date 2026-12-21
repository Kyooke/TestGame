#include "HunterPlayer.h"
#include "Engine/Model.h"
#include "Engine/Input.h"
#include "Ally.h"
#include <cmath>

HunterPlayer::HunterPlayer(GameObject* parent)
    : Player(parent)
{
}

void HunterPlayer::Initialize()
{
    Player::Initialize();

    const int model = Model::Load("Enemy.fbx");
    if (model >= 0) SetPlayerModel(model);
}

void HunterPlayer::Update()
{
    Player::Update();

    if (!Input::IsKey(DIK_F)) return;

    for (Ally* ally : allies_)
    {
        if (ally == nullptr || ally->IsOni()) continue;

        const XMFLOAT3 pos = ally->GetPosition();

        if (SameSquare(transform_.position_.x, transform_.position_.z, pos.x, pos.z))
        {
            ally->BecomeOni();
            break;
        }
    }
}

bool HunterPlayer::SameSquare(float x1, float z1, float x2, float z2) const
{
    return std::round(x1) == std::round(x2) &&
        std::round(z1) == std::round(z2);
}