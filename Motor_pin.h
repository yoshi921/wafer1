/*
 * Motor_pin.h
 * 웨이퍼 이송 로봇의 모터 핀 선언 헤더 파일
 */

// --- 인클루드 가드 시작 ---
#ifndef IO_PINS_H  // 1. "IO_PINS_H" 라는 이름이 정의된 적이 없다면,
#define IO_PINS_H  // 2. "IO_PINS_H" 라는 이름을 지금 정의하고,
                   // 3. 아래 코드를 컴파일에 포함시킵니다.

// 스탭 모터 상하강
#define ENA_PIN 4
#define DIR_PIN 2
#define PUL_PIN 3

// 스탭 모터 회전
#define ENA1_PIN 8
#define DIR1_PIN 7
#define PUL1_PIN 9

// 스탭 모터 전후진
#define ENA2_PIN 12
#define DIR2_PIN 13
#define PUL2_PIN 5

#endif // IO_PINS_H  // 4. 여기까지가 인클루드 가드 끝입니다.
