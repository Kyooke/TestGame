#include "Player.h"
#include "Floor.h"
#include "Wall.h"
#include "Engine/Input.h"
#include "Engine/Model.h"
#include "Engine/Camera.h"

namespace
{
    const float MOVE_SPEED = 0.3f;
}
Player::Player(GameObject* parent)
	: GameObject(parent, "Player"), pFloor_(nullptr),pWall_(nullptr)
{
}

void Player::Initialize()
{
	transform_.position_.y = 1.0f;
    transform_.position_.x = 2.0f;
    transform_.position_.z = 2.0f;
    hPlayer_ = Model::Load("Player_2.fbx");
}

void Player::Update()
{
    XMFLOAT3 nextPosition = transform_.position_;

    if (Input::IsKey(DIK_W)) nextPosition.z += MOVE_SPEED;
    if (Input::IsKey(DIK_S)) nextPosition.z -= MOVE_SPEED;
    if (Input::IsKey(DIK_A)) nextPosition.x -= MOVE_SPEED;
    if (Input::IsKey(DIK_D)) nextPosition.x += MOVE_SPEED;

    if (pFloor_ == nullptr||pWall_==nullptr) return;

    const float halfSize = 0.25f;
    // Playerの四隅がすべて床の上にあるか確認
    bool isOnFloor =
        pFloor_->IsFloorAt(nextPosition.x - halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x + halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x - halfSize, nextPosition.z + halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x + halfSize, nextPosition.z + halfSize);

    // Playerの四隅が壁に重なっていないか確認
    bool isWall =
        pWall_->IsWallAt(nextPosition.x - halfSize, nextPosition.z - halfSize) ||
        pWall_->IsWallAt(nextPosition.x + halfSize, nextPosition.z - halfSize) ||
        pWall_->IsWallAt(nextPosition.x - halfSize, nextPosition.z + halfSize) ||
        pWall_->IsWallAt(nextPosition.x + halfSize, nextPosition.z + halfSize);

    if (isOnFloor && !isWall)
    {
        transform_.position_ = nextPosition;
    }
    // カメラをPlayerに追従させる
    XMFLOAT3 camPos =
    {
        transform_.position_.x,
        transform_.position_.y + 5.0f,
        transform_.position_.z - 10.0f
    };

    XMFLOAT3 camTarget = transform_.position_;

    Camera::SetPosition(camPos);
    Camera::SetTarget(camTarget);
}

void Player::Draw()
{
	
	if (hPlayer_ >= 0)
	{
		Model::SetTransform(hPlayer_, transform_);
		Model::Draw(hPlayer_);
	}
}

void Player::Release()
{
}
