local ModelTestFlyCamera = dodoe.ScriptBehaviour:extend()

local INPUT_MAP = "ModelTestFlyCamera"
local MIN_DISTANCE = 0.5
local MIN_SPEED = 1.0
local MAX_SPEED = 2000.0
local PITCH_LIMIT = 89.0
local LOOK_SPEED = 0.15
local ORBIT_SPEED = 0.15
local PAN_SCALE = 0.0015
local ZOOM_SCALE = 0.1

local atan2 = function(y, x)
    return math.atan(y, x)
end

local function clamp(value, minimum, maximum)
    if value < minimum then return minimum end
    if value > maximum then return maximum end
    return value
end

local function getForward(self)
    local pitch = math.rad(self.pitch)
    local yaw = math.rad(self.yaw)
    local cosPitch = math.cos(pitch)
    return Vector3.new(
        math.cos(pitch) * math.cos(yaw),
        math.sin(pitch),
        math.cos(pitch) * math.sin(yaw))
end

local function getRight(self)
    local yaw = math.rad(self.yaw)
    return Vector3.new(-math.sin(yaw), 0.0, math.cos(yaw))
end

local function getUp(self)
    local pitch = math.rad(self.pitch)
    local yaw = math.rad(self.yaw)
    return Vector3.new(
        -math.cos(yaw) * math.sin(pitch),
        math.cos(pitch),
        -math.sin(yaw) * math.sin(pitch))
end

local function registerInput(input)
    input:unregisterActionMap(INPUT_MAP)
    if not input:registerActionMap(INPUT_MAP, 100) then
        return false
    end

    input:registerAction(INPUT_MAP, "Move", dodoe.InputActionValueType.Axis2D)
    input:bindKey2D(INPUT_MAP, "Move", dodoe.KeyCode.W, Vector2.new(0.0, 1.0))
    input:bindKey2D(INPUT_MAP, "Move", dodoe.KeyCode.S, Vector2.new(0.0, -1.0))
    input:bindKey2D(INPUT_MAP, "Move", dodoe.KeyCode.A, Vector2.new(-1.0, 0.0))
    input:bindKey2D(INPUT_MAP, "Move", dodoe.KeyCode.D, Vector2.new(1.0, 0.0))

    input:registerAction(INPUT_MAP, "Look", dodoe.InputActionValueType.Button)
    input:bindMouseButton(INPUT_MAP, "Look", dodoe.MouseCode.ButtonRight)

    input:registerAction(INPUT_MAP, "Orbit", dodoe.InputActionValueType.Button)
    input:bindMouseButton(INPUT_MAP, "Orbit", dodoe.MouseCode.ButtonLeft)

    input:registerAction(INPUT_MAP, "Pan", dodoe.InputActionValueType.Button)
    input:bindMouseButton(INPUT_MAP, "Pan", dodoe.MouseCode.ButtonMiddle)

    input:registerAction(INPUT_MAP, "Alt", dodoe.InputActionValueType.Button)
    input:bindKey(INPUT_MAP, "Alt", dodoe.KeyCode.LeftAlt)

    input:registerAction(INPUT_MAP, "Up", dodoe.InputActionValueType.Button)
    input:bindKey(INPUT_MAP, "Up", dodoe.KeyCode.E)

    input:registerAction(INPUT_MAP, "Down", dodoe.InputActionValueType.Button)
    input:bindKey(INPUT_MAP, "Down", dodoe.KeyCode.Q)

    return input:pushInputContext(INPUT_MAP)
end

local function initializeCamera(self)
    local camera = self.gameObject
    if not camera or not camera:isValid() then
        return false, "camera GameObject is unavailable or invalid"
    end

    local transformType = dodoe.components and dodoe.components.TransformComponent
    if not transformType then
        return false, "dodoe.components.TransformComponent is not registered"
    end
    self.transform = camera:getComponent(transformType)
    if not self.transform then
        return false, "Transform lookup returned nil for camera '" .. camera:getName() .. "'"
    end

    self.input = dodoe.getInputManager()
    if not self.input or not self.input:isValid() then
        return false, "InputManager is unavailable (check whether this runtime is windowless)"
    end

    self.inputMapRegistered = registerInput(self.input)
    if not self.inputMapRegistered then
        return false, "failed to register camera input map"
    end

    local cameraPosition = self.transform.position
    self.pivot = Vector3.new(0.0, 12.0, 0.0)
    local offsetX = cameraPosition.x - self.pivot.x
    local offsetY = cameraPosition.y - self.pivot.y
    local offsetZ = cameraPosition.z - self.pivot.z
    self.distance = math.sqrt(offsetX * offsetX + offsetY * offsetY + offsetZ * offsetZ)
    self.distance = math.max(self.distance, MIN_DISTANCE)

    local forwardX = -offsetX / self.distance
    local forwardY = -offsetY / self.distance
    local forwardZ = -offsetZ / self.distance
    self.pitch = math.deg(math.asin(clamp(forwardY, -1.0, 1.0)))
    self.yaw = math.deg(atan2(forwardZ, forwardX))
    self.speed = 10.0
    return true
end

function ModelTestFlyCamera:onStart()
    self.ready, self.initError = initializeCamera(self)
    if not self.ready then
        dodoe.logWarn("[ModelTestFlyCamera] " .. self.initError)
    end
end

function ModelTestFlyCamera:onUpdate(dt)
    if not self.ready then
        self.ready, self.initError = initializeCamera(self)
        if self.ready then
            dodoe.logInfo("[ModelTestFlyCamera] camera controls initialized")
        end
        return
    end
    if dt <= 0.0 then return end

    local position = self.transform.position
    local x, y, z = position.x, position.y, position.z
    local mouseDelta = self.input:getMouseDelta()
    local looking = self.input:isActionDown(INPUT_MAP .. "/Look")
    local orbiting = self.input:isActionDown(INPUT_MAP .. "/Orbit")
        and self.input:isActionDown(INPUT_MAP .. "/Alt")
    local panning = self.input:isActionDown(INPUT_MAP .. "/Pan")

    if orbiting then
        self.yaw = self.yaw + mouseDelta.x * ORBIT_SPEED
        self.pitch = clamp(self.pitch - mouseDelta.y * ORBIT_SPEED, -PITCH_LIMIT, PITCH_LIMIT)
        local forward = getForward(self)
        x = self.pivot.x - forward.x * self.distance
        y = self.pivot.y - forward.y * self.distance
        z = self.pivot.z - forward.z * self.distance
    elseif looking then
        self.yaw = self.yaw + mouseDelta.x * LOOK_SPEED
        self.pitch = clamp(self.pitch - mouseDelta.y * LOOK_SPEED, -PITCH_LIMIT, PITCH_LIMIT)
    elseif panning then
        local right = getRight(self)
        local up = getUp(self)
        local scale = self.distance * PAN_SCALE
        local offsetX = (-right.x * mouseDelta.x + up.x * mouseDelta.y) * scale
        local offsetY = (-right.y * mouseDelta.x + up.y * mouseDelta.y) * scale
        local offsetZ = (-right.z * mouseDelta.x + up.z * mouseDelta.y) * scale
        x = x + offsetX
        y = y + offsetY
        z = z + offsetZ
        self.pivot = Vector3.new(
            self.pivot.x + offsetX,
            self.pivot.y + offsetY,
            self.pivot.z + offsetZ)
    end

    if looking then
        local move = self.input:getActionVector2(INPUT_MAP .. "/Move")
        local forward = getForward(self)
        local right = getRight(self)
        x = x + (forward.x * move.y + right.x * move.x) * self.speed * dt
        y = y + (forward.y * move.y + right.y * move.x) * self.speed * dt
        z = z + (forward.z * move.y + right.z * move.x) * self.speed * dt

        if self.input:isActionDown(INPUT_MAP .. "/Up") then
            y = y + self.speed * dt
        end
        if self.input:isActionDown(INPUT_MAP .. "/Down") then
            y = y - self.speed * dt
        end

        self.pivot = Vector3.new(
            x + forward.x * self.distance,
            y + forward.y * self.distance,
            z + forward.z * self.distance)
    end

    local wheel = self.input:getMouseWheel()
    if wheel.y ~= 0.0 then
        if looking then
            self.speed = clamp(self.speed + wheel.y * 8.0, MIN_SPEED, MAX_SPEED)
        else
            local forward = getForward(self)
            local amount = wheel.y * self.distance * ZOOM_SCALE
            x = x + forward.x * amount
            y = y + forward.y * amount
            z = z + forward.z * amount
            self.distance = math.max(self.distance - amount, MIN_DISTANCE)
            self.pivot = Vector3.new(
                x + forward.x * self.distance,
                y + forward.y * self.distance,
                z + forward.z * self.distance)
        end
    end

    self.transform.position = Vector3.new(x, y, z)
    self.transform.rotation = Vector3.new(self.pitch, self.yaw + 90.0, 0.0)
end

function ModelTestFlyCamera:onFinalize()
    if self.input and self.input:isValid() and self.inputMapRegistered then
        self.input:unregisterActionMap(INPUT_MAP)
    end
end

return ModelTestFlyCamera
