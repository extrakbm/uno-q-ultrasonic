// 통합 sketch.ino에서 발췌한 근거 자료입니다. 단독 빌드용 파일이 아닙니다.

constexpr int TRIG_PIN = 2;
constexpr int ECHO_PIN = 3;
// 현장 조정값: 거리(cm), 연속 감지 횟수, 측정 및 표시 시간
constexpr float NEAR_DISTANCE_CM = 150.0f;         // 이 거리 미만이면 접근 후보
constexpr float CLEAR_DISTANCE_CM = 170.0f;        // 이 거리 이상이면 통로 해제 후보
constexpr uint8_t NEAR_CONFIRM_SAMPLES = 2;
constexpr uint8_t CLEAR_CONFIRM_SAMPLES = 3;
constexpr unsigned long SAMPLE_INTERVAL_MS = 200;
constexpr unsigned long ECHO_TIMEOUT_US = 30000;   // ECHO 각 단계의 대기 한도
constexpr unsigned long STUCK_ECHO = ~0UL;

unsigned int approachEvents = 0;
unsigned int distanceSample = 0;
unsigned int distanceCode = 0;  // 0: no echo, 1: stuck high, 2+: cm + 2
int proximity = 0;  // 0: unknown, 1: clear, 2: near
bool nearLatched = false;
uint8_t nearSamples = 0;
uint8_t clearSamples = 0;

unsigned long readEcho() {

    if (digitalRead(ECHO_PIN) == HIGH) {
        return STUCK_ECHO;
    }

    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(5);

    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    unsigned long start = micros();

    while (digitalRead(ECHO_PIN) == LOW) {
        if (micros() - start >= ECHO_TIMEOUT_US) {
            return 0;
        }
    }

    unsigned long pulseStart = micros();

    while (digitalRead(ECHO_PIN) == HIGH) {
        if (micros() - pulseStart >= ECHO_TIMEOUT_US) {
            return STUCK_ECHO;
        }
    }

    return micros() - pulseStart;
}

void sampleProximity() {
    const unsigned long duration = readEcho();
    distanceSample = (distanceSample + 1) & 0x7ffffU;
    if (duration == STUCK_ECHO) {
        distanceCode = 1;
        nearSamples = clearSamples = 0;
        proximity = 0;
        return;
    }

    const float distance = duration * 0.0343f / 2.0f;
    const unsigned int cm = static_cast<unsigned int>(distance + 0.5f);
    distanceCode = duration == 0 ? 0 : 2 + (cm > 4093 ? 4093 : cm);

    if (duration != 0 && distance < NEAR_DISTANCE_CM) {
        clearSamples = 0;
        if (nearSamples < NEAR_CONFIRM_SAMPLES) {
            ++nearSamples;
        }
        if (nearSamples == NEAR_CONFIRM_SAMPLES && !nearLatched) {
            nearLatched = true;
            approachEvents = (approachEvents + 1) & 0x1fffffffU;
        }
        proximity = nearSamples == NEAR_CONFIRM_SAMPLES ? 2 : 0;
    } else if (duration == 0 || distance >= CLEAR_DISTANCE_CM) {
        nearSamples = 0;
        if (clearSamples < CLEAR_CONFIRM_SAMPLES) {
            ++clearSamples;
        }
        if (clearSamples == CLEAR_CONFIRM_SAMPLES) {
            nearLatched = false;
            proximity = 1;
        } else {
            proximity = 0;
        }
    } else {
        nearSamples = clearSamples = 0;
        proximity = 0;
    }
}

int getProximity() {
    return static_cast<int>((approachEvents << 2) | proximity);
}

int getDistanceSample() {
    return static_cast<int>((distanceSample << 12) | distanceCode);
}

// setup()에 등록한 읽기 전용 Bridge 메서드
void registerUltrasonicBridgeMethods() {
    Bridge.provide_safe("get_proximity", getProximity);
    Bridge.provide_safe("get_distance_sample", getDistanceSample);
}
