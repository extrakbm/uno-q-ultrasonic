# 통합 main.py의 Controller 클래스에서 발췌했습니다.
# 기존 Bridge 설정과 Controller 인스턴스에서 호출됩니다.

class Controller:
    def send(self, command):
        try:
            self.client.sendall(command + b"\n")
            return True
        except OSError as exc:
            self.drop_client("명령 전송 실패: %s" % exc)
            return False

    def wake(self, now):
        print("입구 접근 확인: WAKE")
        self.reset_evidence()
        self.await_awake = True
        self.sleep_deadline = None
        if self.send(b"WAKE"):
            self.wake_deadline = now + COMMAND_TIMEOUT

    def sensor_tick(self, now):
        if now < self.next_sensor:
            return False
        self.next_sensor = now + SENSOR_POLL
        try:
            reading = Bridge.call("get_proximity", timeout=BRIDGE_TIMEOUT)
            if type(reading) is not int or not 0 <= reading <= 0x7ffffffe or (reading & 3) == 3:
                raise ValueError("초음파 Bridge 응답 형식 오류")
        except Exception as exc:
            self.proximity = 0
            print("초음파 Bridge 호출 실패:", exc)
            return False
        self.proximity = reading & 3
        events = reading >> 2
        approach = self.approach_events is not None and events > self.approach_events
        self.approach_events = events
        return approach or self.proximity == 2


    def distance_log_tick(self, now):
        if DISTANCE_LOG_INTERVAL <= 0 or now < self.next_distance_log:
            return
        self.next_distance_log = now + DISTANCE_LOG_INTERVAL
        try:
            reading = Bridge.call("get_distance_sample", timeout=BRIDGE_TIMEOUT)
            if type(reading) is not int or not 0 <= reading <= 0x7fffffff:
                raise ValueError("거리 진단 Bridge 응답 형식 오류")
        except Exception as exc:
            print("거리 진단 Bridge 호출 실패:", exc)
            return
        sample, code = reading >> 12, reading & 0xfff
        if sample == self.last_distance_sample:
            print("초음파 새 측정 없음:", sample)
            return
        self.last_distance_sample = sample
        if code == 0:
            print("NO ECHO (out of range)")
        elif code == 1:
            print("ECHO STUCK HIGH")
        else:
            print("Distance: %d cm" % (code - 2))
