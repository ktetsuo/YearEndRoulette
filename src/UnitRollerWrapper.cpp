#include "UnitRollerWrapper.h"
#include <Arduino.h>
#include <cmath>

namespace
{
  static constexpr float SPEED_PID_P_SCALE = 100000.0f;
  static constexpr float SPEED_PID_I_SCALE = 10000000.0f;
  static constexpr float SPEED_PID_D_SCALE = 100000.0f;
  static constexpr float POSITION_PID_P_SCALE = 100000.0f;
  static constexpr float POSITION_PID_I_SCALE = 10000000.0f;
  static constexpr float POSITION_PID_D_SCALE = 100000.0f;
}

bool UnitRollerWrapper::begin(TwoWire *wire, uint8_t addr, uint8_t sda, uint8_t scl, uint32_t speed)
{
  if (_initialized || _simulating)
    {
    return _initialized;
    }
    _initialized = _roller.begin(wire, addr, sda, scl, speed);
  _simulating = !_initialized;
  _lastSimulationUpdateUs = micros();
    return _initialized;
}

void UnitRollerWrapper::setMode(roller_mode_t mode)
{
  updateSimulation();
  _mode = mode;
    if (!_initialized)
    {
        return;
    }
    _roller.setMode(mode);
}

void UnitRollerWrapper::setOutput(uint8_t en)
{
  updateSimulation();
  _outputEnabled = en != 0;
    if (!_initialized)
    {
        return;
    }
    _roller.setOutput(en);
}

///////////////////////////////////////////////////////////////////////////////
// 読み取り値の取得
///////////////////////////////////////////////////////////////////////////////
float UnitRollerWrapper::getVinV()
{
  updateSimulation();
    if (!_initialized)
    {
    return _simulatedVinV;
    }
    const int32_t vinReadback = _roller.getVin(); // 電源電圧フィードバック値[10mV]
    return (float)vinReadback / 100.0f;
}

float UnitRollerWrapper::getCurrentA()
{
  updateSimulation();
    if (!_initialized)
    {
    return _simulatedCurrentA;
    }
    const int32_t currentReadback = _roller.getCurrentReadback(); // 電流フィードバック値[0.00001A]
    return (float)currentReadback / 100000.0f;
}

float UnitRollerWrapper::getSpeedRpm()
{
  updateSimulation();
    if (!_initialized)
    {
    return _simulatedSpeedRpm;
    }
    const int32_t speedReadback = _roller.getSpeedReadback(); // 速度フィードバック値[0.01rpm]
    return (float)speedReadback / 100.0f;
}

float UnitRollerWrapper::getPosRev()
{
  updateSimulation();
    if (!_initialized)
    {
    return _simulatedPosRev;
    }
    const int32_t pos = _roller.getPosReadback(); // 位置フィードバック値[0.01deg]
    return (float)pos / 36000.0f;
}

///////////////////////////////////////////////////////////////////////////////
// 電流制御モード
///////////////////////////////////////////////////////////////////////////////
void UnitRollerWrapper::setTargetCurrentA(float currentA)
{
  updateSimulation();
  _targetCurrentA = currentA;
    if (!_initialized)
    {
        return;
    }
    const int32_t current = static_cast<int32_t>(currentA * 100000.0f); // 電流指示値[0.00001A]
    _roller.setCurrent(current);
}

float UnitRollerWrapper::getTargetCurrentA()
{
  updateSimulation();
    if (!_initialized)
    {
    return _targetCurrentA;
    }
    const int32_t targetCurrent = _roller.getCurrent(); // 電流指示値[0.00001A]
    return (float)targetCurrent / 100000.0f;
}

///////////////////////////////////////////////////////////////////////////////
// 速度制御モード
///////////////////////////////////////////////////////////////////////////////
void UnitRollerWrapper::setTargetSpeedRpm(float speedRpm)
{
  updateSimulation();
  _targetSpeedRpm = speedRpm;
    if (!_initialized)
    {
        return;
    }
    const int32_t speed = static_cast<int32_t>(speedRpm * 100.0f);  // 速度指示値[0.01rpm]
    _roller.setSpeed(speed);
}

float UnitRollerWrapper::getTargetSpeedRpm()
{
  updateSimulation();
    if (!_initialized)
    {
    return _targetSpeedRpm;
    }
    const int32_t targetSpeed = _roller.getSpeed(); // 速度指示値[0.01rpm]
    return (float)targetSpeed / 100.0f;
}
void UnitRollerWrapper::setSpeedPID(float kp, float ki, float kd)
{
  if(!_initialized)
  {
    return;
  }
  const float kpNonNegative = kp < 0.0f ? 0.0f : kp;
  const float kiNonNegative = ki < 0.0f ? 0.0f : ki;
  const float kdNonNegative = kd < 0.0f ? 0.0f : kd;
  const uint32_t kpScaled = static_cast<uint32_t>(std::roundf(kpNonNegative * SPEED_PID_P_SCALE));
  const uint32_t kiScaled = static_cast<uint32_t>(std::roundf(kiNonNegative * SPEED_PID_I_SCALE));
  const uint32_t kdScaled = static_cast<uint32_t>(std::roundf(kdNonNegative * SPEED_PID_D_SCALE));
  _roller.setSpeedPID(kpScaled, kiScaled, kdScaled);
}

void UnitRollerWrapper::getSpeedPID(float &kp, float &ki, float &kd)
{
  if(!_initialized)
  {
    return;
  }
  uint32_t kpScaled, kiScaled, kdScaled;
  _roller.getSpeedPID(&kpScaled, &kiScaled, &kdScaled);
  kp = static_cast<float>(kpScaled) / SPEED_PID_P_SCALE;
  ki = static_cast<float>(kiScaled) / SPEED_PID_I_SCALE;
  kd = static_cast<float>(kdScaled) / SPEED_PID_D_SCALE;
}

float UnitRollerWrapper::getSpeedMaxCurrentA()
{
  if(!_initialized)
  {
    return 0.0f;
  }
  const int32_t speedMaxCurrent = _roller.getSpeedMaxCurrent(); // 速度制御モードの最大電流指示値[0.00001A]
  return (float)speedMaxCurrent / 100000.0f;
}

void UnitRollerWrapper::setSpeedMaxCurrentA(float speedMaxCurrentA)
{
  if(!_initialized)
  {
    return;
  }
  const int32_t speedMaxCurrent = static_cast<int32_t>(speedMaxCurrentA * 100000.0f); // 速度制御モードの最大電流指示値[0.00001A]
  _roller.setSpeedMaxCurrent(speedMaxCurrent);
}

///////////////////////////////////////////////////////////////////////////////
// 位置制御モード
///////////////////////////////////////////////////////////////////////////////
void UnitRollerWrapper::setTargetPosRev(float posRev)
{
  updateSimulation();
  _targetPosRev = posRev;
    if (!_initialized)
    {
        return;
    }
    const int32_t pos = static_cast<int32_t>(posRev * 36000.0f); // 位置指示値[0.01deg]
    _roller.setPos(pos);
}

float UnitRollerWrapper::getTargetPosRev()
{
  updateSimulation();
    if (!_initialized)
    {
    return _targetPosRev;
    }
    const int32_t pos = _roller.getPos(); // 位置指示値[0.01deg]
    return (float)pos / 36000.0f;
}

void UnitRollerWrapper::setPosPID(float kp, float ki, float kd)
{
  if(!_initialized)
  {
    return;
  }
  const uint32_t kpScaled = static_cast<uint32_t>(std::roundf(kp * POSITION_PID_P_SCALE));
  const uint32_t kiScaled = static_cast<uint32_t>(std::roundf(ki * POSITION_PID_I_SCALE));
  const uint32_t kdScaled = static_cast<uint32_t>(std::roundf(kd * POSITION_PID_D_SCALE));
  _roller.setPosPID(kpScaled, kiScaled, kdScaled);
}

void UnitRollerWrapper::getPosPID(float &kp, float &ki, float &kd)
{
  if(!_initialized)
  {
    return;
  }
  uint32_t kpScaled, kiScaled, kdScaled;
  _roller.getPosPID(&kpScaled, &kiScaled, &kdScaled);
  kp = static_cast<float>(kpScaled) / POSITION_PID_P_SCALE;
  ki = static_cast<float>(kiScaled) / POSITION_PID_I_SCALE;
  kd = static_cast<float>(kdScaled) / POSITION_PID_D_SCALE;
}

float UnitRollerWrapper::getPosMaxCurrentA()
{
  if(!_initialized)
  {
    return 0.0f;
  }
  const int32_t posMaxCurrent = _roller.getPosMaxCurrent(); // 位置制御モードの最大電流指示値[0.00001A]
  return (float)posMaxCurrent / 100000.0f;
}

void UnitRollerWrapper::setPosMaxCurrentA(float posMaxCurrentA)
{
  if(!_initialized)
  {
    return;
  }
  const int32_t posMaxCurrent = static_cast<int32_t>(posMaxCurrentA * 100000.0f); // 位置制御モードの最大電流指示値[0.00001A]
  _roller.setPosMaxCurrent(posMaxCurrent);
}

void UnitRollerWrapper::updateSimulation()
{
  if (!_simulating)
  {
    return;
  }

  const unsigned long nowUs = micros();
  float elapsedSec = static_cast<float>(nowUs - _lastSimulationUpdateUs) / 1000000.0f;
  _lastSimulationUpdateUs = nowUs;
  elapsedSec = std::min(elapsedSec, 0.1f);

  float desiredSpeedRpm = 0.0f;
  if (_outputEnabled)
  {
    switch (_mode)
    {
    case ROLLER_MODE_CURRENT:
      _simulatedCurrentA = _targetCurrentA;
      desiredSpeedRpm = _simulatedSpeedRpm + _targetCurrentA * 120.0f * elapsedSec;
      break;
    case ROLLER_MODE_SPEED:
      desiredSpeedRpm = _targetSpeedRpm;
      _simulatedCurrentA = (desiredSpeedRpm - _simulatedSpeedRpm) * 0.005f;
      break;
    case ROLLER_MODE_POSITION:
      desiredSpeedRpm = std::max(-180.0f, std::min(180.0f, (_targetPosRev - _simulatedPosRev) * 600.0f));
      _simulatedCurrentA = (desiredSpeedRpm - _simulatedSpeedRpm) * 0.005f;
      break;
    default:
      break;
    }
  }
  else
  {
    _simulatedCurrentA = 0.0f;
  }

  const float maxSpeedChangeRpm = 360.0f * elapsedSec;
  const float speedDiffRpm = desiredSpeedRpm - _simulatedSpeedRpm;
  _simulatedSpeedRpm += std::max(-maxSpeedChangeRpm, std::min(maxSpeedChangeRpm, speedDiffRpm));
  _simulatedPosRev += _simulatedSpeedRpm * elapsedSec / 60.0f;
}
