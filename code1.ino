/*
 * AccelStepper 라이브러리를 사용한 21단계 순차 제어 (1회 실행 후 정지)
 * (완전 정지 후 다음 동작)
 *
 * [모터 맵핑]
 * stepper1 (PUL/DIR)   = 모터1 (상하강)
 * stepper2 (PUL1/DIR1) = 모터2 (회전)
 * stepper3 (PUL2/DIR2) = 모터3 (전후진)
 */

// 1. 라이브러리 포함
#include <AccelStepper.h>
#include "Motor_pin.h" // 핀 정의 헤더 파일

// "아주 큰 숫자" 정의
const long GO_FORWARD_FOREVER = 2000000000;
const long GO_BACKWARD_FOREVER = -2000000000;

// --- 속도 및 가속도 정의 ---
#define M1_SPEED 10000      // 모터1 (상하강) 속도
#define M2_SPEED 200        // 모터2 (회전) 속도
#define M3_SPEED 500        // 모터3 (전후진) 속도
#define ACCELERATION 1000   // 공통 가속도

// --- ⭐️ 21단계 시간 정의 (밀리초) ---
const unsigned long D_01_M1_FWD = 12000;  // 1. M1 정 (12.2초) o o
const unsigned long D_02_M2_BWD = 2400;   // 2. M2 역 (2.4초) o 
const unsigned long D_03_M3_FWD = 8500;   // 3. M3 정 (8.56초) o
const unsigned long D_04_M1_FWD = 8100;  // 4. M1 정 (21.17초) o
const unsigned long D_05_M3_BWD = 6700;   // 5. M3 역 (8.81초)o
const unsigned long D_06_M2_FWD = 4300;   // 6. M2 정 (4초)
const unsigned long D_07_M1_BWD = 12600;  // 7. M1 역 (22.6초)
const unsigned long D_08_M3_FWD = 7110;   // 8. M3 정 (8.41초)
const unsigned long D_09_M1_BWD = 5810;   // 9. M1 역 (6.71초)
const unsigned long D_10_M3_BWD = 8000;  // 10. M3 역 (10.3초)
const unsigned long D_11_M2_BWD = 4300;   // 11. M2 역 (3.9초)
const unsigned long D_12_M3_FWD = 7500;   // 12. M3 정 (5.8초)
const unsigned long D_13_M1_FWD = 8000;  // 13. M1 정 (15초)
const unsigned long D_14_M3_BWD = 8200;   // 14. M3 역 (7초)
const unsigned long D_15_M2_FWD = 4300;   // 15. M2 정 (4.6초)
const unsigned long D_16_M1_FWD = 6100;   // 16. M1 정 (8초)
const unsigned long D_17_M3_FWD = 8400;  // 17. M3 정 (16.46초)
const unsigned long D_18_M1_BWD = 6000;   // 18. M1 역 (6초)
const unsigned long D_19_M3_BWD = 6600;   // 19. M3 역 (5.5초)
const unsigned long D_20_M2_BWD = 2000;   // 20. M2 역 (1.58초)
const unsigned long D_21_M1_BWD = 7800;  // 21. M1 역 (17초)


// AccelStepper 객체 생성 (Motor_pin.h의 순서와 동일)
AccelStepper stepper1(AccelStepper::DRIVER, PUL_PIN, DIR_PIN);   // 모터1 (상하강)
AccelStepper stepper2(AccelStepper::DRIVER, PUL1_PIN, DIR1_PIN); // 모터2 (회전)
AccelStepper stepper3(AccelStepper::DRIVER, PUL2_PIN, DIR2_PIN); // 모터3 (전후진)

// --- 상태 관리 변수 ---
int sequenceState = 0;    // 0 ~ 41: 동작 / 42: 종료
unsigned long stateTimer; // 시간 측정용 타이머

void setup() {
  Serial.begin(9600);
  Serial.println("21단계 순차 구동 테스트 시작...");

  // --- 모터 1 설정 (상하강) ---
  stepper1.setMaxSpeed(M1_SPEED);
  stepper1.setAcceleration(ACCELERATION);
  stepper1.setEnablePin(ENA_PIN);
  stepper1.setPinsInverted(false, false, true); 
  stepper1.disableOutputs();

  // --- 모터 2 설정 (회전) ---
  stepper2.setMaxSpeed(M2_SPEED);
  stepper2.setAcceleration(ACCELERATION);
  stepper2.setEnablePin(ENA1_PIN);
  stepper2.setPinsInverted(false, false, true);
  stepper2.disableOutputs();

  // --- 모터 3 설정 (전후진) ---
  stepper3.setMaxSpeed(M3_SPEED);
  stepper3.setAcceleration(ACCELERATION);
  stepper3.setEnablePin(ENA2_PIN);
  stepper3.setPinsInverted(false, false, true);
  stepper3.disableOutputs();
  
  // --- ⭐️ 시퀀스 시작 (1번 동작) ---
  Serial.println("1. 모터1 정방향 (11.2초) 시작...");
  stepper1.enableOutputs();
  stepper1.moveTo(GO_FORWARD_FOREVER); // 정방향 (FWD)
  
  stateTimer = millis();
  sequenceState = 0; // 첫 번째 상태
}

void loop() {
  // ⭐️ 3개 모터의 run() 함수는 항상 호출
  stepper1.run();
  stepper2.run();
  stepper3.run();

  // ⭐️ 상태가 42(종료)이면 더 이상 아무것도 확인하지 않음
  if (sequenceState == 42) {
    return;
  }

  unsigned long currentTime = millis();

  // ⭐️ (핵심) 21단계 상태 머신 (총 42개 상태)
  switch (sequenceState) {
    
    // --- 1. M1 정 (11.2초) ---
    case 0: 
      if (currentTime - stateTimer >= D_01_M1_FWD) {
        stepper1.stop(); 
        sequenceState = 1;
      }
      break;
    case 1: // M1 정지 대기
      if (stepper1.distanceToGo() == 0) {
        Serial.println("2. 모터2 역방향 (2초) 시작...");
        stepper2.enableOutputs();
        stepper2.moveTo(GO_BACKWARD_FOREVER); // 역방향 (BWD)
        stateTimer = millis(); // ⭐️ 타이머 리셋
        sequenceState = 2;
      }
      break;

    // --- 2. M2 역 (2초) ---
    case 2:
      if (currentTime - stateTimer >= D_02_M2_BWD) {
        stepper2.stop();
        sequenceState = 3;
      }
      break;
    case 3: // M2 정지 대기
      if (stepper2.distanceToGo() == 0) {
        Serial.println("3. 모터3 정방향 (8.56초) 시작...");
        stepper3.enableOutputs();
        stepper3.moveTo(GO_FORWARD_FOREVER); // 정방향 (FWD)
        stateTimer = millis();
        sequenceState = 4;
      }
      break;

    // --- 3. M3 정 (8.56초) ---
    case 4:
      if (currentTime - stateTimer >= D_03_M3_FWD) {
        stepper3.stop();
        sequenceState = 5;
      }
      break;
    case 5: // M3 정지 대기
      if (stepper3.distanceToGo() == 0) {
        Serial.println("4. 모터1 정방향 (21.17초) 시작...");
        stepper1.enableOutputs();
        stepper1.moveTo(GO_FORWARD_FOREVER); // 정방향 (FWD)
        stateTimer = millis();
        sequenceState = 6;
      }
      break;

    // --- 4. M1 정 (21.17초) ---
    case 6:
      if (currentTime - stateTimer >= D_04_M1_FWD) {
        stepper1.stop();
        sequenceState = 7;
      }
      break;
    case 7: // M1 정지 대기
      if (stepper1.distanceToGo() == 0) {
        Serial.println("5. 모터3 역방향 (8.81초) 시작...");
        stepper3.enableOutputs();
        stepper3.moveTo(GO_BACKWARD_FOREVER); // 역방향 (BWD)
        stateTimer = millis();
        sequenceState = 8;
      }
      break;

    // --- 5. M3 역 (8.81초) ---
    case 8:
      if (currentTime - stateTimer >= D_05_M3_BWD) {
        stepper3.stop();
        sequenceState = 9;
      }
      break;
    case 9: // M3 정지 대기
      if (stepper3.distanceToGo() == 0) {
        Serial.println("6. 모터2 정방향 (4초) 시작...");
        stepper2.enableOutputs();
        stepper2.moveTo(GO_FORWARD_FOREVER); // 정방향 (FWD)
        stateTimer = millis();
        sequenceState = 10;
      }
      break;

    // --- 6. M2 정 (4초) ---
    case 10:
      if (currentTime - stateTimer >= D_06_M2_FWD) {
        stepper2.stop();
        sequenceState = 11;
      }
      break;
  case 11: // M2 정지 대기
      if (stepper2.distanceToGo() == 0) {
        Serial.println("7. 모터1 *역방향* (22.6초) 시작..."); // ⭐️ '정방향' -> '역방향' 수정
        stepper1.enableOutputs();
        stepper1.moveTo(GO_BACKWARD_FOREVER); // (이 부분은 이미 '역방향'이었습니다)
        stateTimer = millis();
        sequenceState = 12;
      }
      break;

    // --- 7. M1 역 (22.6초) ---
    case 12:
      if (currentTime - stateTimer >= D_07_M1_BWD) {
        stepper1.stop();
        sequenceState = 13;
      }
      break;
    case 13: // M1 정지 대기
      if (stepper1.distanceToGo() == 0) {
        Serial.println("8. 모터3 정방향 (8.41초) 시작...");
        stepper3.enableOutputs();
        stepper3.moveTo(GO_FORWARD_FOREVER); // 정방향 (FWD)
        stateTimer = millis();
        sequenceState = 14;
      }
      break;

    // --- 8. M3 정 (8.41초) ---
    case 14:
      if (currentTime - stateTimer >= D_08_M3_FWD) {
        stepper3.stop();
        sequenceState = 15;
      }
      break;
    case 15: // M3 정지 대기
      if (stepper3.distanceToGo() == 0) {
        Serial.println("9. 모터1 역방향 (6.71초) 시작...");
        stepper1.enableOutputs();
        stepper1.moveTo(GO_BACKWARD_FOREVER); // 역방향 (BWD)
        stateTimer = millis();
        sequenceState = 16;
      }
      break;

    // --- 9. M1 역 (6.71초) ---
    case 16:
      if (currentTime - stateTimer >= D_09_M1_BWD) {
        stepper1.stop();
        sequenceState = 17;
      }
      break;
    case 17: // M1 정지 대기
      if (stepper1.distanceToGo() == 0) {
        Serial.println("10. 모터3 역방향 (10.3초) 시작...");
        stepper3.enableOutputs();
        stepper3.moveTo(GO_BACKWARD_FOREVER); // 역방향 (BWD)
        stateTimer = millis();
        sequenceState = 18;
      }
      break;

    // --- 10. M3 역 (10.3초) ---
    case 18:
      if (currentTime - stateTimer >= D_10_M3_BWD) {
        stepper3.stop();
        sequenceState = 19;
      }
      break;
    case 19: // M3 정지 대기
      if (stepper3.distanceToGo() == 0) {
        Serial.println("11. 모터2 역방향 (3.9초) 시작...");
        stepper2.enableOutputs();
        stepper2.moveTo(GO_BACKWARD_FOREVER); // 역방향 (BWD)
        stateTimer = millis();
        sequenceState = 20;
      }
      break;

    // --- 11. M2 역 (3.9초) ---
    case 20:
      if (currentTime - stateTimer >= D_11_M2_BWD) {
        stepper2.stop();
        sequenceState = 21;
      }
      break;
    case 21: // M2 정지 대기
      if (stepper2.distanceToGo() == 0) {
        Serial.println("12. 모터3 정방향 (5.8초) 시작...");
        stepper3.enableOutputs();
        stepper3.moveTo(GO_FORWARD_FOREVER); // 정방향 (FWD)
        stateTimer = millis();
        sequenceState = 22;
      }
      break;

    // --- 12. M3 정 (5.8초) ---
    case 22:
      if (currentTime - stateTimer >= D_12_M3_FWD) {
        stepper3.stop();
        sequenceState = 23;
      }
      break;
    case 23: // M3 정지 대기
      if (stepper3.distanceToGo() == 0) {
        Serial.println("13. 모터1 정방향 (15초) 시작...");
        stepper1.enableOutputs();
        stepper1.moveTo(GO_FORWARD_FOREVER); // 정방향 (FWD)
        stateTimer = millis();
        sequenceState = 24;
      }
      break;

    // --- 13. M1 정 (15초) ---
    case 24:
      if (currentTime - stateTimer >= D_13_M1_FWD) {
        stepper1.stop();
        sequenceState = 25;
      }
      break;
    case 25: // M1 정지 대기
      if (stepper1.distanceToGo() == 0) {
        Serial.println("14. 모터3 역방향 (7초) 시작...");
        stepper3.enableOutputs();
        stepper3.moveTo(GO_BACKWARD_FOREVER); // 역방향 (BWD)
        stateTimer = millis();
        sequenceState = 26;
      }
      break;

    // --- 14. M3 역 (7초) ---
    case 26:
      if (currentTime - stateTimer >= D_14_M3_BWD) {
        stepper3.stop();
        sequenceState = 27;
      }
      break;
    case 27: // M3 정지 대기
      if (stepper3.distanceToGo() == 0) {
        Serial.println("15. 모터2 정방향 (4.6초) 시작...");
        stepper2.enableOutputs();
        stepper2.moveTo(GO_FORWARD_FOREVER); // 정방향 (FWD)
        stateTimer = millis();
        sequenceState = 28;
      }
      break;

    // --- 15. M2 정 (4.6초) ---
    case 28:
      if (currentTime - stateTimer >= D_15_M2_FWD) {
        stepper2.stop();
        sequenceState = 29;
      }
      break;
    case 29: // M2 정지 대기
      if (stepper2.distanceToGo() == 0) {
        Serial.println("16. 모터1 정방향 (8초) 시작...");
        stepper1.enableOutputs();
        stepper1.moveTo(GO_FORWARD_FOREVER); // 정방향 (FWD)
        stateTimer = millis();
        sequenceState = 30;
      }
      break;

    // --- 16. M1 정 (8초) ---
    case 30:
      if (currentTime - stateTimer >= D_16_M1_FWD) {
        stepper1.stop();
        sequenceState = 31;
      }
      break;
    case 31: // M1 정지 대기
      if (stepper1.distanceToGo() == 0) {
        Serial.println("17. 모터3 정방향 (16.46초) 시작...");
        stepper3.enableOutputs();
        stepper3.moveTo(GO_FORWARD_FOREVER); // 정방향 (FWD)
        stateTimer = millis();
        sequenceState = 32;
      }
      break;

    // --- 17. M3 정 (16.46초) ---
    case 32:
      if (currentTime - stateTimer >= D_17_M3_FWD) {
        stepper3.stop();
        sequenceState = 33;
      }
      break;
    case 33: // M3 정지 대기
      if (stepper3.distanceToGo() == 0) {
        Serial.println("18. 모터1 역방향 (6초) 시작...");
        stepper1.enableOutputs();
        stepper1.moveTo(GO_BACKWARD_FOREVER); // 역방향 (BWD)
        stateTimer = millis();
        sequenceState = 34;
      }
      break;

    // --- 18. M1 역 (6초) ---
    case 34:
      if (currentTime - stateTimer >= D_18_M1_BWD) {
        stepper1.stop();
        sequenceState = 35;
      }
      break;
    case 35: // M1 정지 대기
      if (stepper1.distanceToGo() == 0) {
        Serial.println("19. 모터3 역방향 (5.5초) 시작...");
        stepper3.enableOutputs();
        stepper3.moveTo(GO_BACKWARD_FOREVER); // 역방향 (BWD)
        stateTimer = millis();
        sequenceState = 36;
      }
      break;

    // --- 19. M3 역 (5.5초) ---
    case 36:
      if (currentTime - stateTimer >= D_19_M3_BWD) {
        stepper3.stop();
        sequenceState = 37;
      }
      break;
    case 37: // M3 정지 대기
      if (stepper3.distanceToGo() == 0) {
        Serial.println("20. 모터2 역방향 (1.58초) 시작...");
        stepper2.enableOutputs();
        stepper2.moveTo(GO_BACKWARD_FOREVER); // 역방향 (BWD)
        stateTimer = millis();
        sequenceState = 38;
      }
      break;

    // --- 20. M2 역 (1.58초) ---
    case 38:
      if (currentTime - stateTimer >= D_20_M2_BWD) {
        stepper2.stop();
        sequenceState = 39;
      }
      break;
    case 39: // M2 정지 대기
      if (stepper2.distanceToGo() == 0) {
        Serial.println("21. 모터1 역방향 (17초) 시작...");
        stepper1.enableOutputs();
        stepper1.moveTo(GO_BACKWARD_FOREVER); // 역방향 (BWD)
        stateTimer = millis();
        sequenceState = 40;
      }
      break;
      
    // --- 21. M1 역 (17초) ---
    case 40:
      if (currentTime - stateTimer >= D_21_M1_BWD) {
        stepper1.stop();
        sequenceState = 41;
      }
      break;
    case 41: // M1 정지 대기
      if (stepper1.distanceToGo() == 0) {
        Serial.println("--- 모든 21단계 시퀀스 종료 ---");
        // 모든 모터 ENA 핀 비활성화
        stepper1.disableOutputs();
        stepper2.disableOutputs();
        stepper3.disableOutputs();
        sequenceState = 42; // 종료 상태
      }
      break;

    // --- 종료 상태 ---
    case 42:
      // 아무것도 하지 않음.
      break;
  }
}
