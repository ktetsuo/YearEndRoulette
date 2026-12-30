#pragma once
#include <cmath>
#include <cstdint>
#include <limits>

static constexpr int32_t ROULETTE_ONE_REVOLUTION = 36000; // 1回転 = 36000 [0.01deg]
static constexpr int ROULETTE_NUMBER_COUNT = 10;

inline bool isValidRouletteNumber(int number)
{
    return number >= 0 && number < ROULETTE_NUMBER_COUNT;
}

/// @brief 回転位置を0.0～1.0の範囲に正規化する
inline float normalizeRev(float rev)
{
    return rev - std::floor(rev);
}

/// @brief 数字の中心に対応する角度を計算する（ゼロ点は9と0の間）
inline float numberToAngleRev(int number, float zeroPosRev)
{
    if (!isValidRouletteNumber(number)) {
        return 0.0f;
    }
    // 数字の増加方向を位置の正方向と逆にするため、ゼロ点から減算する
    const float angle = zeroPosRev - (number + 0.5f) / ROULETTE_NUMBER_COUNT;
    return normalizeRev(angle);
}

/// @brief 現在の位置から対応する数字を計算する（ゼロ点は9と0の間）
inline int posRevToNumber(float posRev, float zeroPosRev)
{
    const float normalizedPos = normalizeRev(zeroPosRev - posRev);
    // 境界値の浮動小数点誤差を吸収する（0と9の境界は0側とする）
    const float scaledPos = normalizedPos * ROULETTE_NUMBER_COUNT;
    const int number = static_cast<int>(scaledPos + std::numeric_limits<float>::epsilon() * ROULETTE_NUMBER_COUNT);
    // 浮動小数点の丸めで正規化後の値が1.0になる場合も、最後の数字に収める
    return number < ROULETTE_NUMBER_COUNT ? number : ROULETTE_NUMBER_COUNT - 1;
}

/// @brief 初速v0から一定加速度でt秒後にtheta進むときの終速を返す
/// @param initialSpeedRpm 初速 [rpm]
/// @param travelAngle 移動角度 [0.01deg]
/// @param travelTimeSec 経過時間 [s]
/// @param oneRevolution 1回転あたりの単位数 (デフォルト: 36000)
/// @return 終速 [rpm]
inline float calcFinalSpeedRpm(float initialSpeedRpm, float travelAngle, float travelTimeSec,
                               float oneRevolution = (float)ROULETTE_ONE_REVOLUTION)
{
    if ((travelTimeSec <= 0.0f) || (oneRevolution <= 0.0f)) {
        return initialSpeedRpm;
    }

    const float travelRevolutions = travelAngle / oneRevolution;
    const float requiredAverageSpeedRpm = travelRevolutions * 60.0f / travelTimeSec;
    return (2.0f * requiredAverageSpeedRpm) - initialSpeedRpm;
}

/// @brief 現在位置から指定方向に最も近い (targetAngle + n×oneRevolution) の絶対位置を返す
/// @param currentPos    現在位置 [0.01deg]
/// @param forward       true = +方向, false = -方向
/// @param targetAngle   1回転内の目標絶対角度 [0.01deg]  (0~oneRevolution-1, 例: 9000 = 90度)
/// @param oneRevolution 1回転あたりの単位数 (デフォルト: 36000)
/// @return 目標位置 [0.01deg]
inline int32_t nextRevolutionPos(int32_t currentPos, bool forward, int32_t targetAngle = 0,
                                  int32_t oneRevolution = ROULETTE_ONE_REVOLUTION)
{
    const float shifted = (float)(currentPos - targetAngle) / (float)oneRevolution;
    const float n = forward ? std::ceil(shifted) : std::floor(shifted);
    return (int32_t)(n * (float)oneRevolution) + targetAngle;
}
