#ifndef FUNC_H
#define FUNC_H

/* Visual Studio 보안 경고(C4996) 방지 */
#define _CRT_SECURE_NO_WARNINGS

/* Visual Studio(MSVC) 환경에서 실행 파일 문자열을 UTF-8로 강제 고정 */
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* ==================== 시스템 환경 상수 정의 ==================== */
#define MAX_ITEMS       100              // 최대 저장 상품 수 (inventory[100])
#define MAX_CATEGORY    4                // 카테고리 개수 (0:음료, 1:스낵, 2:생활용품, 3:신선식품)
#define NAME_LEN        60               // 상품명 최대 길이 (UTF-8 한글 여유 확보)
#define DATA_FILE       "store_data.txt" // 데이터 영구 저장 파일명
#define ADMIN_PIN       "0509"           // 관리자 모드 전용 비밀번호
#define MAX_PIN_TRIES   3                // 비밀번호 최대 시도 횟수

/* ==================== 상품 구조체 정의 ==================== */
typedef struct {
    int  id;                  // 품번 (고유 번호, 예: 1001)
    char name[NAME_LEN];      // 상품명 (공백 입력 가능)
    int  category;            // 카테고리 (0:음료, 1:스낵, 2:생활용품, 3:신선식품)
    int  cost_price;          // 입고 원가 (단위: 원) - 관리자 전용 노출
    int  sell_price;          // 판매 단가 (단위: 원)
    int  stock;               // 현재 재고 수량
    int  reorder_level;       // 재고 재주문 기준 수량 (미만 시 재주문 경보)
    int  sales_count;         // 누적 판매 수량
    int  today_sales_count;   // 오늘 하루 판매 수량
} Product;

/* ==================== 파일 간 공유 전역 배열/변수 (정의는 func.c) ==================== */
extern Product     inventory[MAX_ITEMS];               // 상품 구조체 배열
extern int         item_count;                         // 현재 등록된 상품 종류 수
extern long long   category_sales[MAX_CATEGORY];       // 카테고리별 누적 매출액 배열
extern long long   today_cat_sales[MAX_CATEGORY];      // 카테고리별 오늘 매출액 배열
extern long long   last_week_cat_sales[MAX_CATEGORY];  // 카테고리별 저번주 당일 매출액 배열
extern const char* category_names[MAX_CATEGORY];       // 카테고리 명칭 배열

/* ==================== 초기화 / 파일 저장 / 유틸리티 함수 ==================== */
void init_sample_data(void);                           // 초기 30종 더미 데이터 세팅
int  load_data(void);                                  // store_data.txt 불러오기
void save_data(void);                                  // store_data.txt 자동 저장
void sync_sales_arrays(void);                          // 누적/오늘 카테고리 매출 배열 동기화

void print_general_menu(void);                         // 일반 모드(직원용 POS) 메뉴 출력
void print_admin_menu(void);                           // 관리자 모드 전용 메뉴 출력
void clear_input_buffer(void);                         // 표준 입력 버퍼(stdin) 비우기
void read_line(char* buffer, int size);                // 공백 포함 문자열 안전 입력
void pause_screen(void);                               // 화면 확인 후 Enter 대기
int  find_item_index_by_id(int id);                    // 품번으로 배열 인덱스 검색
void format_date_str(int offset_days, char* out, int size); // 날짜/요일 문자열 생성

/* ==================== 일반 모드 (직원용 POS) 핵심 함수 ==================== */
void show_daily_dashboard(void);                       // 1. 오늘 매출 vs 저번주 당일 비교 대시보드 (1페이지 통합)
void sell_item(void);                                  // 2. 상품 판매 및 출고 (POS)
void refund_item(void);                                // 3. 판매 취소 및 환불 처리
void print_all(void);                                  // 4. 전체 재고 현황 조회 (원가 비노출)
void search_item(void);                                // 5. 상품 키워드(strstr) 및 카테고리 탐색
void sort_by_sales(void);                              // 6. 인기순위 버블 정렬 조회

/* ==================== 관리자 모드 전용 핵심 함수 (PIN: 0509) ==================== */
int  authenticate_admin(void);                         // 관리자 비밀번호(0509) 인증
void run_admin_mode(void);                             // 관리자 모드 전용 루프 실행
void add_item(void);                                   // [관리자 1] 상품 신규 등록 및 추가 입고
void check_low_stock(void);                            // [관리자 2] 재고 재주문 경보 및 일괄 자동발주
void manage_item(void);                                // [관리자 3] 상품 정보 수정 및 삭제 (CRUD)
void print_all_admin(void);                            // [관리자 4] 전체 재고 상세 조회 (원가/마진율 포함)
void show_sales_report(void);                          // [관리자 5] 심화 매출/순이익 정산 및 시각화 리포트
void edit_last_week_sales(void);                       // [관리자 6] 저번주 당일 기준 매출액 수정 (시뮬레이션)
void reset_to_dummy_data(void);                        // [관리자 7] 초기 30종 더미 데이터로 강제 초기화
void show_system_info(void);                           // [관리자 8] 시스템 구조 및 파일/모듈 정보 열람

#endif /* FUNC_H */
