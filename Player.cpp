#include "Player.h"
#include "Floor.h"
#include "Wall.h"
#include "Enemy.h"

#include "Engine/Input.h"
#include "Engine/Model.h"
#include "Engine/Camera.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    // プレイヤーの移動速度
    const float MOVE_SPEED = 0.3f;
    // 衝突判定に使用するキャラクターの半幅
    const float COLLISION_HALF_SIZE = 0.25f;
    // プレイヤーからカメラまでの距離
    const float CAMERA_DISTANCE =15.0f;
    // マスの中心から端までの距離
    const float TILE_HALF_SIZE = 0.5f;
    // 上下のマップ外表示を防ぐための補正値
    const float CAMERA_EDGE_MARGIN_Z = 0.3f;
    // 床のY座標
    const float FLOOR_HEIGHT = 0.0f;
    // 視線方向と上方向が平行になることを防ぐための補正
    const float TOP_VIEW_RATIO = 0.001f;
    // カメラと注視点の最低垂直距離
    const float MIN_CAMERA_HEIGHT = 0.2f;

#ifdef _DEBUG
    const float PI = 3.14159265f;
    // カメラの水平回転速度
    const float CAMERA_ROTATE_SPEED = 0.03f;
    // カメラの垂直回転速度
    const float CAMERA_TILT_SPEED = 0.02f;
    // 真上からの最大傾斜角度
    const float MAX_CAMERA_TILT = PI * 75.0f / 180.0f;
#endif

    const XMFLOAT3 INITIAL_POSITION = { 2.0f, 1.0f, 2.0f };
    const char MODEL_FILE_PATH[] = "Player_2.fbx";

    // カメラから床に映る範囲
    struct CameraBounds
    {
        float minX;
        float maxX;
        float minZ;
        float maxZ;
    };

    // 指定された範囲内に値を収める
    float ClampValue(float value, float minValue, float maxValue)
    {
        // 表示範囲がマップより大きい場合は中央に合わせる
        if (minValue > maxValue)
        {
            return (minValue + maxValue) * 0.5f;
        }
        if (value < minValue)
        {
            return minValue;
        }
        if (value > maxValue)
        {
            return maxValue;
        }
        return value;
    }

    // カメラの高さを1とした場合に床へ映る範囲を計算する
    CameraBounds CalculateCameraBounds(float angle, float projectionX, float projectionY)
    {
        const float maxValue = (std::numeric_limits<float>::max)();
        CameraBounds bounds = { maxValue, -maxValue, maxValue, -maxValue };

        // 投影行列から表示範囲の比率を取得する
        const float halfWidth = 1.0f / projectionX;
        const float halfHeight = 1.0f / projectionY;
        const float directionX = sinf(angle);
        const float directionZ = -cosf(angle);
        const float rightX = cosf(angle);
        const float rightZ = sinf(angle);
        const float length = std::sqrt(1.0f + TOP_VIEW_RATIO * TOP_VIEW_RATIO);
        const float horizontal = TOP_VIEW_RATIO / length;
        const float vertical = 1.0f / length;

        // 画面の四隅を床に投影する
        for (int y = -1; y <= 1; y += 2)
        {
            for (int x = -1; x <= 1; x += 2)
            {
                const float u = x * halfWidth;
                const float v = y * halfHeight;
                const float rayX = -directionX * horizontal + rightX * u - directionX * vertical * v;
                const float rayY = -vertical + horizontal * v;
                const float rayZ = -directionZ * horizontal + rightZ * u - directionZ * vertical * v;

                // 高さ1のカメラから床までの交点を求める
                const float distance = -1.0f / rayY;
                const float floorX = rayX * distance;
                const float floorZ = rayZ * distance;

                bounds.minX = (std::min)(bounds.minX, floorX);
                bounds.maxX = (std::max)(bounds.maxX, floorX);
                bounds.minZ = (std::min)(bounds.minZ, floorZ);
                bounds.maxZ = (std::max)(bounds.maxZ, floorZ);
            }
        }
        return bounds;
    }
}

Player::Player(GameObject* parent)
    : GameObject(parent, "Player")
{
}

void Player::Initialize()
{
    transform_.position_ = INITIAL_POSITION;
    hPlayer_ = Model::Load(MODEL_FILE_PATH);
}

void Player::Update()
{
    if (pFloor_ == nullptr || pWall_ == nullptr) return;

    UpdateMovement();

    UpdateCamera();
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

// キー入力に応じてプレイヤーを移動させる
void Player::UpdateMovement()
{
    float moveX = 0.0f;
    float moveZ = 0.0f;
    if (Input::IsKey(DIK_W))
    {
        moveZ += 1.0f;
    }
    if (Input::IsKey(DIK_S))
    {
        moveZ -= 1.0f;
    }
    if (Input::IsKey(DIK_A))
    {
        moveX -= 1.0f;
    }
    if (Input::IsKey(DIK_D))
    {
        moveX += 1.0f;
    }
    const float length = std::sqrt(moveX * moveX + moveZ * moveZ);
    if (length == 0.0f)
    {
        return;
    }

    // 斜め移動でも同じ速度になるように正規化する
    moveX = moveX / length * MOVE_SPEED;
    moveZ = moveZ / length * MOVE_SPEED;

    // カメラの向きを基準に移動方向を変換する
    float angle = 0.0f;
#ifdef _DEBUG
    angle = cameraAngle_;
    // 真上を通過する回転設定にも対応する
    if (cameraTilt_ < 0.0f)
    {
        angle += PI;
    }
#endif
    const float rotatedX =
        moveX * cosf(angle) - moveZ * sinf(angle);
    const float rotatedZ =
        moveX * sinf(angle) + moveZ * cosf(angle);
    moveX = rotatedX;
    moveZ = rotatedZ;

    // 軸ごとに判定することで壁に沿った移動を可能にする
    const float nextX = transform_.position_.x + moveX;
    if (CanStandAt(nextX, transform_.position_.z))
    {
        transform_.position_.x = nextX;
    }
    const float nextZ = transform_.position_.z + moveZ;
    if (CanStandAt(transform_.position_.x, nextZ))
    {
        transform_.position_.z = nextZ;
    }
}

// 指定した位置にプレイヤーが立てるか判定する
bool Player::CanStandAt(float x, float z) const
{
    if (pFloor_ == nullptr || pWall_ == nullptr)
    {
        return false;
    }
    const float left = x - COLLISION_HALF_SIZE;
    const float right = x + COLLISION_HALF_SIZE;
    const float front = z + COLLISION_HALF_SIZE;
    const float back = z - COLLISION_HALF_SIZE;

    // 四隅すべてに床が存在するか確認する
    const bool isOnFloor =
        pFloor_->IsFloorAt(left, front) &&
        pFloor_->IsFloorAt(right, front) &&
        pFloor_->IsFloorAt(left, back) &&
        pFloor_->IsFloorAt(right, back);
    if (!isOnFloor)
    {
        return false;
    }

    // 四隅が壁に重なっていないか確認する
    const bool isWall =
        pWall_->IsWallAt(left, front) ||
        pWall_->IsWallAt(right, front) ||
        pWall_->IsWallAt(left, back) ||
        pWall_->IsWallAt(right, back);
    return !isWall;
}

// プレイヤーにカメラを追従させる
void Player::UpdateCamera()
{
    XMFLOAT3 cameraTarget = transform_.position_;
    float angle = 0.0f;
    float tilt = 0.0f;
#ifdef _DEBUG
    UpdateDebugCamera();
    angle = cameraAngle_;
    tilt = cameraTilt_;
#endif
    const float directionX = sinf(angle);
    const float directionZ = -cosf(angle);

    // デバッグ時に傾けている場合はプレイヤーを中心に円周移動する
    if (tilt > 0.0f)
    {
        const float radius = CAMERA_DISTANCE * sinf(tilt);
        const float height = CAMERA_DISTANCE * cosf(tilt);
        XMFLOAT3 cameraPosition =
        {
            cameraTarget.x + directionX * radius,
            cameraTarget.y + height,
            cameraTarget.z + directionZ * radius
        };
        Camera::SetPosition(cameraPosition);
        Camera::SetTarget(cameraTarget);
        return;
    }

    float cameraY = cameraTarget.y + CAMERA_DISTANCE;
    const int mapWidth = pFloor_->GetMapWidth();
    const int mapHeight = pFloor_->GetMapHeight();
    DirectX::XMFLOAT4X4 projection;
    DirectX::XMStoreFloat4x4(&projection, Camera::GetProjectionMatrix());

    // 投影行列から画面に映る範囲を求め、マップ内に収める
    if (mapWidth > 0 && mapHeight > 0 && projection._11 > 0.0f && projection._22 > 0.0f)
    {
        const CameraBounds bounds = CalculateCameraBounds(angle, projection._11, projection._22);

        // 上下の境界のみ少し内側に補正する
        const float minX = -TILE_HALF_SIZE;
        const float minZ = -TILE_HALF_SIZE + CAMERA_EDGE_MARGIN_Z;
        const float maxX = static_cast<float>(mapWidth) - TILE_HALF_SIZE;
        const float maxZ = static_cast<float>(mapHeight) - TILE_HALF_SIZE - CAMERA_EDGE_MARGIN_Z;

        // マップが表示範囲より小さい場合はカメラを低くする
        const float maxHeightX = (maxX - minX) / (bounds.maxX - bounds.minX);
        const float maxHeightZ = (maxZ - minZ) / (bounds.maxZ - bounds.minZ);
        const float maxHeight = (std::min)(maxHeightX, maxHeightZ);
        cameraY = (std::min)(cameraY, FLOOR_HEIGHT + maxHeight);
        cameraY = (std::max)(cameraY, cameraTarget.y + MIN_CAMERA_HEIGHT);
        const float floorDistance = cameraY - FLOOR_HEIGHT;

        // カメラが移動できる範囲を計算する
        const float cameraMinX = minX - bounds.minX * floorDistance;
        const float cameraMaxX = maxX - bounds.maxX * floorDistance;
        const float cameraMinZ = minZ - bounds.minZ * floorDistance;
        const float cameraMaxZ = maxZ - bounds.maxZ * floorDistance;

        const float radius = (cameraY - cameraTarget.y) * TOP_VIEW_RATIO;
        const float desiredCameraX = cameraTarget.x + directionX * radius;
        const float desiredCameraZ = cameraTarget.z + directionZ * radius;
        const float cameraX = ClampValue(desiredCameraX, cameraMinX, cameraMaxX);
        const float cameraZ = ClampValue(desiredCameraZ, cameraMinZ, cameraMaxZ);

        // 注視点も同じ量だけ動かし、見下ろす角度を維持する
        cameraTarget.x += cameraX - desiredCameraX;
        cameraTarget.z += cameraZ - desiredCameraZ;
        XMFLOAT3 cameraPosition = { cameraX, cameraY, cameraZ };
        Camera::SetPosition(cameraPosition);
        Camera::SetTarget(cameraTarget);
        return;
    }

    // マップや投影行列が無効な場合は通常の追従カメラを使用する
    const float radius = (cameraY - cameraTarget.y) * TOP_VIEW_RATIO;
    XMFLOAT3 cameraPosition =
    {
        cameraTarget.x + directionX * radius,
        cameraY,
        cameraTarget.z + directionZ * radius
    };
    Camera::SetPosition(cameraPosition);
    Camera::SetTarget(cameraTarget);
}

#ifdef _DEBUG
// 十字キーでプレイヤーを中心にカメラを回転させる
void Player::UpdateDebugCamera()
{
    if (Input::IsKey(DIK_LEFT))
    {
        cameraAngle_ += CAMERA_ROTATE_SPEED;
    }
    if (Input::IsKey(DIK_RIGHT))
    {
        cameraAngle_ -= CAMERA_ROTATE_SPEED;
    }
    if (Input::IsKey(DIK_UP))
    {
        cameraTilt_ -= CAMERA_TILT_SPEED;
    }
    if (Input::IsKey(DIK_DOWN))
    {
        cameraTilt_ += CAMERA_TILT_SPEED;
    }
    while (cameraAngle_ >= 2.0f * PI)
    {
        cameraAngle_ -= 2.0f * PI;
    }
    while (cameraAngle_ < 0.0f)
    {
        cameraAngle_ += 2.0f * PI;
    }
    cameraTilt_ = ClampValue(cameraTilt_, 0.0f, MAX_CAMERA_TILT);

    // Spaceキーで真上に戻す
    if (Input::IsKey(DIK_SPACE))
    {
        cameraAngle_ = 0.0f;
        cameraTilt_ = 0.0f;
    }
}
#endif
