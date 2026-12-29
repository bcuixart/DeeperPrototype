#include "LevelObjectDog.hh"
#include "Level/Level.hh"

LevelObjectDog::LevelObjectDog(const Vector2& position, Level* level)
{
    _bounds = { position.x, position.y, kWidth, kHeight };
    _level = level;
}

void LevelObjectDog::Update(const float deltaTime) 
{
	_waterSubmersionThisFrame = _level->GetObjectWaterSubmersion(this);
    const bool nearSurface = _waterSubmersionThisFrame > 0.0f && _waterSubmersionThisFrame < 0.9f;
    _isDiving = false;

    _coyoteTimer = ((_isGrounded && _waterSubmersionThisFrame <= 0.0f) || nearSurface) ? kCoyoteTime : std::max(0.0f, _coyoteTimer - deltaTime);
    const bool jumpPressedThisFrame = _inputJump && !_inputJumpPrev;
    _jumpInputBufferTimer = jumpPressedThisFrame ? kJumpInputBufferTime : std::max(0.0f, _jumpInputBufferTimer - deltaTime);
    _barkCooldownTimer = std::max(0.0f, _barkCooldownTimer - deltaTime);
    _digCooldownTimer = std::max(0.0f, _digCooldownTimer - deltaTime);
    if (_isGrounded || nearSurface) _canDoBarkJump = true;

    switch (_state)
    {
        case DogState::Default:
            Update_Default(deltaTime);
            break;
        case DogState::Sliding:
            Update_Sliding(deltaTime);
            break;
        case DogState::InTerrain:
            Update_InTerrain(deltaTime);
            break;
        case DogState::Stunned:
            Update_Stunned(deltaTime);
            break;
        default:
            break;
    }

    _inputJumpPrev = _inputJump;
    _inputDigPrev = _inputDig;
    _inputBarkPrev = _inputBark;
    _inputTerrainUpPrev = _inputTerrainUp;
    _inputTerrainDownPrev = _inputTerrainDown;
    _inputAxisXPrev = _inputAxisX;

    //printf("Dog %d state: %d, position: (%.2f, %.2f), velocity: (%.2f, %.2f), grounded: %s\n", _slot, static_cast<int>(_state), _bounds.x, _bounds.y, GetVelocityX(), GetVelocityY(), _isGrounded ? "true" : "false");
}

void LevelObjectDog::Update_Default(const float deltaTime)
{
    // Since we're in control, the interactions are in our name
    _interactionCauseSlot = _slot;
    _interactionDepth = 0;

    const bool submerged = _waterSubmersionThisFrame > 0.0f;

    // Dig mechanic
	bool digging = false;
    if (_inputDig && !_isJumping && (submerged || fabsf(GetVelocityX()) <= kWalkSpeed))
    {
		digging = true;
        if (_waterSubmersionThisFrame > 0.0f)
        {
            _isDiving = true;
            AddVelocityY(kDiveAccel * deltaTime);
        }
        else if (_isGrounded && _digCooldownTimer <= 0.0f)
        {
            _level->DigAt(this, { _bounds.x + kDigHorizontalOffset, _bounds.y + _bounds.height },
                { _bounds.x + _bounds.width - kDigHorizontalOffset, _bounds.y + _bounds.height });

            _digCooldownTimer = kDigCooldownTime;
        }
    }

    // Coyote time accounts for grounded check, input buffer accounts for input
    // We can't jump if we're moving upwards faster than the jump velocity (can only happen if rising quickly out of the water)
    if (_coyoteTimer > 0.0f && _jumpInputBufferTimer > 0.0f && !_isJumping && !digging && GetVelocityY() >= kJumpVelocity)
    {
        StartJump();
    }
    else if (_isJumping)
    {
        _jumpTimer -= deltaTime;
        
        // Stop jump if button is released, timer is over, digging or bumped into ceiling
        if (GetVelocityY() >= 0.0f) _isJumping = false;
        else if (!_inputJump || _jumpTimer <= 0.0f)
        {
            _isJumping = false;
            SetVelocityY(GetVelocityY() * kJumpReleasedVelocityMultiplier);
        }
        else SetVelocityY(kJumpVelocity);
    }

    // Bark and bark jump mechanic
    if (_inputBark && !_inputBarkPrev && _barkCooldownTimer <= 0.0f)
    {
        if (_canDoBarkJump && !digging && GetVelocityY() >= kBarkJumpVelocity)
        {
            DoBarkJump();
        }

        _barkCooldownTimer = kBarkCooldown;
        _level->BarkAt(this);
    }

    if (_inputAxisX > 0.0f) _isFacingLeft = false;
    else if (_inputAxisX < 0.0f) _isFacingLeft = true;

    const float v = GetVelocityX();
    const float target = kWalkSpeed * _inputAxisX;

    float walkRampTime = 0.0f;
    if (_isGrounded && !submerged && surfaceWalkAccelerationMap.find(_surfaceTypeStandingOn) != surfaceWalkAccelerationMap.end())
        walkRampTime = surfaceWalkAccelerationMap.at(_surfaceTypeStandingOn);

    const bool slippery = walkRampTime > 0.0f;
    const bool releasedThisTick = (_inputAxisX == 0.0f && _inputAxisXPrev != 0.0f);

    if (digging && !submerged)
    {
        // Digging overrides walking: grippy ground stops us dead, ice/air leave it to friction/momentum
        if (_isGrounded && !slippery) SetVelocityX(0.0f);
    }
    else if (target != 0.0f)
    {
        // Steering is only possible if our input would make us faster than the current momentum,
        // or if we're slow enough to turn around
		// And if we're digging, we don't want to steer at all, since the dog should dig straight down.
        const bool sameDir = (v == 0.0f) || ((v > 0.0f) == (target > 0.0f));
        const bool canSteer = sameDir ? fabsf(v) < fabsf(target) : fabsf(v) <= kWalkSpeed;

        if (canSteer) { SetVelocityX(DefaultMoveVelocity(v, target, walkRampTime, deltaTime)); }
    }
    else if (releasedThisTick && !slippery && fabsf(v) <= kWalkSpeed)
    {
        // Letting go of the walk input stops us dead, but only at walking speed or slower and on grippy surfaces.
        // In any other case (faster than walking, or on ice) it's friction that stops us.
        SetVelocityX(0.0f);
    }
}

float LevelObjectDog::DefaultMoveVelocity(float v, float target, float rampTime, float dt)
{
	// If rampTime is 0 or less, we instantly snap to the target velocity
    if (rampTime <= 0.0f) return target;

	// Otherwise we're on a slippery surface and we gradually accelerate towards the target velocity
    const float maxDelta = kWalkSpeed / rampTime * dt;
    return v + Clamp(target - v, -maxDelta, maxDelta);
}

void LevelObjectDog::Update_Sliding(const float deltaTime)
{
    // Since we're in control, the interactions are in our name
    _interactionCauseSlot = _slot;
    _interactionDepth = 0;

	// Stop sliding if we're in water
	if (_waterSubmersionThisFrame > 0.0f) { _state = DogState::Default; return; }

    // Stop sliding if you're grounded but not on a slope
    if (_isGrounded && _surfaceTypeStandingOn != SurfaceType::SlopedLeftGround && _surfaceTypeStandingOn != SurfaceType::SlopedRightGround) { _state = DogState::Default; return; }

    // Stop sliding if you're not grounded and not falling (you keep sliding if you're falling)
    if (!_isGrounded && GetVelocityY() < 0.0f) { _state = DogState::Default; return; }

    // Stop sliding if you hit an obstacle that stops your horizontal movement
    if (GetVelocityX() == 0.0f) { _state = DogState::Default; return; }

	_isFacingLeft = (GetVelocityX() < 0.0f);

    // Coyote time accounts for grounded check, input buffer accounts for input
    if (_coyoteTimer > 0.0f && _jumpInputBufferTimer > 0.0f && GetVelocityY() >= kJumpVelocity)
    {
        StartJump();

        _state = DogState::Default;
        return;
    }

    // Bark and bark jump mechanic
    if (_inputBark && !_inputBarkPrev && _barkCooldownTimer <= 0.0f)
    {
        if (_canDoBarkJump && GetVelocityY() >= kBarkJumpVelocity)
        {   
            DoBarkJump(); 
            _state = DogState::Default;
        } 

        _barkCooldownTimer = kBarkCooldown;
        _level->BarkAt(this);
    }
}

void LevelObjectDog::Update_InTerrain(const float deltaTime)
{
    // Since we're in control, the interactions are in our name
    _interactionCauseSlot = _slot;
    _interactionDepth = 0;

    _coyoteTimer = 0.0f;
    _jumpInputBufferTimer = 0.0f;
    _isJumping = false;
    _jumpTimer = 0.0f;
    _canDoBarkJump = true;
    _isGrounded = false;

    // We might be stunned while in terrain
    _stunTimer = std::min(_stunTimer, kStunMaxTime);
    _stunTimer = std::max(0.0f, _stunTimer - deltaTime);

    // Check if the dog is centered on the target tile
    bool centeredOnTargetTile = _level->IsObjectCenteredOnTerrainTile(this, _terrainTargetTileX, _terrainTargetTileY);

    if (centeredOnTargetTile)
    {
        // Reset desired move speed to not override possible inertia
        _terrainDesiredMoveSpeed = 0.0f;

        // Check if we exited terrain
        if (!_level->IsTileTerrain(_terrainTargetTileX, _terrainTargetTileY))
        {
            _state = (_stunTimer > 0.0f) ? DogState::Stunned : DogState::Default;
            return;
        }

        float velX = GetVelocityX();
        float velY = GetVelocityY();
        // If the velocities are not zero, it means inertia is affecting us.
        // No control for us, then!
        if (velX != 0.0f || velY != 0.0f) return;
        if (_stunTimer > 0.0f) return;

        int8_t inputDeltaX = 0;
        int8_t inputDeltaY = 0;

        // If no inertia, move because of input
        if (_inputAxisX > 0.0f) { _isFacingLeft = false; inputDeltaX = 1; }
        else if (_inputAxisX < 0.0f) { _isFacingLeft = true; inputDeltaX = -1; }

        if (_inputTerrainDown) inputDeltaY = 1;
        else if (_inputTerrainUp) inputDeltaY = -1;

        // If no input, do nothing
        if (inputDeltaX == 0 && inputDeltaY == 0) return;

        // Otherwise, check if the movement is possible
        int8_t deltaX, deltaY;
        _level->GetTerrainMovementDelta(_terrainTargetTileX, _terrainTargetTileY, _terrainTargetTileX + inputDeltaX, _terrainTargetTileY + inputDeltaY, deltaX, deltaY, false);

        if (deltaX == 0 && deltaY == 0) return;

        // If the movement is possible, set the new target tile and desired move speed
        _terrainTargetTileX = _terrainTargetTileX + deltaX;
        _terrainTargetTileY = _terrainTargetTileY + deltaY;
        _terrainDesiredMoveSpeed = kInputTerrainMoveSpeed;
    }

    // Otherwise, if the dog is not centered on the target tile, it will continue moving towards 
    // Whatever happens next, it shall be determined upon reaching the next tile
}

void LevelObjectDog::Update_Stunned(const float deltaTime)
{
    _coyoteTimer = 0.0f;
    _jumpInputBufferTimer = 0.0f;
    _isJumping = false;
    _jumpTimer = 0.0f;
    _canDoBarkJump = false;

    _stunTimer = std::min(_stunTimer, kStunMaxTime);
    _stunTimer = std::max(0.0f, _stunTimer - deltaTime);

    if (GetVelocityX() > 0.0f) _isFacingLeft = false;
    else if (GetVelocityX() < 0.0f) _isFacingLeft = true;

    // Return to default state when stunned time is over, landed (or in water) and moving at walk speed or less
    if (fabsf(GetVelocityX()) <= kWalkSpeed && _stunTimer <= 0.0f && (_isGrounded || _waterSubmersionThisFrame > 0.0f)) { _state = DogState::Default; return; }
}

void LevelObjectDog::StartJump()
{
    if (_isJumping) return;

    SetVelocityY(kJumpVelocity);

    _isJumping = true;
    _jumpTimer = kJumpHoldTime;

    _coyoteTimer = 0.0f;
    _jumpInputBufferTimer = 0.0f;
}

void LevelObjectDog::DoBarkJump()
{
    _canDoBarkJump = false;

    if (_isJumping) _isJumping = false;
    SetVelocityY(kBarkJumpVelocity);
}

void LevelObjectDog::StunAddVelocity(const LevelObject* stunner, const float velX, const float velY, const float stunTime)
{
    if (stunner == nullptr) return;
    if (stunner == this) return;

    if (_state == DogState::InTerrain) return;

    AddVelocityX(velX);
    AddVelocityY(velY);

    Stun(stunner, stunTime);
}

void LevelObjectDog::StunSetVelocity(const LevelObject* stunner, const float velX, const float velY, const float stunTime)
{
    if (stunner == nullptr) return;
    if (stunner == this) return;

    if (_state == DogState::InTerrain) return;

    SetVelocityX(velX);
    SetVelocityY(velY);

    Stun(stunner, stunTime);
}

void LevelObjectDog::Stun(const LevelObject* stunner, const float stunTime)
{
    if (stunner == nullptr) return;
    
    if (_state == DogState::InTerrain) return;

    _state = DogState::Stunned;

    if (stunTime > _stunTimer)
    {
        _stunTimer = stunTime;
    }

    // Set the interaction cause and depth based on the stunner
    // A very good question here is whether or not it can change the interaction cause and depth if it is already stunned by another stunner
    // and what happens when stunned by something with no cause (ball affected by gravity): should those points count as the dog's or nobody's?
    if (stunner->GetInteractionCauseSlot() == kInteractionNoCause) return;

    _interactionCauseSlot = stunner->GetInteractionCauseSlot();
    _interactionDepth = NextInteractionDepth(stunner->GetInteractionDepth());
}

void LevelObjectDog::ReceiveInput(uint8_t input)
{
    _inputJump = (input & BITMASK_LEVEL_JUMP) != 0;
    _inputDig = (input & BITMASK_LEVEL_DIG) != 0;
    _inputBark = (input & BITMASK_LEVEL_BARK) != 0;
    _inputTerrainUp = (input & BITMASK_LEVEL_TERRAIN_UP) != 0;
    _inputTerrainDown = (input & BITMASK_LEVEL_TERRAIN_DOWN) != 0;

    uint8_t axisX = (input & BITMASK_LEVEL_AXIS_X) >> 5;

    constexpr int kAxisXCenter = 4;
    int axisXSigned = static_cast<int>(axisX) - kAxisXCenter;
    _inputAxisX = (axisXSigned >= 0) ? axisXSigned / 3.0f : axisXSigned / 4.0f;
}

void LevelObjectDog::DropThroughSemisolid(const Rectangle& semisolidBounds)
{
	if (_waterSubmersionThisFrame > 0.0f) return;
    if (_state != DogState::Default) return;
    if (!_isGrounded) return;

    constexpr float kDropThroughMargin = 0.05f;
	_bounds.y += kDropThroughMargin;
}

void LevelObjectDog::StartSliding()
{
    if (_waterSubmersionThisFrame > 0.0f) return;
    if (_state != DogState::Default) return;
    if (!_isGrounded || (_surfaceTypeStandingOn != SurfaceType::SlopedLeftGround && _surfaceTypeStandingOn != SurfaceType::SlopedRightGround)) return;

    bool startingOnLeftSlope = _surfaceTypeStandingOn == SurfaceType::SlopedRightGround;

    _state = DogState::Sliding;
    _isJumping = false;
    if (GetVelocityX() == 0.0f) SetVelocityX(startingOnLeftSlope ? -kSlideInitialSpeed : kSlideInitialSpeed);
    if (GetVelocityY() == 0.0f) SetVelocityY(kSlideInitialSpeed);
}

bool LevelObjectDog::TryToGrabObject(LevelObject* obj)
{
    if (!obj) return false;
    if (_isGone) return false;

    if (_state == DogState::Stunned) return false;

    // Already holding something
    if (_heldGrabbableId != kNotGrabbableIndex) return false; 

    // Check if the object is grabbable
    uint8_t grabbableIndex = obj->GetGrabbableIndex();
    if (grabbableIndex == kNotGrabbableIndex) return false;

    // Make sure the object is really grabbable
    if (_level->GetGrabbableType(grabbableIndex) == GrabbableType::None) return false;

    _heldGrabbableId = grabbableIndex;

    return true;
}

void LevelObjectDog::TryToStealFromDog(LevelObjectDog* victimDog)
{
    if (!victimDog) return;
    if (_isGone) return;

    // If the stealer already holding something, it cannot steal
    if (_heldGrabbableId != kNotGrabbableIndex) return;

    // If the victim dog is not holding anything, it cannot be stolen from
    if (victimDog->_heldGrabbableId == kNotGrabbableIndex) return;

    _heldGrabbableId = victimDog->_heldGrabbableId;
    victimDog->_heldGrabbableId = kNotGrabbableIndex;
}

GrabbableType LevelObjectDog::GetHeldGrabbableType() const
{
    if (_heldGrabbableId == kNotGrabbableIndex) return GrabbableType::None;

    return _level->GetGrabbableType(_heldGrabbableId);
}

void LevelObjectDog::Render(const float deltaTime) const 
{
    const Texture2D& tex = AssetManager::instance->GetTexture(TextureId((uint8_t)TextureId::DogTest_Long + _dogType));

    const float spriteSize = 2.0f;

    Rectangle src = { 0.0f, 0.0f, _isFacingLeft ? -32.0f : 32.0f, 32.0f };
    Rectangle dst = {
        _bounds.x + _bounds.width / 2.0f - spriteSize / 2.0f + _renderOffset.x,
        _bounds.y + _bounds.height / 2.0f - spriteSize / 2.0f + _renderOffset.y,
        spriteSize,
        spriteSize
    };

    DrawTexturePro(tex, src, dst, { 0.0f, 0.0f }, 0.0f, _isGone ? Color{ 110, 110, 110, 170 } : WHITE);

    if (_heldGrabbableId != kNotGrabbableIndex)
    {
        if (_level->GetGrabbableType(_heldGrabbableId) == GrabbableType::Bone)
        {
            const Texture2D& boneTex = AssetManager::instance->GetTexture(TextureId::Bone);

            src = { 0.0f, 0.0f, 14.0f, 7.0f };    
            Rectangle dst = {
                _bounds.x + (_isFacingLeft ? -0.9f : 0.9f),
                _bounds.y - 0.15f,
                0.875f,
                0.4375f
            };

            DrawTexturePro(boneTex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
        }
    }
}

void LevelObjectDog::RenderBounds(const float deltaTime, const Color& color) const
{
    LevelObject::RenderBounds(deltaTime, color);

    DrawCircleV({ _bounds.x + kDigHorizontalOffset, _bounds.y + _bounds.height }, 0.1f, RED);
    DrawCircleV({ _bounds.x + _bounds.width - kDigHorizontalOffset, _bounds.y + _bounds.height }, 0.1f, RED);
}

bool LevelObjectDog::NetGet(NetworkLevelObjectDynEntState& s) const 
{
    s.x = _bounds.x;  s.y = _bounds.y;
    s.vx = _velocity.x; s.vy = _velocity.y;
    s.mode = static_cast<uint8_t>(_state);
    s.flags = (_isJumping ? 1 : 0) | (true ? 2 : 0) | (_isFacingLeft ? 4 : 0)
        | (_inputJumpPrev ? 8 : 0) | (true ? 16 : 0) | (_inputBarkPrev ? 32 : 0)
        | (_isGrounded ? 64 : 0) | (_canDoBarkJump ? 128 : 0);
    s.flags2 = static_cast<int>(_heldGrabbableId);
    s.aux = static_cast<uint8_t>(_surfaceTypeStandingOn);
    s.t0 = _jumpTimer; s.t1 = _coyoteTimer; s.t2 = _jumpInputBufferTimer;
    s.t3 = _inputAxisXPrev;
    s.t4 = _stunTimer;
    s.t5 = _barkCooldownTimer;
    s.t6 = _terrainDesiredMoveSpeed;
    s.t7 = _digCooldownTimer;
    s.interactionCause = _interactionCauseSlot;
	s.interactionDepth = _interactionDepth;
    s.terrainTargetTileX = _terrainTargetTileX;
    s.terrainTargetTileY = _terrainTargetTileY;
    return true;
}

void LevelObjectDog::NetSet(const NetworkLevelObjectDynEntState& s) 
{
    _bounds.x = s.x; _bounds.y = s.y;
    _velocity.x = s.vx; _velocity.y = s.vy;
    if (s.mode >= static_cast<uint8_t>(DogState::Default) && s.mode < static_cast<uint8_t>(DogState::Count)) _state = static_cast<DogState>(s.mode);
    else _state = DogState::Default;
    _isJumping = (s.flags & 1) != 0;

    _isFacingLeft = (s.flags & 4) != 0;
    _inputJumpPrev = (s.flags & 8) != 0;

    _inputBarkPrev = (s.flags & 32) != 0;
    _isGrounded = (s.flags & 64) != 0;
    _canDoBarkJump = (s.flags & 128) != 0;
    uint8_t id = s.flags2;
    _heldGrabbableId = (id < _level->GetGrabbableCount()) ? static_cast<uint8_t>(id) : kNotGrabbableIndex;
    if (s.aux >= static_cast<uint8_t>(SurfaceType::None) && s.aux < static_cast<uint8_t>(SurfaceType::Count)) _surfaceTypeStandingOn = static_cast<SurfaceType>(s.aux);
    else _surfaceTypeStandingOn = SurfaceType::None;
    _jumpTimer = s.t0; _coyoteTimer = s.t1; _jumpInputBufferTimer = s.t2;
    _inputAxisXPrev = s.t3;
    _stunTimer = std::min(s.t4, kStunMaxTime);
    _barkCooldownTimer = std::min(s.t5, kBarkCooldown);
    _digCooldownTimer = std::min(s.t7, kDigCooldownTime);
    if (s.interactionCause == kInteractionNoCause || (s.interactionCause >= 0 && s.interactionCause < kMaxSlots)) _interactionCauseSlot = s.interactionCause;
    else _interactionCauseSlot = kInteractionNoCause;
    _interactionDepth = s.interactionDepth;
    _terrainTargetTileX = std::min(s.terrainTargetTileX, static_cast<uint8_t>(kMaxLevelWidth - 1));
    _terrainTargetTileY = std::min(s.terrainTargetTileY, static_cast<uint8_t>(kMaxLevelHeight - 1));
    _terrainDesiredMoveSpeed = std::min(s.t6, kInputTerrainMoveSpeed);
}

void LevelObjectDog::CollidedWithStillObjectX(LevelObject* other, float myPrevVelocityX)
{
    if (_state == DogState::Stunned) SetVelocityX(-myPrevVelocityX * kStunnedBounciness);
}

void LevelObjectDog::CollidedWithStillObjectY(LevelObject* other, float myPrevVelocityY)
{
    if (_state == DogState::Stunned) 
    {
        // To prevent isGrounded flickering
        if (std::abs(myPrevVelocityY) < kStunnedBounceMinVelocityY) SetVelocityY(0.0f);
        else SetVelocityY(-myPrevVelocityY * kStunnedBounciness);
    }
}

void LevelObjectDog::OnDug(LevelObject* digger)
{
    if (digger == this) return;
    if (_state == DogState::InTerrain) return;

    Stun(digger, 1.5f);

    LevelObjectDog* dogDigger = dynamic_cast<LevelObjectDog*>(digger);
    if (dogDigger)
    {
        dogDigger->TryToStealFromDog(this);
    }
}

void LevelObjectDog::OnForceField(const LevelObject* field)
{
    Stun(field, 1.5f);
}

void LevelObjectDog::OnTrampoline(const LevelObject* trampoline, float prevVelocityY)
{
    if (_state == DogState::InTerrain) return;

    _canDoBarkJump = true;

	// Call the base class trampoline logic (velocity change and minimum bounce velocity)
    LevelObject::OnTrampoline(trampoline, prevVelocityY);

    if (_state == DogState::Default && (_jumpInputBufferTimer > 0.0f || _inputJump) && _waterSubmersionThisFrame >= 0.0f)
    {
        SetVelocityY(GetVelocityY() * kTrampolineJumpBoost);
        _jumpInputBufferTimer = 0.0f;
        _coyoteTimer = 0.0f;
    }
}

void LevelObjectDog::OnEnteredTerrain(uint8_t tileX, uint8_t tileY, float velX, float velY, bool enteredByDigging)
{
    if (_state != DogState::Default && _state != DogState::Stunned) return;

    _terrainTargetTileX = tileX;
    _terrainTargetTileY = tileY;
    _state = DogState::InTerrain;

    if (enteredByDigging)
    {
        SetVelocityX(0.0f);
        SetVelocityY(0.0f);
        _terrainDesiredMoveSpeed = kInputTerrainMoveSpeed;
    }
    else
    {
        SetVelocityX(velX);
        SetVelocityY(velY);
        _terrainDesiredMoveSpeed = 0.0f;
    }
}